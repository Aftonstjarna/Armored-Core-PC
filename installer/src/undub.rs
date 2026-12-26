use std::collections::VecDeque;
use std::fs::{self, File};
use std::io::{BufReader, BufWriter, Read, Write};
use std::path::{Path, PathBuf};

use oxidelta::compress::secondary::backend_for_id;
use oxidelta::vcdiff::decoder::{decode_window_into, DecodeError, SourceProvider, WindowSections};
use oxidelta::vcdiff::header::{
    FileHeader, WindowHeader, VCD_ADDRCOMP, VCD_DATACOMP, VCD_INSTCOMP, VCD_LZMA_ID, VCD_TARGET,
};
use oxidelta::vcdiff::varint;

use crate::disc::{open_raw_sector_source, IsoDisc, SectorSource, MODE2_F1_SIZE, MODE2_XA_SIZE, SECTOR_RAW};
use crate::extract::{inspect_disc, sha1_hex, ProgressEvent};
use crate::manifest::DiscFile;

pub const VOICE_XA_FILES: &[&str] = &[
    "GG/BGM/TALK00.XA",
    "GG/BGM/TALK01.XA",
    "GG/BGM/TALK02.XA",
    "GG/BGM/TALK03.XA",
    "GG/BGM/TALK04.XA",
    "GG/BGM/TALK05.XA",
    "GG/BGM/CPU00.XA",
    "GG/BGM/CPU01.XA",
    "GG/BGM/CPU02.XA",
    "GG/BGM/CPU03.XA",
    "GG/BGM/CPU10.XA",
    "GG/BGM/CPU11.XA",
    "GG/BGM/CPU12.XA",
    "GG/BGM/CPU13.XA",
    "GG/BGM/CPU20.XA",
    "GG/BGM/CPU21.XA",
    "GG/BGM/CPU22.XA",
    "GG/BGM/CPU23.XA",
];

pub const ENDING_STR_FILES: &[&str] = &[
    "GG/STR/ACED1.STR",
    "GG/STR/ACED2.STR",
    "GG/STR/ACED3.STR",
    "GG/STR/ACED4.STR",
    "GG/STR/ACED5.STR",
];

pub const VOICE_FDAT_FILE: &str = "GG/COM/FDAT.T";

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum OverlayKind {
    VoiceXa,
    EndingStr,
    MissionFdat,
}

#[derive(Debug, Clone)]
pub struct UndubOptions {
    pub disc_path: PathBuf,
    pub patch_path: Option<PathBuf>,
    pub out_dir: PathBuf,
}

#[derive(Debug, Clone)]
pub struct UndubResult {
    pub out_dir: PathBuf,
    pub xa_count: usize,
    pub str_count: usize,
    pub fdat_installed: bool,
    pub total_bytes: u64,
}

fn normalize_iso_path(path: &str) -> String {
    let mut s = path.trim_start_matches(['/', '\\']).replace('\\', "/");
    if let Some(idx) = s.find(';') {
        s.truncate(idx);
    }
    s.to_ascii_uppercase()
}

pub fn is_voice_overlay_file(path: &str) -> Option<(OverlayKind, &'static str)> {
    let norm = normalize_iso_path(path);
    for &p in VOICE_XA_FILES {
        if norm == p {
            return Some((OverlayKind::VoiceXa, p));
        }
    }
    for &p in ENDING_STR_FILES {
        if norm == p {
            return Some((OverlayKind::EndingStr, p));
        }
    }
    if norm == VOICE_FDAT_FILE {
        return Some((OverlayKind::MissionFdat, VOICE_FDAT_FILE));
    }
    None
}

struct TempFileGuard {
    path: PathBuf,
}

impl TempFileGuard {
    fn new(path: PathBuf) -> Self {
        Self { path }
    }
}

impl Drop for TempFileGuard {
    fn drop(&mut self) {
        let _ = fs::remove_file(&self.path);
    }
}

struct RawDiscSource {
    src: Box<dyn SectorSource>,
    total_bytes: u64,
    cached_lba: Option<u32>,
    sector_buf: [u8; SECTOR_RAW],
}

impl RawDiscSource {
    fn new(src: Box<dyn SectorSource>, total_bytes: u64) -> Self {
        Self {
            src,
            total_bytes,
            cached_lba: None,
            sector_buf: [0u8; SECTOR_RAW],
        }
    }
}

impl SourceProvider for RawDiscSource {
    fn read_source(&mut self, offset: u64, buf: &mut [u8]) -> Result<usize, DecodeError> {
        if offset >= self.total_bytes || buf.is_empty() {
            return Ok(0);
        }
        let max_len = ((self.total_bytes - offset) as usize).min(buf.len());
        let mut written = 0usize;
        while written < max_len {
            let cur = offset + written as u64;
            let lba = (cur / SECTOR_RAW as u64) as u32;
            let in_sec = (cur % SECTOR_RAW as u64) as usize;
            if self.cached_lba != Some(lba) {
                self.src
                    .read_raw_sector(lba, &mut self.sector_buf)
                    .map_err(|e| DecodeError::Io(std::io::Error::other(e)))?;
                self.cached_lba = Some(lba);
            }
            let take = (SECTOR_RAW - in_sec).min(max_len - written);
            buf[written..written + take].copy_from_slice(&self.sector_buf[in_sec..in_sec + take]);
            written += take;
        }
        Ok(written)
    }

    fn source_len(&self) -> Option<u64> {
        Some(self.total_bytes)
    }
}

struct QueueReader(VecDeque<u8>);

impl QueueReader {
    fn new() -> Self {
        Self(VecDeque::new())
    }

    fn push(&mut self, bytes: &[u8]) {
        self.0.extend(bytes);
    }
}

impl Read for QueueReader {
    fn read(&mut self, buf: &mut [u8]) -> std::io::Result<usize> {
        let n = buf.len().min(self.0.len());
        for slot in &mut buf[..n] {
            *slot = self.0.pop_front().unwrap();
        }
        Ok(n)
    }
}

fn decompress_section(
    raw_sec: &[u8],
    is_compressed: bool,
    secondary_id: Option<u8>,
    xz_slot: &mut Option<lzma_rust2::XzReader<QueueReader>>,
) -> Result<Vec<u8>, String> {
    if !is_compressed {
        return Ok(raw_sec.to_vec());
    }
    if secondary_id == Some(VCD_LZMA_ID) {
        if let Ok((uncompressed_len, consumed)) = varint::read_u64(raw_sec) {
            let payload = &raw_sec[consumed..];
            if payload.starts_with(b"\xfd7zXZ\x00") {
                *xz_slot = Some(lzma_rust2::XzReader::new(QueueReader::new(), true));
            }
            if let Some(ref mut xr) = xz_slot {
                xr.inner_mut().push(payload);
                let mut out = vec![0u8; uncompressed_len as usize];
                xr.read_exact(&mut out)
                    .map_err(|e| format!("XZ secondary decompression failed: {e}"))?;
                return Ok(out);
            }
        }
    }
    backend_for_id(secondary_id)
        .map_err(|e| format!("Unsupported secondary compressor: {e}"))?
        .decompress(raw_sec)
        .map_err(|e| format!("Secondary decompression failed: {e}"))
}

fn apply_vcdiff_patch(
    disc_path: &Path,
    patch_path: &Path,
    out_bin: &Path,
    on_progress: &mut dyn FnMut(ProgressEvent),
) -> Result<(), String> {
    let (sector_src, total_bytes) = open_raw_sector_source(disc_path)?;
    let mut source = RawDiscSource::new(sector_src, total_bytes);
    let patch_file = File::open(patch_path)
        .map_err(|e| format!("Failed to open patch {}: {e}", patch_path.display()))?;
    let mut reader = BufReader::with_capacity(256 * 1024, patch_file);
    let hdr = FileHeader::decode(&mut reader)
        .map_err(|e| format!("Failed to parse patch header {}: {e}", patch_path.display()))?;

    let out_file = File::create(out_bin)
        .map_err(|e| format!("Failed to create temporary patched image {}: {e}", out_bin.display()))?;
    let mut writer = BufWriter::with_capacity(1024 * 1024, out_file);

    let mut xz_streams: [Option<lzma_rust2::XzReader<QueueReader>>; 3] = [None, None, None];
    let mut raw_data = Vec::new();
    let mut raw_inst = Vec::new();
    let mut raw_addr = Vec::new();
    let mut copy_buf = Vec::new();
    let mut window_buf = Vec::new();
    let mut bytes_decoded = 0u64;
    let est_total = total_bytes.max(1) as f32;

    loop {
        let Some(wh) = WindowHeader::decode(&mut reader)
            .map_err(|e| format!("Failed to parse window header in {}: {e}", patch_path.display()))?
        else {
            break;
        };
        if wh.win_ind & VCD_TARGET != 0 {
            return Err(format!(
                "Unsupported VCDIFF window flag VCD_TARGET in {}.",
                patch_path.display()
            ));
        }
        raw_data.resize(wh.data_len as usize, 0);
        reader
            .read_exact(&mut raw_data)
            .map_err(|e| format!("Failed to read DATA section in {}: {e}", patch_path.display()))?;
        raw_inst.resize(wh.inst_len as usize, 0);
        reader
            .read_exact(&mut raw_inst)
            .map_err(|e| format!("Failed to read INST section in {}: {e}", patch_path.display()))?;
        raw_addr.resize(wh.addr_len as usize, 0);
        reader
            .read_exact(&mut raw_addr)
            .map_err(|e| format!("Failed to read ADDR section in {}: {e}", patch_path.display()))?;

        let data = decompress_section(
            &raw_data,
            wh.del_ind & VCD_DATACOMP != 0,
            hdr.secondary_id,
            &mut xz_streams[0],
        )?;
        let inst = decompress_section(
            &raw_inst,
            wh.del_ind & VCD_INSTCOMP != 0,
            hdr.secondary_id,
            &mut xz_streams[1],
        )?;
        let addr = decompress_section(
            &raw_addr,
            wh.del_ind & VCD_ADDRCOMP != 0,
            hdr.secondary_id,
            &mut xz_streams[2],
        )?;

        window_buf.clear();
        decode_window_into(
            &wh,
            WindowSections {
                data: &data,
                inst: &inst,
                addr: &addr,
            },
            &mut source,
            true,
            &mut copy_buf,
            &mut window_buf,
        )
        .map_err(|e| format!("Failed to apply xdelta patch {}: {e}", patch_path.display()))?;

        writer
            .write_all(&window_buf)
            .map_err(|e| format!("Failed to write temporary patched image: {e}"))?;
        bytes_decoded += window_buf.len() as u64;
        let frac = (bytes_decoded as f32 / est_total).clamp(0.0, 1.0);
        let mb = bytes_decoded as f64 / (1024.0 * 1024.0);
        on_progress(ProgressEvent {
            fraction: 0.05 + frac * 0.65,
            message: format!("Applying xdelta patch ({mb:.1} MB decoded)..."),
        });
    }
    writer
        .flush()
        .map_err(|e| format!("Failed to flush temporary patched image: {e}"))?;
    Ok(())
}

fn extract_overlay_files(
    iso_path: &Path,
    out_dir: &Path,
    prog_base: f32,
    prog_span: f32,
    on_progress: &mut dyn FnMut(ProgressEvent),
) -> Result<(usize, usize, bool, u64), String> {
    let mut iso = IsoDisc::open(iso_path)?;
    let files = iso.list_files()?;
    let targets: Vec<(&DiscFile, OverlayKind, &'static str)> = files
        .iter()
        .filter_map(|f| is_voice_overlay_file(&f.path).map(|(kind, canon)| (f, kind, canon)))
        .collect();

    if targets.is_empty() {
        return Err(format!(
            "No Armored Core voice XA, ending STR, or FDAT.T files found in {}.",
            iso_path.display()
        ));
    }

    let mut xa_count = 0usize;
    let mut str_count = 0usize;
    let mut fdat_installed = false;
    let mut total_bytes = 0u64;
    let mut manifest_lines = Vec::with_capacity(targets.len() + 1);
    manifest_lines.push("# Armored Core voice pack overlay manifest".to_string());

    let mut xa_sec = [0u8; MODE2_XA_SIZE];
    let mut f1_sec = [0u8; MODE2_F1_SIZE];
    for (idx, (entry, kind, canon)) in targets.iter().enumerate() {
        let dest = out_dir.join(canon);
        if let Some(parent) = dest.parent() {
            fs::create_dir_all(parent)
                .map_err(|e| format!("Failed to create {}: {e}", parent.display()))?;
        }
        on_progress(ProgressEvent {
            fraction: prog_base + (idx as f32 / targets.len() as f32) * prog_span,
            message: format!("Extracting {canon}..."),
        });

        let sectors = entry.size.div_ceil(MODE2_F1_SIZE as u64) as u32;
        let out_file = File::create(&dest)
            .map_err(|e| format!("Failed to create {}: {e}", dest.display()))?;
        let mut writer = BufWriter::with_capacity(256 * 1024, out_file);
        let mut file_bytes = if *kind == OverlayKind::MissionFdat {
            let mut buf = Vec::with_capacity((sectors as usize) * MODE2_F1_SIZE);
            for s in 0..sectors {
                iso.read_f1_sector(entry.lba + s, &mut f1_sec)?;
                writer
                    .write_all(&f1_sec)
                    .map_err(|e| format!("Failed writing {}: {e}", dest.display()))?;
                buf.extend_from_slice(&f1_sec);
            }
            buf
        } else {
            let mut buf = Vec::with_capacity((sectors as usize) * MODE2_XA_SIZE);
            for s in 0..sectors {
                iso.read_xa_sector(entry.lba + s, &mut xa_sec)?;
                writer
                    .write_all(&xa_sec)
                    .map_err(|e| format!("Failed writing {}: {e}", dest.display()))?;
                buf.extend_from_slice(&xa_sec);
            }
            buf
        };
        writer
            .flush()
            .map_err(|e| format!("Failed flushing {}: {e}", dest.display()))?;

        let sha = sha1_hex(&file_bytes);
        manifest_lines.push(format!("{sectors} {sha} {canon}"));
        total_bytes += file_bytes.len() as u64;
        file_bytes.clear();
        match kind {
            OverlayKind::VoiceXa => xa_count += 1,
            OverlayKind::EndingStr => str_count += 1,
            OverlayKind::MissionFdat => fdat_installed = true,
        }
    }

    if xa_count < VOICE_XA_FILES.len() {
        return Err(format!(
            "Incomplete voice pack: extracted {xa_count}/{} voice XA files (expected TALK00..05 and CPU00..23).",
            VOICE_XA_FILES.len()
        ));
    }

    let manifest_path = out_dir.join("undub_manifest.txt");
    let mut manifest_text = manifest_lines.join("\n");
    manifest_text.push('\n');
    fs::write(&manifest_path, manifest_text)
        .map_err(|e| format!("Failed to write {}: {e}", manifest_path.display()))?;

    Ok((xa_count, str_count, fdat_installed, total_bytes))
}

pub fn run_install_undub(
    opts: &UndubOptions,
    on_progress: &mut dyn FnMut(ProgressEvent),
) -> Result<UndubResult, String> {
    if !opts.disc_path.is_file() {
        return Err(format!("Disc image not found: {}", opts.disc_path.display()));
    }
    fs::create_dir_all(&opts.out_dir)
        .map_err(|e| format!("Failed to create output directory {}: {e}", opts.out_dir.display()))?;

    if let Some(ref patch_path) = opts.patch_path {
        if !patch_path.is_file() {
            return Err(format!("Patch file not found: {}", patch_path.display()));
        }
        on_progress(ProgressEvent {
            fraction: 0.0,
            message: "Verifying clean USA Armored Core disc...".to_string(),
        });
        let summary = inspect_disc(&opts.disc_path)?;
        if summary.game != "ac1" {
            return Err(format!(
                "Expected Armored Core (USA) base disc, found {}.",
                summary.game_title
            ));
        }

        let tmp_bin = opts.out_dir.join(".undub_patched.tmp.bin");
        let _guard = TempFileGuard::new(tmp_bin.clone());
        apply_vcdiff_patch(&opts.disc_path, patch_path, &tmp_bin, on_progress)?;

        let (xa_count, str_count, fdat_installed, total_bytes) =
            extract_overlay_files(&tmp_bin, &opts.out_dir, 0.72, 0.27, on_progress)?;

        let msg = if fdat_installed {
            format!(
                "Installed {xa_count} voice XA, {str_count} ending STR, and COM voice FDAT.T."
            )
        } else {
            format!(
                "Installed {xa_count} voice XA and {str_count} ending STR files."
            )
        };
        on_progress(ProgressEvent {
            fraction: 1.0,
            message: msg,
        });
        Ok(UndubResult {
            out_dir: opts.out_dir.clone(),
            xa_count,
            str_count,
            fdat_installed,
            total_bytes,
        })
    } else {
        on_progress(ProgressEvent {
            fraction: 0.0,
            message: "Reading voice files from disc image...".to_string(),
        });
        let (xa_count, str_count, fdat_installed, total_bytes) =
            extract_overlay_files(&opts.disc_path, &opts.out_dir, 0.05, 0.94, on_progress)?;
        let msg = if fdat_installed {
            format!(
                "Installed {xa_count} voice XA, {str_count} ending STR, and COM voice FDAT.T."
            )
        } else {
            format!(
                "Installed {xa_count} voice XA and {str_count} ending STR files."
            )
        };
        on_progress(ProgressEvent {
            fraction: 1.0,
            message: msg,
        });
        Ok(UndubResult {
            out_dir: opts.out_dir.clone(),
            xa_count,
            str_count,
            fdat_installed,
            total_bytes,
        })
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    fn make_raw_mode2_sector(lba: u32, payload_2048: &[u8], subhdr: [u8; 8]) -> [u8; SECTOR_RAW] {
        let mut s = [0u8; SECTOR_RAW];
        s[0] = 0x00;
        s[1..11].fill(0xFF);
        s[11] = 0x00;
        let msf = lba + 150;
        s[12] = (msf / (60 * 75)) as u8;
        s[13] = ((msf / 75) % 60) as u8;
        s[14] = (msf % 75) as u8;
        s[15] = 0x02;
        s[16..20].copy_from_slice(&subhdr[..4]);
        s[20..24].copy_from_slice(&subhdr[4..8]);
        let n = payload_2048.len().min(2048);
        s[24..24 + n].copy_from_slice(&payload_2048[..n]);
        s
    }

    fn push_dir_record(dir: &mut Vec<u8>, lba: u32, size: u32, flags: u8, name: &[u8]) {
        let mut rec_len = 33 + name.len();
        if rec_len % 2 != 0 {
            rec_len += 1;
        }
        let mut rec = vec![0u8; rec_len];
        rec[0] = rec_len as u8;
        rec[2..6].copy_from_slice(&lba.to_le_bytes());
        rec[6..10].copy_from_slice(&lba.to_be_bytes());
        rec[10..14].copy_from_slice(&size.to_le_bytes());
        rec[14..18].copy_from_slice(&size.to_be_bytes());
        rec[25] = flags;
        rec[32] = name.len() as u8;
        rec[33..33 + name.len()].copy_from_slice(name);
        dir.extend_from_slice(&rec);
    }

    fn build_synthetic_ac1_bin(tag_byte: u8) -> Vec<u8> {
        let mut sectors: Vec<[u8; SECTOR_RAW]> = Vec::new();
        // LBAs 0..16 zeroed
        for lba in 0..16 {
            sectors.push(make_raw_mode2_sector(lba, &[0u8; 2048], [0; 8]));
        }
        // LBA 16: PVD pointing root to LBA 17 (1 sector)
        let mut pvd = [0u8; 2048];
        pvd[0] = 1;
        pvd[1..6].copy_from_slice(b"CD001");
        pvd[158..162].copy_from_slice(&17u32.to_le_bytes());
        pvd[166..170].copy_from_slice(&2048u32.to_le_bytes());
        sectors.push(make_raw_mode2_sector(16, &pvd, [0; 8]));

        // Reserve LBAs 17..22 for dirs: 17=root, 18=GG, 19=GG/BGM, 20=GG/STR, 21=GG/COM
        for lba in 17..22 {
            sectors.push(make_raw_mode2_sector(lba, &[0u8; 2048], [0; 8]));
        }

        // LBA 22: SLUS_013.23 (dummy)
        let boot_lba = 22u32;
        let boot_data = [0x42u8; 2048];
        sectors.push(make_raw_mode2_sector(boot_lba, &boot_data, [0; 8]));

        let mut bgm_dir = Vec::new();
        push_dir_record(&mut bgm_dir, 19, 2048, 0x02, &[0]);
        push_dir_record(&mut bgm_dir, 18, 2048, 0x02, &[1]);
        for (i, path) in VOICE_XA_FILES.iter().enumerate() {
            let name = path.rsplit('/').next().unwrap();
            let iso_name = format!("{name};1");
            let lba = sectors.len() as u32;
            let mut payload = [0u8; 2048];
            payload.fill(tag_byte.wrapping_add(i as u8));
            let sub = [1, 0, 0x44 | 0x80, 0, 1, 0, 0x44 | 0x80, 0];
            sectors.push(make_raw_mode2_sector(lba, &payload, sub));
            push_dir_record(&mut bgm_dir, lba, 2048, 0x00, iso_name.as_bytes());
        }

        let mut str_dir = Vec::new();
        push_dir_record(&mut str_dir, 20, 2048, 0x02, &[0]);
        push_dir_record(&mut str_dir, 18, 2048, 0x02, &[1]);
        for (i, path) in ENDING_STR_FILES.iter().enumerate() {
            let name = path.rsplit('/').next().unwrap();
            let iso_name = format!("{name};1");
            let lba = sectors.len() as u32;
            let mut payload = [0u8; 2048];
            payload.fill(tag_byte.wrapping_add(0x40 + i as u8));
            let sub = [1, 0, 0x48, 0, 1, 0, 0x48, 0];
            sectors.push(make_raw_mode2_sector(lba, &payload, sub));
            push_dir_record(&mut str_dir, lba, 2048, 0x00, iso_name.as_bytes());
        }

        let mut com_dir = Vec::new();
        push_dir_record(&mut com_dir, 21, 2048, 0x02, &[0]);
        push_dir_record(&mut com_dir, 18, 2048, 0x02, &[1]);
        let fdat_lba = sectors.len() as u32;
        let mut fdat_hdr = [0u8; 2048];
        fdat_hdr[0..2].copy_from_slice(&1u16.to_le_bytes());
        fdat_hdr[2..4].copy_from_slice(&1u16.to_le_bytes());
        fdat_hdr[4..6].copy_from_slice(&2u16.to_le_bytes());
        sectors.push(make_raw_mode2_sector(fdat_lba, &fdat_hdr, [0; 8]));
        let mut fdat_body = [0u8; 2048];
        fdat_body.fill(tag_byte.wrapping_add(0x60));
        sectors.push(make_raw_mode2_sector(fdat_lba + 1, &fdat_body, [0; 8]));
        push_dir_record(&mut com_dir, fdat_lba, 4096, 0x00, b"FDAT.T;1");

        let mut gg_dir = Vec::new();
        push_dir_record(&mut gg_dir, 18, 2048, 0x02, &[0]);
        push_dir_record(&mut gg_dir, 17, 2048, 0x02, &[1]);
        push_dir_record(&mut gg_dir, 19, 2048, 0x02, b"BGM");
        push_dir_record(&mut gg_dir, 20, 2048, 0x02, b"STR");
        push_dir_record(&mut gg_dir, 21, 2048, 0x02, b"COM");

        let mut root_dir = Vec::new();
        push_dir_record(&mut root_dir, 17, 2048, 0x02, &[0]);
        push_dir_record(&mut root_dir, 17, 2048, 0x02, &[1]);
        push_dir_record(&mut root_dir, 18, 2048, 0x02, b"GG");
        push_dir_record(&mut root_dir, boot_lba, 2048, 0x00, b"SLUS_013.23;1");

        sectors[17] = make_raw_mode2_sector(17, &root_dir, [0; 8]);
        sectors[18] = make_raw_mode2_sector(18, &gg_dir, [0; 8]);
        sectors[19] = make_raw_mode2_sector(19, &bgm_dir, [0; 8]);
        sectors[20] = make_raw_mode2_sector(20, &str_dir, [0; 8]);
        sectors[21] = make_raw_mode2_sector(21, &com_dir, [0; 8]);

        let mut out = Vec::with_capacity(sectors.len() * SECTOR_RAW);
        for s in sectors {
            out.extend_from_slice(&s);
        }
        out
    }

    fn temp_test_dir(tag: &str) -> PathBuf {
        let dir = std::env::temp_dir().join(format!("ac_undub_test_{tag}_{}", std::process::id()));
        let _ = fs::remove_dir_all(&dir);
        fs::create_dir_all(&dir).unwrap();
        dir
    }

    #[test]
    fn extract_prepatched_image_and_manifest() {
        let dir = temp_test_dir("prepatched");
        let bin_path = dir.join("undub.bin");
        let out_dir = dir.join("undub");
        fs::write(&bin_path, build_synthetic_ac1_bin(0xA0)).unwrap();

        let opts = UndubOptions {
            disc_path: bin_path,
            patch_path: None,
            out_dir: out_dir.clone(),
        };
        let res = run_install_undub(&opts, &mut |_| {}).unwrap();
        assert_eq!(res.xa_count, VOICE_XA_FILES.len());
        assert_eq!(res.str_count, ENDING_STR_FILES.len());
        assert!(res.fdat_installed);
        assert_eq!(
            res.total_bytes,
            ((VOICE_XA_FILES.len() + ENDING_STR_FILES.len()) * MODE2_XA_SIZE + 4096) as u64
        );

        let talk0 = fs::read(out_dir.join("GG/BGM/TALK00.XA")).unwrap();
        assert_eq!(talk0.len(), MODE2_XA_SIZE);
        assert_eq!(talk0[2], 0xC4);
        assert_eq!(talk0[8], 0xA0);

        let aced1 = fs::read(out_dir.join("GG/STR/ACED1.STR")).unwrap();
        assert_eq!(aced1.len(), MODE2_XA_SIZE);
        assert_eq!(aced1[8], 0xE0);

        let fdat = fs::read(out_dir.join("GG/COM/FDAT.T")).unwrap();
        assert_eq!(fdat.len(), 4096);
        assert_eq!(fdat[2048], 0x00);

        let manifest = fs::read_to_string(out_dir.join("undub_manifest.txt")).unwrap();
        assert!(manifest.contains("GG/BGM/TALK00.XA"));
        assert!(manifest.contains("GG/STR/ACED5.STR"));
        assert!(manifest.contains("GG/COM/FDAT.T"));

        let _ = fs::remove_dir_all(&dir);
    }

    #[test]
    fn vcdiff_roundtrip_and_temp_cleanup() {
        let dir = temp_test_dir("vcdiff");
        let usa_bytes = build_synthetic_ac1_bin(0x10);
        let jp_bytes = build_synthetic_ac1_bin(0x80);
        let usa_path = dir.join("usa.bin");
        let patch_path = dir.join("undub.xdelta");
        let out_dir = dir.join("undub");
        fs::write(&usa_path, &usa_bytes).unwrap();

        let mut delta = Vec::new();
        let src_win = oxidelta::vcdiff::encoder::SourceWindow {
            len: usa_bytes.len() as u64,
            offset: 0,
        };
        let mut we = oxidelta::vcdiff::encoder::WindowEncoder::new(Some(src_win), true);
        let split = 22 * SECTOR_RAW;
        we.copy_with_auto_mode(split as u32, 0);
        we.add(&jp_bytes[split..]);
        let mut stream_enc = oxidelta::vcdiff::encoder::StreamEncoder::new(&mut delta, true);
        stream_enc.write_window(we, Some(&jp_bytes)).unwrap();
        let _ = stream_enc.finish().unwrap();
        fs::write(&patch_path, &delta).unwrap();

        // Directly verify apply_vcdiff_patch + extract_overlay_files + temp guard cleanup.
        // (inspect_disc requires a real retail SLUS_013.23 SHA-1, tested separately.)
        let tmp_bin = out_dir.join(".undub_patched.tmp.bin");
        fs::create_dir_all(&out_dir).unwrap();
        {
            let _guard = TempFileGuard::new(tmp_bin.clone());
            apply_vcdiff_patch(&usa_path, &patch_path, &tmp_bin, &mut |_| {}).unwrap();
            let (xa_count, str_count, fdat_installed, _) =
                extract_overlay_files(&tmp_bin, &out_dir, 0.0, 1.0, &mut |_| {}).unwrap();
            assert_eq!(xa_count, VOICE_XA_FILES.len());
            assert_eq!(str_count, ENDING_STR_FILES.len());
            assert!(fdat_installed);
        }
        assert!(!tmp_bin.exists(), "temporary patched image must be deleted");
        let talk0 = fs::read(out_dir.join("GG/BGM/TALK00.XA")).unwrap();
        assert_eq!(talk0[8], 0x80);

        let _ = fs::remove_dir_all(&dir);
    }

    #[test]
    fn invalid_patch_cleans_temp_file() {
        let dir = temp_test_dir("badpatch");
        let usa_path = dir.join("usa.bin");
        let patch_path = dir.join("bad.xdelta");
        let out_dir = dir.join("undub");
        fs::create_dir_all(&out_dir).unwrap();
        fs::write(&usa_path, build_synthetic_ac1_bin(0x10)).unwrap();
        fs::write(&patch_path, b"not a valid vcdiff patch").unwrap();

        let tmp_bin = out_dir.join(".undub_patched.tmp.bin");
        let res = {
            let _guard = TempFileGuard::new(tmp_bin.clone());
            apply_vcdiff_patch(&usa_path, &patch_path, &tmp_bin, &mut |_| {})
        };
        assert!(res.is_err());
        assert!(!tmp_bin.exists());

        let _ = fs::remove_dir_all(&dir);
    }
}
