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

pub const ALL_STR_FILES: &[&str] = &[
    "GG/STR/ACOPA.STR",
    "GG/STR/ACOPB.STR",
    "GG/STR/DEMOPLAY.STR",
    "GG/STR/STAFF.STR",
    "GG/STR/ACED1.STR",
    "GG/STR/ACED2.STR",
    "GG/STR/ACED3.STR",
    "GG/STR/ACED4.STR",
    "GG/STR/ACED5.STR",
];

pub const VOICE_FDAT_FILE: &str = "GG/COM/FDAT.T";
pub const SUB_FDAT_FILE: &str = "GG/COM/FDAT_200_SUB.BIN";
pub const SUB_FONT_FILE: &str = "GG/COM/RTIM_100_FONT.TIM";
pub const MENU_TIM_FILE: &str = "GG/MS/MENU_TIM.T";
pub const MENU_TMD_FILE: &str = "GG/MS/MENU_TMD.T";
pub const MIS_ARCHIVE_FILE: &str = "GG/MS/MIS.T";
pub const LOCALE_STRINGS_FILE: &str = "strings.ini";
const RTIM_ARCHIVE_FILE: &str = "GG/COM/RTIM.T";
const VOICE_MISSION_BLOCK_INDICES: &[usize] = &[5, 13, 14, 15, 16, 17, 18];

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum OverlayKind {
    VoiceXa,
    EndingStr,
    MissionFdat,
}

#[derive(Debug, Clone)]
pub struct VoiceDiscProbe {
    pub boot_name: String,
    pub is_japan: bool,
    pub is_ptbr: bool,
    pub detected_locale: String,
    pub xa_count: usize,
    pub str_count: usize,
    pub has_fdat: bool,
    pub has_rtim: bool,
}

#[derive(Debug, Clone)]
pub struct UndubOptions {
    pub disc_path: PathBuf,
    pub patch_path: Option<PathBuf>,
    pub base_disc_path: Option<PathBuf>,
    pub out_dir: PathBuf,
}

#[derive(Debug, Clone)]
pub struct UndubResult {
    pub out_dir: PathBuf,
    pub locale_code: String,
    pub xa_count: usize,
    pub str_count: usize,
    pub fdat_installed: bool,
    pub jp_subs_installed: bool,
    pub menus_installed: bool,
    pub total_bytes: u64,
}

/// Resolve the effective destination directory for a detected locale code:
/// - `.../locale` -> `.../locale/<code>`
/// - `.../locale/jp` when installing a non-`jp` locale -> `.../locale/<code>`
/// - Any other explicit path is preserved as-is.
pub fn resolve_locale_out_dir(out_dir: &Path, locale_code: &str) -> PathBuf {
    let last = out_dir
        .file_name()
        .and_then(|s| s.to_str())
        .unwrap_or("");
    if last.eq_ignore_ascii_case("locale") {
        return out_dir.join(locale_code);
    }
    if !locale_code.eq_ignore_ascii_case("jp") && last.eq_ignore_ascii_case("jp") {
        if let Some(parent) = out_dir.parent() {
            let pname = parent
                .file_name()
                .and_then(|s| s.to_str())
                .unwrap_or("");
            if pname.eq_ignore_ascii_case("locale") {
                return parent.join(locale_code);
            }
        }
    }
    out_dir.to_path_buf()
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

pub fn inspect_voice_disc(path: &Path) -> Result<VoiceDiscProbe, String> {
    let mut iso = IsoDisc::open(path)?;
    let files = iso.list_files()?;
    let mut boot_name = String::new();
    let mut xa_count = 0usize;
    let mut str_count = 0usize;
    let mut fdat_entry: Option<DiscFile> = None;
    let mut has_rtim = false;

    for f in &files {
        let norm = normalize_iso_path(&f.path);
        if boot_name.is_empty() && !norm.contains('/') && (
            norm.starts_with("SLPS_") || norm.starts_with("SCPS_") ||
            norm.starts_with("SLUS_") || norm.starts_with("SCUS_") ||
            norm.starts_with("SLES_") || norm.starts_with("SCES_")
        ) {
            boot_name = norm.clone();
        }
        if VOICE_XA_FILES.contains(&norm.as_str()) {
            xa_count += 1;
        } else if ENDING_STR_FILES.contains(&norm.as_str()) {
            str_count += 1;
        } else if norm == VOICE_FDAT_FILE {
            fdat_entry = Some(f.clone());
        } else if norm == RTIM_ARCHIVE_FILE {
            has_rtim = true;
        }
    }

    let has_fdat = fdat_entry.is_some();
    if xa_count < VOICE_XA_FILES.len() {
        return Err(format!(
            "Incomplete voice disc: found {xa_count}/{} voice XA files in {}.",
            VOICE_XA_FILES.len(),
            path.display()
        ));
    }

    let is_japan = boot_name.starts_with("SLPS_") || boot_name.starts_with("SCPS_");
    let mut is_ptbr = false;
    if !is_japan {
        if let Some(ref fe) = fdat_entry {
            let mut hdr = [0u8; MODE2_F1_SIZE];
            if iso.read_f1_sector(fe.lba, &mut hdr).is_ok() {
                let count = u16::from_le_bytes([hdr[0], hdr[1]]) as usize;
                let total_sectors = fe.size.div_ceil(MODE2_F1_SIZE as u64) as u32;
                if count > 201 && 2 + 202 * 2 <= MODE2_F1_SIZE {
                    let s0 = u16::from_le_bytes([hdr[2 + 201 * 2], hdr[2 + 201 * 2 + 1]]) as u32;
                    if s0 < total_sectors {
                        let mut sec = [0u8; MODE2_F1_SIZE];
                        if iso.read_f1_sector(fe.lba + s0, &mut sec).is_ok() {
                            is_ptbr = sec.windows(b"Nova mensagem.".len()).any(|w| w == b"Nova mensagem.");
                        }
                    }
                }
            }
        }
    }
    let detected_locale = if is_ptbr { "pt-br" } else { "jp" }.to_string();
    Ok(VoiceDiscProbe {
        boot_name,
        is_japan,
        is_ptbr,
        detected_locale,
        xa_count,
        str_count,
        has_fdat,
        has_rtim,
    })
}

fn read_iso_f1_file(iso: &mut IsoDisc, entry: &DiscFile) -> Result<Vec<u8>, String> {
    let sectors = entry.size.div_ceil(MODE2_F1_SIZE as u64) as u32;
    let mut out = vec![0u8; (sectors as usize) * MODE2_F1_SIZE];
    let mut sec = [0u8; MODE2_F1_SIZE];
    for s in 0..sectors {
        iso.read_f1_sector(entry.lba + s, &mut sec)?;
        let dst_off = (s as usize) * MODE2_F1_SIZE;
        out[dst_off..dst_off + MODE2_F1_SIZE].copy_from_slice(&sec);
    }
    Ok(out)
}

fn unpack_fdat_entries(data: &[u8]) -> Result<Vec<Vec<u8>>, String> {
    if data.len() < MODE2_F1_SIZE {
        return Err("FDAT.T is smaller than one 2048-byte sector.".to_string());
    }
    let count = u16::from_le_bytes([data[0], data[1]]) as usize;
    if count == 0 || 2 + (count + 1) * 2 > MODE2_F1_SIZE {
        return Err(format!("Invalid FDAT.T entry count: {count}."));
    }
    let total_sectors = data.len() / MODE2_F1_SIZE;
    let mut offs = Vec::with_capacity(count + 1);
    for i in 0..=count {
        let pos = 2 + i * 2;
        let off = u16::from_le_bytes([data[pos], data[pos + 1]]) as usize;
        offs.push(off);
    }
    let mut entries = Vec::with_capacity(count);
    for i in 0..count {
        let s0 = offs[i];
        let s1 = offs[i + 1];
        if s1 < s0 || s1 > total_sectors {
            return Err(format!(
                "Invalid FDAT.T offset range for entry {i}: {s0}..{s1} (max {total_sectors})."
            ));
        }
        entries.push(data[s0 * MODE2_F1_SIZE..s1 * MODE2_F1_SIZE].to_vec());
    }
    Ok(entries)
}

fn pack_fdat_entries(entries: &[Vec<u8>]) -> Result<Vec<u8>, String> {
    let count = entries.len();
    if count == 0 || 2 + (count + 1) * 2 > MODE2_F1_SIZE {
        return Err(format!("Invalid FDAT.T pack count: {count}."));
    }
    let mut total_sectors = 1usize;
    let mut offs = Vec::with_capacity(count + 1);
    offs.push(total_sectors);
    for entry in entries {
        let secs = entry.len().div_ceil(MODE2_F1_SIZE);
        total_sectors = total_sectors
            .checked_add(secs)
            .ok_or_else(|| "FDAT.T sector count overflow.".to_string())?;
        if total_sectors > u16::MAX as usize {
            return Err(format!(
                "Spliced FDAT.T exceeds 16-bit sector table limit ({total_sectors} sectors)."
            ));
        }
        offs.push(total_sectors);
    }
    let mut out = vec![0u8; total_sectors * MODE2_F1_SIZE];
    out[0..2].copy_from_slice(&(count as u16).to_le_bytes());
    for (i, &off) in offs.iter().enumerate() {
        let pos = 2 + i * 2;
        out[pos..pos + 2].copy_from_slice(&(off as u16).to_le_bytes());
    }
    for (i, entry) in entries.iter().enumerate() {
        let dst_off = offs[i] * MODE2_F1_SIZE;
        out[dst_off..dst_off + entry.len()].copy_from_slice(entry);
    }
    Ok(out)
}

fn walk_len_blocks(entry: &[u8], expected: usize) -> Option<Vec<&[u8]>> {
    let mut blocks = Vec::with_capacity(expected);
    let mut off = 0usize;
    for _ in 0..expected {
        if off + 4 > entry.len() {
            return None;
        }
        let len = u32::from_le_bytes([
            entry[off],
            entry[off + 1],
            entry[off + 2],
            entry[off + 3],
        ]) as usize;
        off += 4;
        if off + len > entry.len() {
            return None;
        }
        blocks.push(&entry[off..off + len]);
        off += len;
    }
    Some(blocks)
}

fn finalize_t_archive_entry(raw: &mut Vec<u8>) {
    let min_len = raw.len() + 4;
    let padded_len = min_len.div_ceil(MODE2_F1_SIZE) * MODE2_F1_SIZE;
    raw.resize(padded_len, 0);
    let body_end = padded_len - 4;
    let mut sum = 0x1234_5678u32;
    for chunk in raw[..body_end].chunks_exact(4) {
        sum = sum.wrapping_add(u32::from_le_bytes([chunk[0], chunk[1], chunk[2], chunk[3]]));
    }
    raw[body_end..padded_len].copy_from_slice(&sum.to_le_bytes());
}

fn splice_jp_voices_into_usa_fdat(usa_fdat: &[u8], jp_fdat: &[u8]) -> Result<(Vec<u8>, usize), String> {
    let mut usa_entries = unpack_fdat_entries(usa_fdat)?;
    let jp_entries = unpack_fdat_entries(jp_fdat)?;
    if usa_entries.len() < 201 || usa_entries.len() != jp_entries.len() {
        return Err(format!(
            "FDAT.T entry count mismatch: USA={} vs JP={}.",
            usa_entries.len(),
            jp_entries.len()
        ));
    }

    let mut spliced = 0usize;
    for idx in (1..200).step_by(2) {
        if usa_entries[idx].is_empty() || jp_entries[idx].is_empty() {
            continue;
        }
        let Some(usa_blocks) = walk_len_blocks(&usa_entries[idx], 19) else {
            continue;
        };
        let Some(jp_blocks) = walk_len_blocks(&jp_entries[idx], 19) else {
            continue;
        };
        let mut out_blocks = usa_blocks.clone();
        let mut changed = false;
        for &bi in VOICE_MISSION_BLOCK_INDICES {
            if usa_blocks[bi] != jp_blocks[bi] {
                out_blocks[bi] = jp_blocks[bi];
                changed = true;
            }
        }
        if changed {
            let mut raw = Vec::new();
            for blk in out_blocks {
                raw.extend_from_slice(&(blk.len() as u32).to_le_bytes());
                raw.extend_from_slice(blk);
            }
            finalize_t_archive_entry(&mut raw);
            usa_entries[idx] = raw;
            spliced += 1;
        }
    }

    let packed = pack_fdat_entries(&usa_entries)?;
    Ok((packed, spliced))
}

fn extract_jp_fdat200_subs(jp_fdat: &[u8]) -> Result<Vec<u8>, String> {
    let entries = unpack_fdat_entries(jp_fdat)?;
    if entries.len() <= 200 {
        return Err("JP FDAT.T missing system entry 200.".to_string());
    }
    let blocks = walk_len_blocks(&entries[200], 8)
        .ok_or_else(|| "JP FDAT_200 does not contain expected 8 length-prefixed blocks.".to_string())?;
    let mut out = Vec::new();
    for bi in 4..=6 {
        let len = blocks[bi].len();
        if len <= 64 || len > 16384 {
            return Err(format!("JP FDAT_200 subtitle block {bi} has unexpected size {len}."));
        }
        out.extend_from_slice(&(len as u32).to_le_bytes());
        out.extend_from_slice(blocks[bi]);
    }
    Ok(out)
}

fn extract_rtim100_font_from_bytes(buf: &[u8], include_page2: bool) -> Result<Vec<u8>, String> {
    let mut page1: Option<&[u8]> = None;
    let mut page2: Option<&[u8]> = None;
    let mut pos = 0usize;
    while pos + 8 <= buf.len() {
        let magic = u32::from_le_bytes([buf[pos], buf[pos + 1], buf[pos + 2], buf[pos + 3]]);
        if magic != 0x10 {
            break;
        }
        let flags = u32::from_le_bytes([buf[pos + 4], buf[pos + 5], buf[pos + 6], buf[pos + 7]]);
        let mut p = pos + 8;
        if (flags & 8) != 0 {
            if p + 4 > buf.len() {
                break;
            }
            let clen = u32::from_le_bytes([buf[p], buf[p + 1], buf[p + 2], buf[p + 3]]) as usize;
            if clen < 12 || p + clen > buf.len() {
                break;
            }
            p += clen;
        }
        if p + 12 > buf.len() {
            break;
        }
        let plen = u32::from_le_bytes([buf[p], buf[p + 1], buf[p + 2], buf[p + 3]]) as usize;
        let px = u16::from_le_bytes([buf[p + 4], buf[p + 5]]);
        let py = u16::from_le_bytes([buf[p + 6], buf[p + 7]]);
        if plen < 12 || p + plen > buf.len() {
            break;
        }
        let end = p + plen;
        if (flags & 3) == 0 && px == 832 && py == 256 && page1.is_none() {
            page1 = Some(&buf[pos..end]);
        } else if include_page2 && (flags & 3) == 0 && px == 896 && py == 256 && page2.is_none() {
            page2 = Some(&buf[pos..end]);
        }
        pos = end;
    }

    let Some(p1) = page1 else {
        return Err("Subtitle font TIM (4-bit at VRAM 832,256) not found in RTIM[0x64].".to_string());
    };
    let mut out = Vec::with_capacity(p1.len() + page2.map_or(0, |s| s.len()));
    out.extend_from_slice(p1);
    if let Some(p2) = page2 {
        out.extend_from_slice(p2);
    }
    Ok(out)
}

fn extract_rtim100_font(
    iso: &mut IsoDisc,
    rtim_entry: &DiscFile,
    include_page2: bool,
) -> Result<Vec<u8>, String> {
    let total_sectors = rtim_entry.size.div_ceil(MODE2_F1_SIZE as u64) as u32;
    let mut hdr = [0u8; MODE2_F1_SIZE];
    iso.read_f1_sector(rtim_entry.lba, &mut hdr)?;
    let count = u16::from_le_bytes([hdr[0], hdr[1]]) as usize;
    if count <= 0x64 || 2 + (count + 1) * 2 > MODE2_F1_SIZE {
        return Err(format!("RTIM.T does not contain entry 0x64 (count={count})."));
    }
    let off0 = u16::from_le_bytes([hdr[2 + 0x64 * 2], hdr[2 + 0x64 * 2 + 1]]) as u32;
    let off1 = u16::from_le_bytes([hdr[2 + 0x65 * 2], hdr[2 + 0x65 * 2 + 1]]) as u32;
    if off1 <= off0 || off1 > total_sectors {
        return Err(format!("Invalid RTIM.T entry 0x64 sector range {off0}..{off1}."));
    }
    let nsec = off1 - off0;
    let mut buf = vec![0u8; (nsec as usize) * MODE2_F1_SIZE];
    let mut sec = [0u8; MODE2_F1_SIZE];
    for s in 0..nsec {
        iso.read_f1_sector(rtim_entry.lba + off0 + s, &mut sec)?;
        let dst = (s as usize) * MODE2_F1_SIZE;
        buf[dst..dst + MODE2_F1_SIZE].copy_from_slice(&sec);
    }

    extract_rtim100_font_from_bytes(&buf, include_page2)
}

fn write_overlay_file(
    out_dir: &Path,
    canon: &str,
    sectors: u32,
    bytes: &[u8],
    manifest_lines: &mut Vec<String>,
) -> Result<(), String> {
    let dest = out_dir.join(canon);
    if let Some(parent) = dest.parent() {
        fs::create_dir_all(parent)
            .map_err(|e| format!("Failed to create {}: {e}", parent.display()))?;
    }
    fs::write(&dest, bytes).map_err(|e| format!("Failed writing {}: {e}", dest.display()))?;
    manifest_lines.push(format!("{sectors} {} {canon}", sha1_hex(bytes)));
    Ok(())
}

fn write_locale_ini(
    out_dir: &Path,
    code: &str,
    name: &str,
    encoding: &str,
    literal_braces: bool,
) -> Result<(), String> {
    let path = out_dir.join("locale.ini");
    let body = if literal_braces {
        format!("code={code}\nname={name}\nencoding={encoding}\nliteral_braces=1\n")
    } else {
        format!("code={code}\nname={name}\nencoding={encoding}\n")
    };
    fs::write(&path, body).map_err(|e| format!("Failed writing {}: {e}", path.display()))
}

fn load_usa_base_fdat(out_dir: &Path, base_disc_path: Option<&Path>) -> Result<Vec<u8>, String> {
    if let Some(parent) = out_dir.parent() {
        let one_up = parent.join("disc").join(VOICE_FDAT_FILE);
        if one_up.is_file() {
            return fs::read(&one_up)
                .map_err(|e| format!("Failed reading USA base {}: {e}", one_up.display()));
        }
        if let Some(grandparent) = parent.parent() {
            let two_up = grandparent.join("disc").join(VOICE_FDAT_FILE);
            if two_up.is_file() {
                return fs::read(&two_up)
                    .map_err(|e| format!("Failed reading USA base {}: {e}", two_up.display()));
            }
        }
    }
    if let Some(usa_disc) = base_disc_path {
        let mut iso = IsoDisc::open(usa_disc)?;
        let files = iso.list_files()?;
        let entry = files
            .iter()
            .find(|f| normalize_iso_path(&f.path) == VOICE_FDAT_FILE)
            .ok_or_else(|| {
                format!(
                    "GG/COM/FDAT.T not found in USA base disc {}.",
                    usa_disc.display()
                )
            })?;
        return read_iso_f1_file(&mut iso, entry);
    }
    Err("USA base GG/COM/FDAT.T not found. Install USA game assets first or pass --disc <USA_DISC>.".to_string())
}

fn is_jp_xa_or_str_file(path: &str) -> Option<(OverlayKind, &'static str)> {
    let norm = normalize_iso_path(path);
    for &p in VOICE_XA_FILES {
        if norm == p {
            return Some((OverlayKind::VoiceXa, p));
        }
    }
    for &p in ALL_STR_FILES {
        if norm == p {
            return Some((OverlayKind::EndingStr, p));
        }
    }
    None
}

fn is_sjis_lead(b: u8) -> bool {
    (0x81..=0x9F).contains(&b) || (0xE0..=0xFC).contains(&b)
}

fn unpack_t_archive(data: &[u8]) -> Result<Vec<Vec<u8>>, String> {
    if data.len() < MODE2_F1_SIZE {
        return Err("Archive smaller than one CD sector.".to_string());
    }
    let count = u16::from_le_bytes([data[0], data[1]]) as usize;
    if count == 0 || 2 + (count + 1) * 2 > MODE2_F1_SIZE {
        return Err(format!("Invalid archive entry count: {count}."));
    }
    let total_sectors = data.len() / MODE2_F1_SIZE;
    let mut offs = Vec::with_capacity(count + 1);
    for i in 0..=count {
        let pos = 2 + i * 2;
        offs.push(u16::from_le_bytes([data[pos], data[pos + 1]]) as usize);
    }
    let mut entries = Vec::with_capacity(count);
    for i in 0..count {
        let s0 = offs[i];
        let mut s1 = offs[i + 1];
        if s1 == 0 && i + 1 == count {
            s1 = s0;
        }
        if s1 < s0 || s1 > total_sectors {
            return Err(format!(
                "Invalid archive offset range for entry {i}: {s0}..{s1} (max {total_sectors})."
            ));
        }
        entries.push(data[s0 * MODE2_F1_SIZE..s1 * MODE2_F1_SIZE].to_vec());
    }
    Ok(entries)
}

fn normalize_jp_mis_t(jp_mis: &[u8]) -> Result<Vec<u8>, String> {
    let mut entries = unpack_t_archive(jp_mis)?;
    if entries.len() <= 0x331 {
        return Err(format!(
            "JP MIS.T missing part description entry 0x331 (count={}).",
            entries.len()
        ));
    }
    let src = &entries[0x331];
    let mut repacked = Vec::new();
    let mut pos = 0usize;
    while pos < src.len() {
        let mut end = pos;
        while end + 1 < src.len() && !(src[end] == b'\r' && src[end + 1] == b'\n') {
            end += 1;
        }
        let has_crlf = end + 1 < src.len() && src[end] == b'\r' && src[end + 1] == b'\n';
        let raw_line = &src[pos..end];
        if !has_crlf && raw_line.iter().all(|&b| b == 0) {
            break;
        }
        let mut trimmed_end = raw_line.len();
        while trimmed_end > 0 && raw_line[trimmed_end - 1] == 0 {
            trimmed_end -= 1;
        }
        let clean = &raw_line[..trimmed_end];
        let mut rec = [0u8; 78];
        let mut out_len = 0usize;
        let mut i = 0usize;
        while i < clean.len() {
            if is_sjis_lead(clean[i]) && i + 1 < clean.len() {
                if out_len + 2 > 76 {
                    break;
                }
                rec[out_len] = clean[i];
                rec[out_len + 1] = clean[i + 1];
                out_len += 2;
                i += 2;
            } else {
                if out_len + 1 > 76 {
                    break;
                }
                rec[out_len] = clean[i];
                out_len += 1;
                i += 1;
            }
        }
        // func_80093C3C copies 2 bytes at a time until 0x0D; keep length before CR even.
        if (out_len % 2) == 1 {
            rec[out_len] = b' ';
            out_len += 1;
        }
        rec[out_len] = b'\r';
        rec[out_len + 1] = b'\n';
        repacked.extend_from_slice(&rec);
        pos = if has_crlf { end + 2 } else { src.len() };
    }
    const MIN_PART_DESC_BYTES: usize = 0xC31 * 4;
    if repacked.len() < MIN_PART_DESC_BYTES {
        repacked.resize(MIN_PART_DESC_BYTES, 0);
    }
    finalize_t_archive_entry(&mut repacked);
    entries[0x331] = repacked;
    pack_fdat_entries(&entries)
}

const JP_UI_STRINGS: &[(&str, &[u8])] = &[
    ("opt_cat_audio", &[0x83, 0x49, 0x81, 0x5B, 0x83, 0x66, 0x83, 0x42, 0x83, 0x49]), // オーディオ
    ("opt_cat_vs", &[0x82, 0x75, 0x82, 0x72, 0x90, 0xDD, 0x92, 0xE8]), // ＶＳ設定
    ("opt_cat_gfx", &[0x83, 0x4F, 0x83, 0x89, 0x83, 0x74, 0x83, 0x42, 0x83, 0x62, 0x83, 0x4E]), // グラフィック
    ("opt_cat_game", &[0x83, 0x51, 0x81, 0x5B, 0x83, 0x80, 0x90, 0xDD, 0x92, 0xE8]), // ゲーム設定
    ("opt_cat_desc_audio", &[0x89, 0xB9, 0x97, 0xCA, 0x82, 0xC6, 0x89, 0xB9, 0x8A, 0x79, 0x82, 0xCC, 0x90, 0xDD, 0x92, 0xE8, 0x82, 0xF0, 0x82, 0xB5, 0x82, 0xDC, 0x82, 0xB7, 0x3E]), // 音量と音楽の設定をします>
    ("opt_cat_desc_vs", &[0x82, 0x75, 0x82, 0x72, 0x82, 0xCC, 0x83, 0x58, 0x83, 0x65, 0x81, 0x5B, 0x83, 0x57, 0x82, 0xC6, 0x8E, 0x9E, 0x8A, 0xD4, 0x90, 0xDD, 0x92, 0xE8, 0x3E]), // ＶＳのステージと時間設定>
    ("opt_cat_desc_gfx", &[0x89, 0xE6, 0x96, 0xCA, 0x82, 0xC6, 0x95, 0x60, 0x89, 0xE6, 0x82, 0xCC, 0x90, 0xDD, 0x92, 0xE8, 0x82, 0xF0, 0x82, 0xB5, 0x82, 0xDC, 0x82, 0xB7, 0x3E]), // 画面と描画の設定をします>
    ("opt_cat_desc_game", &[0x83, 0x51, 0x81, 0x5B, 0x83, 0x80, 0x82, 0xC6, 0x8E, 0x9A, 0x96, 0x8B, 0x82, 0xE2, 0x93, 0xAE, 0x89, 0xE6, 0x82, 0xCC, 0x90, 0xDD, 0x92, 0xE8, 0x3E]), // ゲームと字幕や動画の設定>
    ("opt_master_vol", &[0x91, 0x53, 0x91, 0xCC, 0x89, 0xB9, 0x97, 0xCA]), // 全体音量
    ("opt_bgm_vol", &[0x82, 0x61, 0x82, 0x66, 0x82, 0x6C, 0x89, 0xB9, 0x97, 0xCA]), // ＢＧＭ音量
    ("opt_hq_spu", &[0x82, 0x72, 0x82, 0x6F, 0x82, 0x74, 0x89, 0xB9, 0x8E, 0xBF]), // ＳＰＵ音質
    ("opt_voice_lang", &[0x89, 0xB9, 0x90, 0xBA, 0x8C, 0xBE, 0x8C, 0xEA]), // 音声言語
    ("opt_sub_lang", &[0x8E, 0x9A, 0x96, 0x8B, 0x8C, 0xBE, 0x8C, 0xEA]), // 字幕言語
    ("opt_custom_music", &[0x83, 0x4A, 0x83, 0x58, 0x83, 0x5E, 0x83, 0x80, 0x89, 0xB9, 0x8A, 0x79]), // カスタム音楽
    ("opt_music_shuffle", &[0x83, 0x56, 0x83, 0x83, 0x83, 0x62, 0x83, 0x74, 0x83, 0x8B]), // シャッフル
    ("opt_music_loop", &[0x8B, 0xC8, 0x83, 0x8B, 0x81, 0x5B, 0x83, 0x76]), // 曲ループ
    ("opt_seamless_loop", &[0x8A, 0x8A, 0x82, 0xE7, 0x82, 0xA9, 0x83, 0x8B, 0x81, 0x5B, 0x83, 0x76]), // 滑らかループ
    ("opt_crossfade", &[0x83, 0x4E, 0x83, 0x8D, 0x83, 0x58, 0x83, 0x74, 0x83, 0x46, 0x83, 0x68]), // クロスフェド
    ("opt_finish_track", &[0x8B, 0xC8, 0x8F, 0x49, 0x97, 0xB9, 0x8C, 0xE3, 0x90, 0xD8, 0x91, 0xD6]), // 曲終了後切替
    ("opt_orig_in_mix", &[0x8C, 0xB4, 0x8B, 0xC8, 0x82, 0xE0, 0x8A, 0xDC, 0x82, 0xDF, 0x82, 0xE9]), // 原曲も含める
    ("opt_normalize_vol", &[0x89, 0xB9, 0x97, 0xCA, 0x8B, 0xCF, 0x88, 0xEA, 0x89, 0xBB]), // 音量均一化
    ("opt_live_reload", &[0x8E, 0xA9, 0x93, 0xAE, 0x8D, 0xC4, 0x93, 0xC7, 0x8D, 0x9E]), // 自動再読込
    ("opt_next_track", &[0x8E, 0x9F, 0x82, 0xCC, 0x8B, 0xC8, 0x82, 0xD6]), // 次の曲へ
    ("opt_desc_master_vol", &[0x91, 0x53, 0x91, 0xCC, 0x82, 0xCC, 0x89, 0xB9, 0x97, 0xCA, 0x82, 0xF0, 0x92, 0xB2, 0x90, 0xDF, 0x82, 0xB5, 0x82, 0xDC, 0x82, 0xB7, 0x3E]), // 全体の音量を調節します>
    ("opt_desc_bgm_vol", &[0x82, 0x61, 0x82, 0x66, 0x82, 0x6C, 0x89, 0xB9, 0x97, 0xCA, 0x82, 0xF0, 0x92, 0xB2, 0x90, 0xDF, 0x82, 0xB5, 0x82, 0xDC, 0x82, 0xB7, 0x3E]), // ＢＧＭ音量を調節します>
    ("opt_desc_hq_spu", &[0x82, 0x72, 0x82, 0x6F, 0x82, 0x74, 0x95, 0xE2, 0x8A, 0xD4, 0x95, 0xFB, 0x8E, 0xAE, 0x82, 0xF0, 0x90, 0xD8, 0x91, 0xD6, 0x82, 0xDC, 0x82, 0xB7, 0x3E]), // ＳＰＵ補間方式を切替ます>
    ("opt_desc_voice_lang", &[0x89, 0xB9, 0x90, 0xBA, 0x82, 0xCC, 0x8C, 0xBE, 0x8C, 0xEA, 0x82, 0xF0, 0x91, 0x49, 0x91, 0xF0, 0x82, 0xB5, 0x82, 0xDC, 0x82, 0xB7, 0x3E]), // 音声の言語を選択します>
    ("opt_desc_sub_lang", &[0x94, 0x43, 0x96, 0xB1, 0x92, 0x86, 0x82, 0xCC, 0x8E, 0x9A, 0x96, 0x8B, 0x8C, 0xBE, 0x8C, 0xEA, 0x82, 0xF0, 0x91, 0x49, 0x91, 0xF0, 0x3E]), // 任務中の字幕言語を選択>
    ("opt_desc_sub_no_pack", &[0x83, 0x49, 0x83, 0x74, 0x82, 0xA9, 0x89, 0x70, 0x8C, 0xEA, 0x81, 0x69, 0x97, 0x76, 0x83, 0x70, 0x83, 0x62, 0x83, 0x4E, 0x93, 0xB1, 0x93, 0xFC, 0x81, 0x6A, 0x3E]), // オフか英語（要パック導入）>
    ("opt_desc_no_pack", &[0x89, 0x70, 0x8C, 0xEA, 0x82, 0xCC, 0x82, 0xDD, 0x81, 0x69, 0x97, 0x76, 0x83, 0x70, 0x83, 0x62, 0x83, 0x4E, 0x93, 0xB1, 0x93, 0xFC, 0x81, 0x6A, 0x3E]), // 英語のみ（要パック導入）>
    ("opt_desc_custom_music", &[0x83, 0x4A, 0x83, 0x58, 0x83, 0x5E, 0x83, 0x80, 0x89, 0xB9, 0x8A, 0x79, 0x82, 0xF0, 0x8D, 0xC4, 0x90, 0xB6, 0x82, 0xB5, 0x82, 0xDC, 0x82, 0xB7, 0x3E]), // カスタム音楽を再生します>
    ("opt_desc_music_shuffle", &[0x89, 0xB9, 0x8A, 0x79, 0x82, 0xF0, 0x83, 0x89, 0x83, 0x93, 0x83, 0x5F, 0x83, 0x80, 0x82, 0xC9, 0x8D, 0xC4, 0x90, 0xB6, 0x3E]), // 音楽をランダムに再生>
    ("opt_desc_music_loop", &[0x83, 0x4A, 0x83, 0x58, 0x83, 0x5E, 0x83, 0x80, 0x89, 0xB9, 0x8A, 0x79, 0x82, 0xF0, 0x83, 0x8B, 0x81, 0x5B, 0x83, 0x76, 0x8D, 0xC4, 0x90, 0xB6, 0x3E]), // カスタム音楽をループ再生>
    ("opt_desc_seamless_loop", &[0x83, 0x8B, 0x81, 0x5B, 0x83, 0x76, 0x8C, 0x71, 0x96, 0xDA, 0x82, 0xF0, 0x8A, 0x8A, 0x82, 0xE7, 0x82, 0xA9, 0x82, 0xC9, 0x92, 0xB2, 0x90, 0xAE, 0x3E]), // ループ繋目を滑らかに調整>
    ("opt_desc_crossfade", &[0x8B, 0xC8, 0x90, 0xD8, 0x91, 0xD6, 0x8E, 0x9E, 0x82, 0xCC, 0x83, 0x74, 0x83, 0x46, 0x81, 0x5B, 0x83, 0x68, 0x8E, 0x9E, 0x8A, 0xD4, 0x3E]), // 曲切替時のフェード時間>
    ("opt_desc_finish_track", &[0x8B, 0xC8, 0x82, 0xCC, 0x8F, 0x49, 0x82, 0xED, 0x82, 0xE8, 0x82, 0xC9, 0x8E, 0x9F, 0x82, 0xCC, 0x8B, 0xC8, 0x82, 0xD6, 0x90, 0xD8, 0x91, 0xD6, 0x3E]), // 曲の終わりに次の曲へ切替>
    ("opt_desc_orig_in_mix", &[0x8C, 0xB4, 0x8B, 0xC8, 0x82, 0x61, 0x82, 0x66, 0x82, 0x6C, 0x82, 0xE0, 0x8D, 0xAC, 0x82, 0xBA, 0x82, 0xC4, 0x8D, 0xC4, 0x90, 0xB6, 0x3E]), // 原曲ＢＧＭも混ぜて再生>
    ("opt_desc_normalize_vol", &[0x8B, 0xC8, 0x82, 0xB2, 0x82, 0xC6, 0x82, 0xCC, 0x89, 0xB9, 0x97, 0xCA, 0x82, 0xF0, 0x8B, 0xCF, 0x88, 0xEA, 0x82, 0xC9, 0x92, 0xB2, 0x90, 0xAE, 0x3E]), // 曲ごとの音量を均一に調整>
    ("opt_desc_live_reload", &[0x95, 0xCF, 0x8D, 0x58, 0x82, 0xB5, 0x82, 0xBD, 0x89, 0xB9, 0x8A, 0x79, 0x82, 0xF0, 0x8E, 0xA9, 0x93, 0xAE, 0x8D, 0xC4, 0x93, 0xC7, 0x8D, 0x9E, 0x3E]), // 変更した音楽を自動再読込>
    ("opt_desc_next_track", &[0x8E, 0x9F, 0x82, 0xCC, 0x83, 0x4A, 0x83, 0x58, 0x83, 0x5E, 0x83, 0x80, 0x8B, 0xC8, 0x82, 0xD6, 0x90, 0x69, 0x82, 0xDD, 0x82, 0xDC, 0x82, 0xB7, 0x3E]), // 次のカスタム曲へ進みます>
    ("opt_vs_stage", &[0x82, 0x75, 0x82, 0x72, 0x83, 0x7D, 0x83, 0x62, 0x83, 0x76, 0x8F, 0x87]), // ＶＳマップ順
    ("opt_vs_maps", &[0x82, 0x75, 0x82, 0x72, 0x83, 0x7D, 0x83, 0x62, 0x83, 0x76, 0x90, 0x94]), // ＶＳマップ数
    ("opt_vs_link_map", &[0x92, 0xCA, 0x90, 0x4D, 0x83, 0x7D, 0x83, 0x62, 0x83, 0x76]), // 通信マップ
    ("opt_vs_time", &[0x91, 0xCE, 0x90, 0xED, 0x8E, 0x9E, 0x8A, 0xD4, 0x90, 0xA7, 0x8C, 0xC0]), // 対戦時間制限
    ("opt_vs_auto_p2", &[0x8E, 0xA9, 0x93, 0xAE, 0x82, 0x6F, 0x82, 0x51, 0x90, 0xDD, 0x92, 0xE8]), // 自動Ｐ２設定
    ("opt_vs_autoload", &[0x8E, 0xA9, 0x93, 0xAE, 0x83, 0x66, 0x81, 0x5B, 0x83, 0x5E, 0x93, 0xC7]), // 自動データ読
    ("opt_vs_delay", &[0x93, 0xFC, 0x97, 0xCD, 0x92, 0x78, 0x89, 0x84]), // 入力遅延
    ("opt_vs_netgraph", &[0x92, 0xCA, 0x90, 0x4D, 0x83, 0x4F, 0x83, 0x89, 0x83, 0x74]), // 通信グラフ
    ("opt_desc_vs_stage", &[0x91, 0xCE, 0x90, 0xED, 0x8E, 0x9E, 0x82, 0xCC, 0x83, 0x7D, 0x83, 0x62, 0x83, 0x76, 0x91, 0x49, 0x91, 0xF0, 0x95, 0xFB, 0x96, 0x40, 0x3E]), // 対戦時のマップ選択方法>
    ("opt_desc_vs_maps", &[0x91, 0x53, 0x82, 0x50, 0x82, 0x4F, 0x8E, 0xED, 0x82, 0xDC, 0x82, 0xBD, 0x82, 0xCD, 0x95, 0x57, 0x8F, 0x80, 0x82, 0x54, 0x8E, 0xED, 0x3E]), // 全１０種または標準５種>
    ("opt_desc_vs_link_map", &[0x92, 0xCA, 0x90, 0x4D, 0x91, 0xCE, 0x90, 0xED, 0x83, 0x7D, 0x83, 0x62, 0x83, 0x76, 0x82, 0xF0, 0x91, 0x49, 0x91, 0xF0, 0x3E]), // 通信対戦マップを選択>
    ("opt_desc_vs_time", &[0x91, 0xCE, 0x90, 0xED, 0x8E, 0x9E, 0x82, 0xCC, 0x90, 0xA7, 0x8C, 0xC0, 0x8E, 0x9E, 0x8A, 0xD4, 0x82, 0xF0, 0x95, 0xCF, 0x8D, 0x58, 0x3E]), // 対戦時の制限時間を変更>
    ("opt_desc_vs_auto_p2", &[0x95, 0x94, 0x95, 0x69, 0x82, 0xCC, 0x8F, 0xAD, 0x82, 0xC8, 0x82, 0xA2, 0x8B, 0x40, 0x91, 0xCC, 0x82, 0xF0, 0x82, 0x6F, 0x82, 0x51, 0x82, 0xC9, 0x3E]), // 部品の少ない機体をＰ２に>
    ("opt_desc_vs_autoload", &[0x82, 0x75, 0x82, 0x72, 0x8A, 0x4A, 0x8E, 0x6E, 0x8E, 0x9E, 0x82, 0xC9, 0x90, 0xE6, 0x93, 0xAA, 0x82, 0xF0, 0x8E, 0xA9, 0x93, 0xAE, 0x93, 0xC7, 0x3E]), // ＶＳ開始時に先頭を自動読>
    ("opt_desc_vs_delay", &[0x92, 0xCA, 0x90, 0x4D, 0x92, 0x78, 0x89, 0x84, 0x81, 0x69, 0x8E, 0xA9, 0x93, 0xAE, 0x81, 0x5E, 0x82, 0x4F, 0x81, 0x7C, 0x82, 0x53, 0x82, 0x65, 0x81, 0x6A, 0x3E]), // 通信遅延（自動／０－４Ｆ）>
    ("opt_desc_vs_netgraph", &[0x92, 0xCA, 0x90, 0x4D, 0x8F, 0xF3, 0x91, 0xD4, 0x95, 0x5C, 0x8E, 0xA6, 0x81, 0x69, 0x82, 0x65, 0x82, 0x52, 0x83, 0x4C, 0x81, 0x5B, 0x81, 0x6A, 0x3E]), // 通信状態表示（Ｆ３キー）>
    ("opt_gfx_renderer", &[0x95, 0x60, 0x89, 0xE6, 0x95, 0xFB, 0x8E, 0xAE]), // 描画方式
    ("opt_gfx_res", &[0x89, 0xF0, 0x91, 0x9C, 0x93, 0x78]), // 解像度
    ("opt_gfx_filter", &[0x8A, 0x67, 0x91, 0xE5, 0x95, 0xE2, 0x8A, 0xD4]), // 拡大補間
    ("opt_gfx_aspect", &[0x89, 0xE6, 0x96, 0xCA, 0x94, 0xE4, 0x97, 0xA6]), // 画面比率
    ("opt_gfx_ui_aspect", &[0x82, 0x74, 0x82, 0x68, 0x94, 0xE4, 0x97, 0xA6]), // ＵＩ比率
    ("opt_gfx_pgxp", &[0x82, 0x6F, 0x82, 0x66, 0x82, 0x77, 0x82, 0x6F, 0x8C, 0x60, 0x8F, 0xF3]), // ＰＧＸＰ形状
    ("opt_gfx_pgxp_tex", &[0x82, 0x6F, 0x82, 0x66, 0x82, 0x77, 0x82, 0x6F, 0x95, 0xE2, 0x90, 0xB3]), // ＰＧＸＰ補正
    ("opt_gfx_pgxp_zbuf", &[0x82, 0x6F, 0x82, 0x66, 0x82, 0x77, 0x82, 0x6F, 0x90, 0x5B, 0x93, 0x78]), // ＰＧＸＰ深度
    ("opt_gfx_sharpen", &[0x83, 0x56, 0x83, 0x83, 0x81, 0x5B, 0x83, 0x76, 0x83, 0x6C, 0x83, 0x58]), // シャープネス
    ("opt_gfx_scanlines", &[0x91, 0x96, 0x8D, 0xB8, 0x90, 0xFC]), // 走査線
    ("opt_gfx_fps", &[0x83, 0x74, 0x83, 0x8C, 0x81, 0x5B, 0x83, 0x80, 0x90, 0x94]), // フレーム数
    ("opt_gfx_fullscreen", &[0x83, 0x74, 0x83, 0x8B, 0x89, 0xE6, 0x96, 0xCA]), // フル画面
    ("opt_gfx_vsync", &[0x90, 0x82, 0x92, 0xBC, 0x93, 0xAF, 0x8A, 0xFA]), // 垂直同期
    ("opt_gfx_movie_flt", &[0x93, 0xAE, 0x89, 0xE6, 0x95, 0xE2, 0x8A, 0xD4]), // 動画補間
    ("opt_gfx_draw_dist", &[0x95, 0x60, 0x89, 0xE6, 0x8B, 0x97, 0x97, 0xA3]), // 描画距離
    ("opt_gfx_slowdown", &[0x8F, 0x88, 0x97, 0x9D, 0x97, 0x8E, 0x82, 0xBF, 0x8D, 0xC4, 0x8C, 0xBB]), // 処理落ち再現
    ("opt_gfx_mipmaps", &[0x83, 0x7E, 0x83, 0x62, 0x83, 0x76, 0x83, 0x7D, 0x83, 0x62, 0x83, 0x76]), // ミップマップ
    ("opt_gfx_aniso", &[0x88, 0xD9, 0x95, 0xFB, 0x90, 0xAB, 0x95, 0xE2, 0x8A, 0xD4]), // 異方性補間
    ("opt_gfx_hd_tex", &[0x48, 0x44, 0x83, 0x65, 0x83, 0x4E, 0x83, 0x58, 0x83, 0x60, 0x83, 0x83]), // HDテクスチャ
    ("opt_gfx_dump_tex", &[0x89, 0xE6, 0x91, 0x9C, 0x83, 0x5F, 0x83, 0x93, 0x83, 0x76]), // 画像ダンプ
    ("opt_gfx_color_depth", &[0x90, 0x46, 0x90, 0x5B, 0x93, 0x78]), // 色深度
    ("opt_desc_gfx_renderer", &[0x82, 0x75, 0x82, 0x95, 0x82, 0x8C, 0x82, 0x8B, 0x82, 0x81, 0x82, 0x8E, 0x82, 0xA9, 0x82, 0x62, 0x82, 0x6F, 0x82, 0x74, 0x95, 0x60, 0x89, 0xE6, 0x3E]), // ＶｕｌｋａｎかＣＰＵ描画>
    ("opt_desc_gfx_res", &[0x82, 0x52, 0x82, 0x63, 0x93, 0xE0, 0x95, 0x94, 0x89, 0xF0, 0x91, 0x9C, 0x93, 0x78, 0x82, 0xCC, 0x94, 0x7B, 0x97, 0xA6, 0x3E]), // ３Ｄ内部解像度の倍率>
    ("opt_desc_gfx_filter", &[0x89, 0xE6, 0x96, 0xCA, 0x8A, 0x67, 0x91, 0xE5, 0x82, 0xCC, 0x95, 0xE2, 0x8A, 0xD4, 0x95, 0xFB, 0x8E, 0xAE, 0x82, 0xF0, 0x91, 0x49, 0x91, 0xF0, 0x3E]), // 画面拡大の補間方式を選択>
    ("opt_desc_gfx_aspect", &[0x89, 0xE6, 0x96, 0xCA, 0x82, 0xCC, 0x8F, 0x63, 0x89, 0xA1, 0x94, 0xE4, 0x97, 0xA6, 0x82, 0xF0, 0x95, 0xCF, 0x8D, 0x58, 0x3E]), // 画面の縦横比率を変更>
    ("opt_desc_gfx_ui_aspect", &[0x82, 0x74, 0x82, 0x68, 0x82, 0xCC, 0x8F, 0x63, 0x89, 0xA1, 0x94, 0xE4, 0x97, 0xA6, 0x82, 0xF0, 0x95, 0xCF, 0x8D, 0x58, 0x3E]), // ＵＩの縦横比率を変更>
    ("opt_desc_gfx_pgxp", &[0x83, 0x7C, 0x83, 0x8A, 0x83, 0x53, 0x83, 0x93, 0x82, 0xCC, 0x97, 0x68, 0x82, 0xEA, 0x82, 0xF0, 0x8C, 0x79, 0x8C, 0xB8, 0x3E]), // ポリゴンの揺れを軽減>
    ("opt_desc_gfx_pgxp_tex", &[0x83, 0x65, 0x83, 0x4E, 0x83, 0x58, 0x83, 0x60, 0x83, 0x83, 0x82, 0xCC, 0x98, 0x63, 0x82, 0xDD, 0x82, 0xF0, 0x95, 0xE2, 0x90, 0xB3, 0x3E]), // テクスチャの歪みを補正>
    ("opt_desc_gfx_pgxp_zbuf", &[0x89, 0x9C, 0x8D, 0x73, 0x82, 0xAB, 0x82, 0xCC, 0x8F, 0x64, 0x82, 0xC8, 0x82, 0xE8, 0x82, 0xF0, 0x90, 0xB3, 0x8A, 0x6D, 0x82, 0xC9, 0x3E]), // 奥行きの重なりを正確に>
    ("opt_desc_gfx_sharpen", &[0x82, 0x52, 0x82, 0x63, 0x89, 0x66, 0x91, 0x9C, 0x82, 0xCC, 0x91, 0x4E, 0x96, 0xBE, 0x82, 0xB3, 0x82, 0xF0, 0x92, 0xB2, 0x90, 0xAE, 0x3E]), // ３Ｄ映像の鮮明さを調整>
    ("opt_desc_gfx_scanlines", &[0x83, 0x75, 0x83, 0x89, 0x83, 0x45, 0x83, 0x93, 0x8A, 0xC7, 0x95, 0x97, 0x82, 0xCC, 0x91, 0x96, 0x8D, 0xB8, 0x90, 0xFC, 0x3E]), // ブラウン管風の走査線>
    ("opt_desc_gfx_fps", &[0x82, 0x52, 0x82, 0x63, 0x95, 0x60, 0x89, 0xE6, 0x82, 0xCC, 0x83, 0x74, 0x83, 0x8C, 0x81, 0x5B, 0x83, 0x80, 0x90, 0x94, 0x3E]), // ３Ｄ描画のフレーム数>
    ("opt_desc_gfx_fullscreen", &[0x91, 0x53, 0x89, 0xE6, 0x96, 0xCA, 0x95, 0x5C, 0x8E, 0xA6, 0x82, 0xF0, 0x90, 0xD8, 0x91, 0xD6, 0x82, 0xA6, 0x82, 0xDC, 0x82, 0xB7, 0x3E]), // 全画面表示を切替えます>
    ("opt_desc_gfx_vsync", &[0x89, 0xE6, 0x96, 0xCA, 0x82, 0xCC, 0x90, 0x82, 0x92, 0xBC, 0x93, 0xAF, 0x8A, 0xFA, 0x82, 0xF0, 0x90, 0xD8, 0x91, 0xD6, 0x3E]), // 画面の垂直同期を切替>
    ("opt_desc_gfx_movie_flt", &[0x83, 0x80, 0x81, 0x5B, 0x83, 0x72, 0x81, 0x5B, 0x82, 0xCC, 0x8A, 0x67, 0x91, 0xE5, 0x95, 0xE2, 0x8A, 0xD4, 0x95, 0xFB, 0x8E, 0xAE, 0x3E]), // ムービーの拡大補間方式>
    ("opt_desc_gfx_draw_dist", &[0x89, 0x93, 0x8C, 0x69, 0x82, 0xCC, 0x95, 0x60, 0x89, 0xE6, 0x94, 0xCD, 0x88, 0xCD, 0x82, 0xF0, 0x89, 0xF0, 0x8F, 0x9C, 0x3E]), // 遠景の描画範囲を解除>
    ("opt_desc_gfx_slowdown", &[0x82, 0x6F, 0x82, 0x72, 0x82, 0x50, 0x82, 0xCC, 0x8F, 0x88, 0x97, 0x9D, 0x97, 0x8E, 0x82, 0xBF, 0x82, 0xF0, 0x8D, 0xC4, 0x8C, 0xBB, 0x3E]), // ＰＳ１の処理落ちを再現>
    ("opt_desc_gfx_mipmaps", &[0x82, 0x52, 0x82, 0x63, 0x89, 0xE6, 0x91, 0x9C, 0x83, 0x7E, 0x83, 0x62, 0x83, 0x76, 0x83, 0x7D, 0x83, 0x62, 0x83, 0x76, 0x97, 0x4C, 0x8C, 0xF8, 0x3E]), // ３Ｄ画像ミップマップ有効>
    ("opt_desc_gfx_aniso", &[0x88, 0xD9, 0x95, 0xFB, 0x90, 0xAB, 0x83, 0x74, 0x83, 0x42, 0x83, 0x8B, 0x83, 0x5E, 0x81, 0x69, 0x8D, 0xC5, 0x91, 0xE5, 0x82, 0x50, 0x82, 0x55, 0x81, 0x6A, 0x3E]), // 異方性フィルタ（最大１６）>
    ("opt_desc_gfx_hd_tex", &[0x82, 0x67, 0x82, 0x63, 0x83, 0x65, 0x83, 0x4E, 0x83, 0x58, 0x83, 0x60, 0x83, 0x83, 0x82, 0xF0, 0x93, 0xC7, 0x8D, 0x9E, 0x82, 0xDD, 0x3E]), // ＨＤテクスチャを読込み>
    ("opt_desc_gfx_dump_tex", &[0x95, 0x5C, 0x8E, 0xA6, 0x83, 0x65, 0x83, 0x4E, 0x83, 0x58, 0x83, 0x60, 0x83, 0x83, 0x82, 0xF0, 0x95, 0xDB, 0x91, 0xB6, 0x3E]), // 表示テクスチャを保存>
    ("opt_desc_gfx_color_depth", &[0x82, 0x50, 0x82, 0x54, 0x83, 0x72, 0x83, 0x62, 0x83, 0x67, 0x82, 0xA9, 0x82, 0x51, 0x82, 0x53, 0x83, 0x72, 0x83, 0x62, 0x83, 0x67, 0x90, 0x46, 0x3E]), // １５ビットか２４ビット色>
    ("opt_text_msg", &[0x94, 0x43, 0x96, 0xB1, 0x8E, 0x9A, 0x96, 0x8B, 0x95, 0x5C, 0x8E, 0xA6]), // 任務字幕表示
    ("opt_ui_lang", &[0x82, 0x74, 0x82, 0x68, 0x8C, 0xBE, 0x8C, 0xEA]), // ＵＩ言語
    ("opt_fmv_lang", &[0x93, 0xAE, 0x89, 0xE6, 0x8C, 0xBE, 0x8C, 0xEA]), // 動画言語
    ("opt_camera", &[0x83, 0x4A, 0x83, 0x81, 0x83, 0x89, 0x8B, 0x97, 0x97, 0xA3]), // カメラ距離
    ("opt_deadzone", &[0x97, 0x56, 0x82, 0xD1, 0x94, 0xCD, 0x88, 0xCD]), // 遊び範囲
    ("opt_vibration", &[0x90, 0x55, 0x93, 0xAE]), // 振動
    ("opt_curve", &[0x91, 0x80, 0x8D, 0xEC, 0x83, 0x4A, 0x81, 0x5B, 0x83, 0x75]), // 操作カーブ
    ("opt_move", &[0x88, 0xDA, 0x93, 0xAE, 0x95, 0xFB, 0x8E, 0xAE]), // 移動方式
    ("opt_skip_intro", &[0x8B, 0x4E, 0x93, 0xAE, 0x93, 0xAE, 0x89, 0xE6, 0x8F, 0xC8, 0x97, 0xAA]), // 起動動画省略
    ("opt_skip_startup", &[0x8A, 0x4A, 0x8E, 0x6E, 0x89, 0x89, 0x8F, 0x6F, 0x8F, 0xC8, 0x97, 0xAA]), // 開始演出省略
    ("opt_skip_all", &[0x91, 0x53, 0x93, 0xAE, 0x89, 0xE6, 0x8F, 0xC8, 0x97, 0xAA]), // 全動画省略
    ("opt_custom_movies", &[0x83, 0x4A, 0x83, 0x58, 0x83, 0x5E, 0x83, 0x80, 0x93, 0xAE, 0x89, 0xE6]), // カスタム動画
    ("opt_dump_fmvs", &[0x93, 0xAE, 0x89, 0xE6, 0x83, 0x5F, 0x83, 0x93, 0x83, 0x76]), // 動画ダンプ
    ("opt_portable", &[0x83, 0x7C, 0x81, 0x5B, 0x83, 0x5E, 0x83, 0x75, 0x83, 0x8B]), // ポータブル
    ("opt_autosave", &[0x8E, 0xA9, 0x93, 0xAE, 0x83, 0x5A, 0x81, 0x5B, 0x83, 0x75]), // 自動セーブ
    ("opt_hplus", &[0x8B, 0xAD, 0x89, 0xBB, 0x90, 0x6C, 0x8A, 0xD4, 0x90, 0xDD, 0x92, 0xE8]), // 強化人間設定
    ("opt_cd_speed", &[0x82, 0x62, 0x82, 0x63, 0x93, 0xC7, 0x8D, 0x9E, 0x91, 0xAC, 0x93, 0x78]), // ＣＤ読込速度
    ("opt_diag_log", &[0x90, 0x66, 0x92, 0x66, 0x83, 0x8D, 0x83, 0x4F, 0x8F, 0x6F, 0x97, 0xCD]), // 診断ログ出力
    ("opt_desc_text_msg", &[0x94, 0x43, 0x96, 0xB1, 0x92, 0x86, 0x83, 0x81, 0x83, 0x62, 0x83, 0x5A, 0x81, 0x5B, 0x83, 0x57, 0x95, 0x5C, 0x8E, 0xA6, 0x90, 0xDD, 0x92, 0xE8, 0x3E]), // 任務中メッセージ表示設定>
    ("opt_desc_sp_only", &[0x92, 0xCA, 0x8F, 0xED, 0x83, 0x76, 0x83, 0x8C, 0x83, 0x43, 0x92, 0x86, 0x82, 0xCC, 0x82, 0xDD, 0x95, 0xCF, 0x8D, 0x58, 0x89, 0xC2, 0x94, 0x5C, 0x3E]), // 通常プレイ中のみ変更可能>
    ("opt_desc_ui_lang", &[0x83, 0x81, 0x83, 0x6A, 0x83, 0x85, 0x81, 0x5B, 0x82, 0xE2, 0x8E, 0xE8, 0x8E, 0x86, 0x82, 0xCC, 0x8C, 0xBE, 0x8C, 0xEA, 0x90, 0xDD, 0x92, 0xE8, 0x3E]), // メニューや手紙の言語設定>
    ("opt_desc_fmv_lang", &[0x83, 0x80, 0x81, 0x5B, 0x83, 0x72, 0x81, 0x5B, 0x89, 0xB9, 0x90, 0xBA, 0x82, 0xCC, 0x8C, 0xBE, 0x8C, 0xEA, 0x90, 0xDD, 0x92, 0xE8, 0x3E]), // ムービー音声の言語設定>
    ("opt_desc_camera", &[0x8C, 0xE3, 0x95, 0xFB, 0x83, 0x4A, 0x83, 0x81, 0x83, 0x89, 0x82, 0xCC, 0x92, 0xC7, 0x8F, 0x5D, 0x8B, 0x97, 0x97, 0xA3, 0x3E]), // 後方カメラの追従距離>
    ("opt_desc_deadzone", &[0x83, 0x58, 0x83, 0x65, 0x83, 0x42, 0x83, 0x62, 0x83, 0x4E, 0x82, 0xCC, 0x96, 0xB3, 0x8C, 0xF8, 0x94, 0xCD, 0x88, 0xCD, 0x3E]), // スティックの無効範囲>
    ("opt_desc_vibration", &[0x83, 0x52, 0x83, 0x93, 0x83, 0x67, 0x83, 0x8D, 0x81, 0x5B, 0x83, 0x89, 0x90, 0x55, 0x93, 0xAE, 0x8B, 0x40, 0x94, 0x5C, 0x3E]), // コントローラ振動機能>
    ("opt_desc_curve", &[0x83, 0x58, 0x83, 0x65, 0x83, 0x42, 0x83, 0x62, 0x83, 0x4E, 0x8A, 0xB4, 0x93, 0x78, 0x82, 0xCC, 0x83, 0x4A, 0x81, 0x5B, 0x83, 0x75, 0x3E]), // スティック感度のカーブ>
    ("opt_desc_move", &[0x82, 0x52, 0x82, 0x55, 0x82, 0x4F, 0x93, 0x78, 0x82, 0xA9, 0x8F, 0x5D, 0x97, 0x88, 0x82, 0xCC, 0x82, 0x57, 0x95, 0xFB, 0x8C, 0xFC, 0x3E]), // ３６０度か従来の８方向>
    ("opt_desc_skip_intro", &[0x8B, 0x4E, 0x93, 0xAE, 0x8E, 0x9E, 0x82, 0xCC, 0x93, 0xAE, 0x89, 0xE6, 0x82, 0xF0, 0x83, 0x58, 0x83, 0x4C, 0x83, 0x62, 0x83, 0x76, 0x3E]), // 起動時の動画をスキップ>
    ("opt_desc_skip_startup", &[0x83, 0x8D, 0x83, 0x53, 0x82, 0xC6, 0x93, 0xAE, 0x89, 0xE6, 0x82, 0xF0, 0x83, 0x58, 0x83, 0x4C, 0x83, 0x62, 0x83, 0x76, 0x3E]), // ロゴと動画をスキップ>
    ("opt_desc_skip_all", &[0x91, 0x53, 0x83, 0x80, 0x81, 0x5B, 0x83, 0x72, 0x81, 0x5B, 0x82, 0xF0, 0x83, 0x58, 0x83, 0x4C, 0x83, 0x62, 0x83, 0x76, 0x3E]), // 全ムービーをスキップ>
    ("opt_desc_custom_movies", &[0x8A, 0x4F, 0x95, 0x94, 0x82, 0x6C, 0x82, 0x6F, 0x82, 0x53, 0x93, 0xAE, 0x89, 0xE6, 0x82, 0xF0, 0x8D, 0xC4, 0x90, 0xB6, 0x3E]), // 外部ＭＰ４動画を再生>
    ("opt_desc_dump_fmvs", &[0x93, 0xAE, 0x89, 0xE6, 0x82, 0xF0, 0x95, 0xDB, 0x91, 0xB6, 0x81, 0x69, 0x82, 0x77, 0x82, 0xC5, 0x8E, 0xC0, 0x8D, 0x73, 0x81, 0x6A, 0x3E]), // 動画を保存（Ｘで実行）>
    ("opt_desc_portable", &[0x90, 0xDD, 0x92, 0xE8, 0x82, 0xF0, 0x96, 0x7B, 0x91, 0xCC, 0x89, 0xA1, 0x82, 0xC9, 0x95, 0xDB, 0x91, 0xB6, 0x3E]), // 設定を本体横に保存>
    ("opt_desc_autosave", &[0x8B, 0x41, 0x8A, 0xD2, 0x8E, 0x9E, 0x82, 0xC9, 0x8E, 0xA9, 0x93, 0xAE, 0x82, 0xC5, 0x83, 0x5A, 0x81, 0x5B, 0x83, 0x75, 0x3E]), // 帰還時に自動でセーブ>
    ("opt_desc_hplus", &[0x82, 0xB1, 0x82, 0xCC, 0x83, 0x66, 0x81, 0x5B, 0x83, 0x5E, 0x82, 0xCC, 0x8B, 0xAD, 0x89, 0xBB, 0x90, 0x6C, 0x8A, 0xD4, 0x90, 0xDD, 0x92, 0xE8, 0x3E]), // このデータの強化人間設定>
    ("opt_desc_hplus_need_save", &[0x90, 0xE6, 0x82, 0xC9, 0x83, 0x66, 0x81, 0x5B, 0x83, 0x5E, 0x82, 0xF0, 0x93, 0xC7, 0x8D, 0x9E, 0x81, 0x5E, 0x8A, 0x4A, 0x8E, 0x6E, 0x3E]), // 先にデータを読込／開始>
    ("opt_desc_cd_speed", &[0x82, 0x62, 0x82, 0x63, 0x93, 0xC7, 0x8D, 0x9E, 0x82, 0xCC, 0x91, 0xD2, 0x82, 0xBF, 0x8E, 0x9E, 0x8A, 0xD4, 0x90, 0xDD, 0x92, 0xE8, 0x3E]), // ＣＤ読込の待ち時間設定>
    ("opt_desc_diag_log", &[0x90, 0x66, 0x92, 0x66, 0x83, 0x8D, 0x83, 0x4F, 0x82, 0xF0, 0x83, 0x74, 0x83, 0x40, 0x83, 0x43, 0x83, 0x8B, 0x82, 0xC9, 0x8B, 0x4C, 0x98, 0x5E, 0x3E]), // 診断ログをファイルに記録>
    ("val_on", &[0x83, 0x49, 0x83, 0x93]), // オン
    ("val_off", &[0x83, 0x49, 0x83, 0x74]), // オフ
    ("val_auto", &[0x83, 0x49, 0x81, 0x5B, 0x83, 0x67]), // オート
    ("val_english", &[0x89, 0x70, 0x8C, 0xEA]), // 英語
    ("val_japanese", &[0x93, 0xFA, 0x96, 0x7B, 0x8C, 0xEA]), // 日本語
    ("val_match_dub", &[0x89, 0xB9, 0x90, 0xBA, 0x98, 0x41, 0x93, 0xAE]), // 音声連動
    ("val_no_pack", &[0x83, 0x70, 0x83, 0x62, 0x83, 0x4E, 0x82, 0xC8, 0x82, 0xB5]), // パックなし
    ("val_press_x", &[0x82, 0x77, 0x82, 0xC5, 0x8E, 0xC0, 0x8D, 0x73]), // Ｘで実行
    ("val_original", &[0x95, 0x57, 0x8F, 0x80]), // 標準
    ("val_unlocked", &[0x96, 0xB3, 0x90, 0xA7, 0x8C, 0xC0]), // 無制限
    ("val_default", &[0x95, 0x57, 0x8F, 0x80]), // 標準
    ("val_nearest", &[0x8D, 0xC5, 0x8B, 0xDF, 0x96, 0x54]), // 最近傍
    ("val_pixelart", &[0x83, 0x68, 0x83, 0x62, 0x83, 0x67]), // ドット
    ("val_linear", &[0x83, 0x8A, 0x83, 0x6A, 0x83, 0x41]), // リニア
    ("val_light", &[0x8E, 0xE3]), // 弱
    ("val_medium", &[0x92, 0x86]), // 中
    ("val_strong", &[0x8B, 0xAD]), // 強
    ("val_select", &[0x91, 0x49, 0x91, 0xF0]), // 選択
    ("val_random", &[0x83, 0x89, 0x83, 0x93, 0x83, 0x5F, 0x83, 0x80]), // ランダム
    ("val_turn", &[0x8F, 0x87, 0x94, 0xD4]), // 順番
    ("val_no_limit", &[0x96, 0xB3, 0x90, 0xA7, 0x8C, 0xC0]), // 無制限
    ("val_fewer_parts", &[0x8F, 0xAD, 0x95, 0x94, 0x95, 0x69]), // 少部品
    ("val_compact", &[0x8A, 0xC8, 0x88, 0xD5]), // 簡易
    ("val_graph", &[0x83, 0x4F, 0x83, 0x89, 0x83, 0x74]), // グラフ
    ("val_cubic", &[0x8D, 0x82, 0x95, 0x69, 0x8E, 0xBF]), // 高品質
    ("val_gaussian", &[0x82, 0x6F, 0x82, 0x72, 0x82, 0x50]), // ＰＳ１
    ("val_analog360", &[0x82, 0x52, 0x82, 0x55, 0x82, 0x4F, 0x93, 0x78]), // ３６０度
    ("val_8way", &[0x82, 0x57, 0x95, 0xFB, 0x8C, 0xFC]), // ８方向
    ("val_fast", &[0x8D, 0x82, 0x91, 0xAC]), // 高速
    ("val_instant", &[0x8F, 0x75, 0x8A, 0xD4]), // 瞬間
    ("val_all10", &[0x91, 0x53, 0x82, 0x50, 0x82, 0x4F, 0x8E, 0xED]), // 全１０種
    ("val_ps1_15bit", &[0x82, 0x50, 0x82, 0x54, 0x82, 0x61, 0x82, 0x68, 0x82, 0x73]), // １５ＢＩＴ
    ("val_24bit", &[0x82, 0x51, 0x82, 0x53, 0x82, 0x61, 0x82, 0x68, 0x82, 0x73]), // ２４ＢＩＴ
    ("val_software", &[0x82, 0x62, 0x82, 0x6F, 0x82, 0x74]), // ＣＰＵ
    ("val_vulkan", &[0x82, 0x75, 0x82, 0x95, 0x82, 0x8C, 0x82, 0x8B, 0x82, 0x81, 0x82, 0x8E]), // Ｖｕｌｋａｎ
    ("sys_title_screen", &[0x83, 0x5E, 0x83, 0x43, 0x83, 0x67, 0x83, 0x8B, 0x82, 0xD6]), // タイトルへ
    ("sys_exit_game", &[0x83, 0x51, 0x81, 0x5B, 0x83, 0x80, 0x8F, 0x49, 0x97, 0xB9]), // ゲーム終了
    ("dlg_exit_title", &[0x83, 0x5E, 0x83, 0x43, 0x83, 0x67, 0x83, 0x8B, 0x82, 0xD6, 0x96, 0xDF, 0x82, 0xE9, 0x81, 0x48, 0x3E]), // タイトルへ戻る？>
    ("dlg_exit_game", &[0x8F, 0x49, 0x97, 0xB9, 0x82, 0xB5, 0x82, 0xDC, 0x82, 0xB7, 0x82, 0xA9, 0x81, 0x48, 0x3E]), // 終了しますか？>
    ("sav_save", &[0x83, 0x5A, 0x81, 0x5B, 0x83, 0x75]), // セーブ
    ("sav_load", &[0x83, 0x8D, 0x81, 0x5B, 0x83, 0x68]), // ロード
    ("sav_empty", &[0x83, 0x66, 0x81, 0x5B, 0x83, 0x5E, 0x82, 0xC8, 0x82, 0xB5]), // データなし
    ("sav_hint", &[0x82, 0x6B, 0x82, 0x50, 0x81, 0x5E, 0x82, 0x71, 0x82, 0x50, 0x81, 0x46, 0x90, 0xD8, 0x91, 0xD6, 0x81, 0x40, 0x81, 0xA0, 0x81, 0x46, 0x8D, 0xED, 0x8F, 0x9C]), // Ｌ１／Ｒ１：切替　□：削除
    ("dlg_delete_save", &[0x8D, 0xED, 0x8F, 0x9C, 0x82, 0xB5, 0x82, 0xDC, 0x82, 0xB7, 0x82, 0xA9, 0x81, 0x48, 0x3E]), // 削除しますか？>
    ("ctrl_analog", &[0x83, 0x41, 0x83, 0x69, 0x83, 0x8D, 0x83, 0x4F, 0x3E]), // アナログ>
    ("ctrl_original", &[0x83, 0x49, 0x83, 0x8A, 0x83, 0x57, 0x83, 0x69, 0x83, 0x8B, 0x3E]), // オリジナル>
    ("ctrl_custom", &[0x83, 0x4A, 0x83, 0x58, 0x83, 0x5E, 0x83, 0x80, 0x3E]), // カスタム>
    ("ctrl_desc_analog", &[0x91, 0x80, 0x8D, 0xEC, 0x83, 0x5E, 0x83, 0x43, 0x83, 0x76, 0x81, 0x46, 0x83, 0x63, 0x83, 0x43, 0x83, 0x93, 0x83, 0x58, 0x83, 0x65, 0x83, 0x42, 0x83, 0x62, 0x83, 0x4E, 0x3E]), // 操作タイプ：ツインスティック>
    ("ctrl_desc_original", &[0x91, 0x80, 0x8D, 0xEC, 0x83, 0x5E, 0x83, 0x43, 0x83, 0x76, 0x81, 0x46, 0x82, 0x6F, 0x82, 0x72, 0x82, 0x50, 0x95, 0x57, 0x8F, 0x80, 0x3E]), // 操作タイプ：ＰＳ１標準>
    ("ctrl_desc_custom", &[0x91, 0x80, 0x8D, 0xEC, 0x83, 0x5E, 0x83, 0x43, 0x83, 0x76, 0x81, 0x46, 0x83, 0x4A, 0x83, 0x58, 0x83, 0x5E, 0x83, 0x80, 0x90, 0xDD, 0x92, 0xE8, 0x3E]), // 操作タイプ：カスタム設定>
    ("emb_import", &[0x93, 0xC7, 0x8D, 0x9E]), // 読込
    ("emb_save", &[0x95, 0xDB, 0x91, 0xB6]), // 保存
    ("dlg_delete_emblem", &[0x8D, 0xED, 0x8F, 0x9C, 0x82, 0xB5, 0x82, 0xDC, 0x82, 0xB7, 0x82, 0xA9, 0x81, 0x48, 0x3E]), // 削除しますか？>
];

fn is_valid_gt_text_bytes(chunk: &[u8]) -> bool {
    let mut i = 0usize;
    while i < chunk.len() {
        let b = chunk[i];
        if (0x20..=0x7E).contains(&b) || b == b'\r' || b == b'\n' {
            i += 1;
        } else if is_sjis_lead(b) && i + 1 < chunk.len() {
            let b2 = chunk[i + 1];
            let code = ((b as u16) << 8) | (b2 as u16);
            if ((0x40..=0x7E).contains(&b2) || (0x80..=0xFC).contains(&b2)) && code <= 0x9872 {
                i += 2;
            } else {
                return false;
            }
        } else {
            return false;
        }
    }
    true
}

fn extract_aligned_gt_strings(buf: &[u8], limit: usize) -> Vec<Vec<u8>> {
    let max_off = buf.len().min(limit);
    let mut out = Vec::new();
    let mut pos = 0usize;
    while pos < max_off {
        if buf[pos] == 0 {
            pos += 4;
            continue;
        }
        let Some(rel_end) = buf[pos..max_off].iter().position(|&b| b == 0) else {
            break;
        };
        let end = pos + rel_end;
        let chunk = &buf[pos..end];
        if chunk.len() >= 2 && chunk.last() == Some(&b'>') && is_valid_gt_text_bytes(chunk) {
            out.push(chunk.to_vec());
            pos = (end + 4) & !3;
        } else {
            pos += 4;
        }
    }
    out
}

fn push_unique_translation(
    pairs: &mut Vec<(String, Vec<u8>)>,
    seen: &mut std::collections::HashSet<String>,
    en_bytes: &[u8],
    jp_bytes: &[u8],
) {
    if en_bytes.is_empty() || jp_bytes.is_empty() || en_bytes == jp_bytes {
        return;
    }
    let Ok(en_str) = std::str::from_utf8(en_bytes) else {
        return;
    };
    if seen.insert(en_str.to_string()) {
        pairs.push((en_str.to_string(), jp_bytes.to_vec()));
    }
}

fn extract_jp_fdat201_translations(
    usa_fdat: &[u8],
    jp_fdat: &[u8],
) -> Result<Vec<(String, Vec<u8>)>, String> {
    let usa_entries = unpack_fdat_entries(usa_fdat)?;
    let jp_entries = unpack_fdat_entries(jp_fdat)?;
    if usa_entries.len() <= 201 || jp_entries.len() <= 201 {
        return Err("FDAT.T missing system menu overlay entry 201.".to_string());
    }
    let usa_strs = extract_aligned_gt_strings(&usa_entries[201], 0x3050);
    let jp_strs = extract_aligned_gt_strings(&jp_entries[201], 0x3050);
    if usa_strs.len() < 120 || jp_strs.len() < 120 {
        return Err(format!(
            "FDAT_201 string scan too small (USA={}, JP={}).",
            usa_strs.len(),
            jp_strs.len()
        ));
    }

    // Landmark-anchored contiguous runs (each anchor is a short byte fingerprint in USA/JP rodata).
    // Works across Japan Rev 0 / Rev 1 without hardcoded byte offsets.
    let blocks: &[(&[u8], &[u8], usize)] = &[
        // Intro mail/core/save-data + mission report + memory card + save/load/format + save emblem
        (b"You have new mail.>", &[0x20, 0x20, 0x20, 0x90, 0x56], 32),
        // Emblem change + discard
        (b"~^8Change ;the emblem?>", &[0x20, 0x83, 0x47, 0x83, 0x93], 2),
        // Sample load + garage core/incomplete/test/opt
        (b"Load the sample?>", &[0x83, 0x54, 0x83, 0x93, 0x83, 0x76, 0x83, 0x8B, 0x82, 0xF0], 5),
        // Illegal machine through Unable to equip
        (b"Illegal machine.>", &[0x8A, 0xEE, 0x8F, 0x80, 0x88, 0xE1, 0x94, 0xBD], 7),
        // Unequipped left BACK through Unequipped BACK weapons
        (b"Unequipped the left BACK weapon.>", &[0x81, 0x40, 0x81, 0x40, 0x8D, 0xB6, 0x8C, 0xA8], 7),
        // No part to cancel through Loading the sample
        (b"No part to cancel.>", &[0x81, 0x40, 0x81, 0x40, 0x89, 0xF0, 0x8F, 0x9C], 3),
        // Name confirm + 11 optional part descriptions + slots + mission/shop confirms + LOAD/NEW GAME + WIN/LOSE
        (b"~^8Confirm the ;registered name?>", &[0x81, 0x40, 0x93, 0x6F, 0x98, 0x5E, 0x93, 0xE0], 22),
        // Exit VS Mode through Player 2 / incomplete
        (b"Exit VS Mode?>", &[0x91, 0xCE, 0x90, 0xED, 0x82, 0xF0, 0x8F, 0x49, 0x97, 0xB9], 10),
        // Shop errors (8) + Options help (6) + Overlapping key (1)
        (b"No parts to sell.>", b"@0\x94\x84\x8b\x70", 8),
        (b"Change VS battle time limit.>", &[0x91, 0xCE, 0x90, 0xED, 0x8E, 0x9E, 0x82, 0xCC, 0x8E, 0x9E], 6),
        (b"Overlapping key assignments.>", &[0x91, 0x80, 0x8D, 0xEC, 0x83, 0x4C, 0x81, 0x5B, 0x8F, 0x64], 1),
        // Ranking AC & pilot names (Vigilante .. Hustler One)
        (b"Vigilante>", &[0x83, 0x94, 0x83, 0x42, 0x83, 0x57, 0x83, 0x89], 29),
    ];

    let mut pairs = Vec::new();
    let mut seen = std::collections::HashSet::new();
    for &(u_anchor, j_anchor, count) in blocks {
        let Some(ui) = usa_strs.iter().position(|s| s.as_slice() == u_anchor) else {
            continue;
        };
        let Some(ji) = jp_strs.iter().position(|s| s.starts_with(j_anchor)) else {
            continue;
        };
        for k in 0..count {
            if ui + k < usa_strs.len() && ji + k < jp_strs.len() {
                push_unique_translation(&mut pairs, &mut seen, &usa_strs[ui + k], &jp_strs[ji + k]);
            }
        }
    }
    // Single entry that sits right before the duplicate left-BACK block in JP.
    if let Some(j_arm) = jp_strs
        .iter()
        .find(|s| s.starts_with(&[0x81, 0x40, 0x81, 0x40, 0x98, 0x72, 0x97, 0x70]))
    {
        push_unique_translation(&mut pairs, &mut seen, b"Unequipped the ARM weapon.>", j_arm);
    }
    Ok(pairs)
}

fn push_ini_quoted_value(out: &mut Vec<u8>, val: &[u8]) {
    out.push(b'"');
    for &b in val {
        match b {
            b'\\' => out.extend_from_slice(b"\\\\"),
            b'"' => out.extend_from_slice(b"\\\""),
            b'\r' => out.extend_from_slice(b"\\x0d"),
            b'\n' => out.extend_from_slice(b"\\x0a"),
            0x7F => out.extend_from_slice(b"\\x7f"),
            _ => out.push(b),
        }
    }
    out.push(b'"');
}

/// PT-BR [ui] strings encoded for Armored Core (PTBR) MENU_TIM[0].
/// ALL-CAPS labels/values use plain ASCII uppercase; sentence-case descriptions
/// and dialogs use PT-BR's custom ASCII glyph codes:
/// `$`=á, `|`=é, `*`=í, `<`=ó, `=`=ê, `{`=â, `\x7f`=ô, `}`=ã, `[`=õ, `` ` ``=ç.
const PTBR_UI_STRINGS: &[(&str, &[u8])] = &[
    ("opt_cat_audio", b"AUDIO"),
    ("opt_cat_vs", b"OPCOES VS"),
    ("opt_cat_gfx", b"GRAFICOS"),
    ("opt_cat_game", b"JOGO"),
    ("opt_cat_desc_audio", b"Volume, SPU, idioma e musica.>"),
    ("opt_cat_desc_vs", b"Mapas, tempo e op`[es VS.>"),
    ("opt_cat_desc_gfx", b"Resolu`}o, tela e filtros.>"),
    ("opt_cat_desc_game", b"Idioma, legendas e controles.>"),
    ("opt_master_vol", b"VOL. GERAL"),
    ("opt_bgm_vol", b"VOL. MUSICA"),
    ("opt_hq_spu", b"QUALIDADE SPU"),
    ("opt_voice_lang", b"IDIOMA VOZ"),
    ("opt_sub_lang", b"LEGENDAS"),
    ("opt_custom_music", b"MUSICA CUSTOM"),
    ("opt_music_shuffle", b"ALEATORIO"),
    ("opt_music_loop", b"REPETIR FAIXA"),
    ("opt_seamless_loop", b"LOOP SUAVE"),
    ("opt_crossfade", b"CROSSFADE"),
    ("opt_finish_track", b"FIM DA FAIXA"),
    ("opt_orig_in_mix", b"INCL. ORIG."),
    ("opt_normalize_vol", b"NORMALIZAR"),
    ("opt_live_reload", b"RECARR. AUTO"),
    ("opt_next_track", b"PROX. FAIXA"),
    ("opt_desc_master_vol", b"Ajusta o volume geral do jogo.>"),
    ("opt_desc_bgm_vol", b"Ajusta o volume da musica.>"),
    ("opt_desc_hq_spu", b"Interpola`}o de audio do SPU.>"),
    ("opt_desc_voice_lang", b"Seleciona o idioma das vozes.>"),
    ("opt_desc_sub_lang", b"Idioma das legendas em miss}o.>"),
    ("opt_desc_sub_no_pack", b"Desligado ou ingl=s (sem pack).>"),
    ("opt_desc_no_pack", b"Apenas ingl=s (sem pack).>"),
    ("opt_desc_custom_music", b"Reproduz musicas externas.>"),
    ("opt_desc_music_shuffle", b"Ordem aleat<ria das faixas.>"),
    ("opt_desc_music_loop", b"Repete a faixa atual.>"),
    ("opt_desc_seamless_loop", b"Suaviza o ponto de loop.>"),
    ("opt_desc_crossfade", b"Tempo de transi`}o entre faixas.>"),
    ("opt_desc_finish_track", b"Troca ao terminar a faixa.>"),
    ("opt_desc_orig_in_mix", b"Mistura a trilha original.>"),
    ("opt_desc_normalize_vol", b"Equilibra o volume das faixas.>"),
    ("opt_desc_live_reload", b"Recarrega faixas alteradas.>"),
    ("opt_desc_next_track", b"Avan`a para a pr<xima faixa.>"),
    ("opt_vs_stage", b"ORDEM MAPAS"),
    ("opt_vs_maps", b"MAPAS VS"),
    ("opt_vs_link_map", b"MAPA LINK"),
    ("opt_vs_time", b"TEMPO VS"),
    ("opt_vs_auto_p2", b"P2 AUTO"),
    ("opt_vs_autoload", b"CARR. AUTO"),
    ("opt_vs_delay", b"ATRASO LINK"),
    ("opt_vs_netgraph", b"GRAFICO REDE"),
    ("opt_desc_vs_stage", b"Sele`}o de mapas no modo VS.>"),
    ("opt_desc_vs_maps", b"Todos os 10 ou 5 padr}o.>"),
    ("opt_desc_vs_link_map", b"Mapa da partida em rede local.>"),
    ("opt_desc_vs_time", b"Limite de tempo do modo VS.>"),
    ("opt_desc_vs_auto_p2", b"AC simples para o jogador 2.>"),
    ("opt_desc_vs_autoload", b"Carrega o primeiro save no VS.>"),
    ("opt_desc_vs_delay", b"Atraso de entrada (auto/0-4F).>"),
    ("opt_desc_vs_netgraph", b"Exibe telemetria de rede (F3).>"),
    ("opt_gfx_renderer", b"RENDERIZADOR"),
    ("opt_gfx_res", b"RESOLUCAO"),
    ("opt_gfx_filter", b"FILTRO"),
    ("opt_gfx_aspect", b"PROPORCAO"),
    ("opt_gfx_ui_aspect", b"PROPORCAO UI"),
    ("opt_gfx_pgxp", b"PGXP GEOM"),
    ("opt_gfx_pgxp_tex", b"PGXP TEXTURA"),
    ("opt_gfx_pgxp_zbuf", b"PGXP Z-BUF"),
    ("opt_gfx_sharpen", b"NITIDEZ"),
    ("opt_gfx_scanlines", b"SCANLINES"),
    ("opt_gfx_fps", b"TAXA FPS"),
    ("opt_gfx_fullscreen", b"TELA CHEIA"),
    ("opt_gfx_vsync", b"VSYNC"),
    ("opt_gfx_movie_flt", b"FILTRO VIDEO"),
    ("opt_gfx_draw_dist", b"DIST. VISAO"),
    ("opt_gfx_slowdown", b"LENTIDAO PS1"),
    ("opt_gfx_mipmaps", b"MIPMAPS"),
    ("opt_gfx_aniso", b"ANISOTROPICO"),
    ("opt_gfx_hd_tex", b"TEXTURAS HD"),
    ("opt_gfx_dump_tex", b"SALVAR TEXT."),
    ("opt_gfx_color_depth", b"CORES"),
    ("opt_desc_gfx_renderer", b"Renderiza`}o Vulkan ou CPU.>"),
    ("opt_desc_gfx_res", b"Escala interna da imagem 3D.>"),
    ("opt_desc_gfx_filter", b"Filtro de escala da imagem.>"),
    ("opt_desc_gfx_aspect", b"Propor`}o de tela do jogo.>"),
    ("opt_desc_gfx_ui_aspect", b"Propor`}o dos menus e HUD.>"),
    ("opt_desc_gfx_pgxp", b"Reduz tremida dos pol*gonos.>"),
    ("opt_desc_gfx_pgxp_tex", b"Corrige distor`}o de texturas.>"),
    ("opt_desc_gfx_pgxp_zbuf", b"Melhora a profundidade 3D.>"),
    ("opt_desc_gfx_sharpen", b"Ajusta a nitidez da imagem.>"),
    ("opt_desc_gfx_scanlines", b"Linhas de varredura estilo CRT.>"),
    ("opt_desc_gfx_fps", b"Taxa de quadros da renderiza`}o.>"),
    ("opt_desc_gfx_fullscreen", b"Alterna modo tela cheia.>"),
    ("opt_desc_gfx_vsync", b"Sincroniza`}o vertical.>"),
    ("opt_desc_gfx_movie_flt", b"Filtro aplicado aos v*deos.>"),
    ("opt_desc_gfx_draw_dist", b"Aumenta a dist{ncia de vis}o.>"),
    ("opt_desc_gfx_slowdown", b"Simula a lentid}o do PS1.>"),
    ("opt_desc_gfx_mipmaps", b"Mipmaps para texturas 3D.>"),
    ("opt_desc_gfx_aniso", b"Filtragem anisotr<pica (at| 16x).>"),
    ("opt_desc_gfx_hd_tex", b"Carrega texturas HD externas.>"),
    ("opt_desc_gfx_dump_tex", b"Salva texturas exibidas.>"),
    ("opt_desc_gfx_color_depth", b"Profundidade de cor 15 ou 24 bits.>"),
    ("opt_text_msg", b"TEXTO MISSAO"),
    ("opt_ui_lang", b"IDIOMA UI"),
    ("opt_fmv_lang", b"IDIOMA VIDEO"),
    ("opt_camera", b"DIST. CAMERA"),
    ("opt_deadzone", b"ZONA MORTA"),
    ("opt_vibration", b"VIBRACAO"),
    ("opt_curve", b"CURVA ANAL."),
    ("opt_move", b"MOVIMENTO"),
    ("opt_skip_intro", b"PULAR INTRO"),
    ("opt_skip_startup", b"PULAR INICIO"),
    ("opt_skip_all", b"PULAR VIDEOS"),
    ("opt_custom_movies", b"VIDEOS CUSTOM"),
    ("opt_dump_fmvs", b"EXTRAIR FMVS"),
    ("opt_portable", b"PORTATIL"),
    ("opt_autosave", b"AUTO-SALVAR"),
    ("opt_hplus", b"HUMAN PLUS"),
    ("opt_cd_speed", b"VELOC. CD"),
    ("opt_diag_log", b"LOG DIAG."),
    ("opt_desc_text_msg", b"Mostra mensagens nas miss[es.>"),
    ("opt_desc_sp_only", b"Altere apenas no modo solo.>"),
    ("opt_desc_ui_lang", b"Idioma dos menus e mensagens.>"),
    ("opt_desc_fmv_lang", b"Idioma do audio dos v*deos.>"),
    ("opt_desc_camera", b"Dist{ncia da c{mera traseira.>"),
    ("opt_desc_deadzone", b"Zona morta do anal<gico.>"),
    ("opt_desc_vibration", b"Vibracao do controle.>"),
    ("opt_desc_curve", b"Curva de resposta do anal<gico.>"),
    ("opt_desc_move", b"Movimento 360 ou 8 dire`[es.>"),
    ("opt_desc_skip_intro", b"Pula o v*deo de abertura.>"),
    ("opt_desc_skip_startup", b"Pula logos e abertura.>"),
    ("opt_desc_skip_all", b"Pula todos os v*deos do jogo.>"),
    ("opt_desc_custom_movies", b"Toca v*deos MP4 externos.>"),
    ("opt_desc_dump_fmvs", b"Extrai v*deos (X para iniciar).>"),
    ("opt_desc_portable", b"Salva configs junto ao executavel.>"),
    ("opt_desc_autosave", b"Salva ao voltar para a garagem.>"),
    ("opt_desc_hplus", b"N*vel Human Plus deste save.>"),
    ("opt_desc_hplus_need_save", b"Carregue ou inicie um save antes.>"),
    ("opt_desc_cd_speed", b"Velocidade de leitura do disco.>"),
    ("opt_desc_diag_log", b"Grava log de diagn<stico.>"),
    ("val_on", b"LIGADO"),
    ("val_off", b"DESL."),
    ("val_auto", b"AUTO"),
    ("val_english", b"INGLES"),
    ("val_japanese", b"JAPONES"),
    ("val_match_dub", b"IGUAL VOZ"),
    ("val_no_pack", b"SEM PACK"),
    ("val_press_x", b"APERTE X"),
    ("val_original", b"ORIGINAL"),
    ("val_unlocked", b"LIVRE"),
    ("val_default", b"PADRAO"),
    ("val_nearest", b"PROXIMO"),
    ("val_pixelart", b"PIXEL"),
    ("val_linear", b"LINEAR"),
    ("val_light", b"LEVE"),
    ("val_medium", b"MEDIO"),
    ("val_strong", b"FORTE"),
    ("val_select", b"ESCOLHER"),
    ("val_random", b"ALEATORIO"),
    ("val_turn", b"TURNO"),
    ("val_no_limit", b"ILIMITADO"),
    ("val_fewer_parts", b"MENOS PECAS"),
    ("val_compact", b"COMPACTO"),
    ("val_graph", b"GRAFICO"),
    ("val_cubic", b"CUBICO"),
    ("val_gaussian", b"GAUSSIANO"),
    ("val_analog360", b"360 GRAUS"),
    ("val_8way", b"8 DIR."),
    ("val_fast", b"RAPIDO"),
    ("val_instant", b"INSTANT."),
    ("val_all10", b"TODOS 10"),
    ("val_ps1_15bit", b"15-BIT"),
    ("val_24bit", b"24-BIT"),
    ("val_software", b"CPU"),
    ("val_vulkan", b"VULKAN"),
    ("sys_title_screen", b"TELA TITULO"),
    ("sys_exit_game", b"SAIR DO JOGO"),
    ("dlg_exit_title", b"Voltar ao t*t?>"),
    ("dlg_exit_game", b"Sair do jogo?>"),
    ("sav_save", b"SALVAR"),
    ("sav_load", b"CARREGAR"),
    ("sav_empty", b"VAZIO"),
    ("sav_hint", b"L1/R1:TROCAR  SQ:APAGAR"),
    ("dlg_delete_save", b"Apagar o save?>"),
    ("ctrl_analog", b"ANALOGICO>"),
    ("ctrl_original", b"ORIGINAL>"),
    ("ctrl_custom", b"CUSTOM>"),
    ("ctrl_desc_analog", b"Controles modernos twin-stick.>"),
    ("ctrl_desc_original", b"Controles originais do PS1.>"),
    ("ctrl_desc_custom", b"Configura`}o personalizada.>"),
    ("emb_import", b"IMPORTAR"),
    ("emb_save", b"SALVAR"),
    ("dlg_delete_emblem", b"Apagar emblema?>"),
];

fn extract_usa_translation_fdat201_pairs(
    usa_fdat: &[u8],
    tr_fdat: &[u8],
) -> Result<Vec<(String, Vec<u8>)>, String> {
    let usa_entries = unpack_fdat_entries(usa_fdat)?;
    let tr_entries = unpack_fdat_entries(tr_fdat)?;
    if usa_entries.len() <= 201 || tr_entries.len() <= 201 {
        return Err("FDAT.T missing system menu overlay entry 201.".to_string());
    }
    let usa201 = &usa_entries[201];
    let tr201 = &tr_entries[201];
    let limit = usa201.len().min(tr201.len()).min(0x3500);

    let mut pairs = Vec::new();
    let mut seen = std::collections::HashSet::new();
    let mut pos = 0usize;
    while pos < limit {
        if usa201[pos] == 0 {
            pos += 4;
            continue;
        }
        let Some(u_rel) = usa201[pos..limit].iter().position(|&b| b == 0) else {
            break;
        };
        let u_end = pos + u_rel;
        let u = &usa201[pos..u_end];
        let u_valid = u.len() >= 2
            && u.len() <= 256
            && u.iter()
                .all(|&b| (0x20..=0x7E).contains(&b) || b == b'\r' || b == b'\n')
            && u.iter().any(|b| b.is_ascii_alphabetic());
        if !u_valid {
            pos += 4;
            continue;
        }
        if let Some(t_rel) = tr201[pos..limit].iter().position(|&b| b == 0) {
            let t = &tr201[pos..pos + t_rel];
            let t_valid = !t.is_empty()
                && t.len() <= 256
                && t.iter()
                    .all(|&b| (0x20..=0x7F).contains(&b) || b == b'\r' || b == b'\n');
            if t_valid && u != t {
                push_unique_translation(&mut pairs, &mut seen, u, t);
            }
        }
        pos = (u_end + 4) & !3;
    }
    Ok(pairs)
}

fn write_ini_key(out: &mut Vec<u8>, en: &str) {
    if en.contains('=')
        || en.starts_with('#')
        || en.starts_with(';')
        || en.starts_with('[')
        || en.starts_with('"')
    {
        push_ini_quoted_value(out, en.as_bytes());
    } else {
        out.extend_from_slice(en.as_bytes());
    }
}

fn build_ptbr_strings_ini(retail_pairs: &[(String, Vec<u8>)]) -> Vec<u8> {
    let mut out = Vec::with_capacity(24 * 1024);
    out.extend_from_slice(b"# Armored Core PT-BR UI strings (custom ASCII font)\n[ui]\n");
    for &(key, val) in PTBR_UI_STRINGS {
        out.extend_from_slice(key.as_bytes());
        out.push(b'=');
        push_ini_quoted_value(&mut out, val);
        out.push(b'\n');
    }
    if !retail_pairs.is_empty() {
        out.extend_from_slice(b"\n[translate]\n");
        for (en, pt) in retail_pairs {
            write_ini_key(&mut out, en);
            out.push(b'=');
            push_ini_quoted_value(&mut out, pt);
            out.push(b'\n');
        }
    }
    out
}

fn build_jp_strings_ini(retail_pairs: &[(String, Vec<u8>)]) -> Vec<u8> {
    let mut out = Vec::with_capacity(16 * 1024);
    out.extend_from_slice(b"# Armored Core JP UI strings (Shift-JIS)\n[ui]\n");
    for &(key, val) in JP_UI_STRINGS {
        out.extend_from_slice(key.as_bytes());
        out.push(b'=');
        push_ini_quoted_value(&mut out, val);
        out.push(b'\n');
    }
    if !retail_pairs.is_empty() {
        out.extend_from_slice(b"\n[translate]\n");
        for (en, jp) in retail_pairs {
            if en.contains('=') || en.starts_with('#') || en.starts_with(';') || en.starts_with('[') {
                push_ini_quoted_value(&mut out, en.as_bytes());
            } else {
                out.extend_from_slice(en.as_bytes());
            }
            out.push(b'=');
            push_ini_quoted_value(&mut out, jp);
            out.push(b'\n');
        }
    }
    out
}

fn extract_jp_disc_overlay(
    jp_disc_path: &Path,
    base_disc_path: Option<&Path>,
    out_dir: &Path,
    on_progress: &mut dyn FnMut(ProgressEvent),
) -> Result<(usize, usize, bool, bool, bool, u64), String> {
    let mut iso = IsoDisc::open(jp_disc_path)?;
    let files = iso.list_files()?;
    let xa_str_targets: Vec<(&DiscFile, OverlayKind, &'static str)> = files
        .iter()
        .filter_map(|f| is_jp_xa_or_str_file(&f.path).map(|(kind, canon)| (f, kind, canon)))
        .collect();
    let fdat_entry = files
        .iter()
        .find(|f| normalize_iso_path(&f.path) == VOICE_FDAT_FILE)
        .ok_or_else(|| format!("GG/COM/FDAT.T not found in {}.", jp_disc_path.display()))?;
    let rtim_entry = files
        .iter()
        .find(|f| normalize_iso_path(&f.path) == RTIM_ARCHIVE_FILE)
        .ok_or_else(|| format!("GG/COM/RTIM.T not found in {}.", jp_disc_path.display()))?;
    let menu_tim_entry = files
        .iter()
        .find(|f| normalize_iso_path(&f.path) == MENU_TIM_FILE);
    let menu_tmd_entry = files
        .iter()
        .find(|f| normalize_iso_path(&f.path) == MENU_TMD_FILE);
    let mis_entry = files
        .iter()
        .find(|f| normalize_iso_path(&f.path) == MIS_ARCHIVE_FILE);

    let mut xa_count = 0usize;
    let mut str_count = 0usize;
    let mut total_bytes = 0u64;
    let mut manifest_lines = Vec::with_capacity(xa_str_targets.len() + 4);
    manifest_lines.push("# Armored Core voice pack overlay manifest".to_string());

    let mut xa_sec = [0u8; MODE2_XA_SIZE];
    for (idx, (entry, kind, canon)) in xa_str_targets.iter().enumerate() {
        let dest = out_dir.join(canon);
        if let Some(parent) = dest.parent() {
            fs::create_dir_all(parent)
                .map_err(|e| format!("Failed to create {}: {e}", parent.display()))?;
        }
        on_progress(ProgressEvent {
            fraction: 0.05 + (idx as f32 / xa_str_targets.len().max(1) as f32) * 0.65,
            message: format!("Extracting {canon}..."),
        });

        let sectors = entry.size.div_ceil(MODE2_F1_SIZE as u64) as u32;
        let out_file = File::create(&dest)
            .map_err(|e| format!("Failed to create {}: {e}", dest.display()))?;
        let mut writer = BufWriter::with_capacity(256 * 1024, out_file);
        let mut file_bytes = Vec::with_capacity((sectors as usize) * MODE2_XA_SIZE);
        for s in 0..sectors {
            iso.read_xa_sector(entry.lba + s, &mut xa_sec)?;
            writer
                .write_all(&xa_sec)
                .map_err(|e| format!("Failed writing {}: {e}", dest.display()))?;
            file_bytes.extend_from_slice(&xa_sec);
        }
        writer
            .flush()
            .map_err(|e| format!("Failed flushing {}: {e}", dest.display()))?;
        manifest_lines.push(format!("{sectors} {} {canon}", sha1_hex(&file_bytes)));
        total_bytes += file_bytes.len() as u64;
        match kind {
            OverlayKind::VoiceXa => xa_count += 1,
            OverlayKind::EndingStr => str_count += 1,
            OverlayKind::MissionFdat => {}
        }
    }

    if xa_count < VOICE_XA_FILES.len() {
        return Err(format!(
            "Incomplete voice pack: extracted {xa_count}/{} voice XA files (expected TALK00..05 and CPU00..23).",
            VOICE_XA_FILES.len()
        ));
    }

    on_progress(ProgressEvent {
        fraction: 0.74,
        message: "Reading JP GG/COM/FDAT.T...".to_string(),
    });
    let jp_fdat = read_iso_f1_file(&mut iso, fdat_entry)?;

    on_progress(ProgressEvent {
        fraction: 0.80,
        message: "Splicing JP COM voice banks onto USA FDAT.T...".to_string(),
    });
    let usa_fdat = load_usa_base_fdat(out_dir, base_disc_path)?;
    let (spliced_fdat, _spliced_missions) = splice_jp_voices_into_usa_fdat(&usa_fdat, &jp_fdat)?;
    let spliced_sectors = (spliced_fdat.len() / MODE2_F1_SIZE) as u32;
    write_overlay_file(
        out_dir,
        VOICE_FDAT_FILE,
        spliced_sectors,
        &spliced_fdat,
        &mut manifest_lines,
    )?;
    total_bytes += spliced_fdat.len() as u64;

    on_progress(ProgressEvent {
        fraction: 0.89,
        message: "Extracting JP subtitle text table...".to_string(),
    });
    let jp_subs = extract_jp_fdat200_subs(&jp_fdat)?;
    let sub_sectors = jp_subs.len().div_ceil(MODE2_F1_SIZE) as u32;
    write_overlay_file(
        out_dir,
        SUB_FDAT_FILE,
        sub_sectors,
        &jp_subs,
        &mut manifest_lines,
    )?;
    total_bytes += jp_subs.len() as u64;

    on_progress(ProgressEvent {
        fraction: 0.94,
        message: "Extracting JP 12x12 kanji/kana font...".to_string(),
    });
    let jp_font = extract_rtim100_font(&mut iso, rtim_entry, false)?;
    let font_sectors = jp_font.len().div_ceil(MODE2_F1_SIZE) as u32;
    write_overlay_file(
        out_dir,
        SUB_FONT_FILE,
        font_sectors,
        &jp_font,
        &mut manifest_lines,
    )?;
    total_bytes += jp_font.len() as u64;

    let mut menus_installed = false;
    if let Some(entry) = menu_tim_entry {
        on_progress(ProgressEvent {
            fraction: 0.96,
            message: "Extracting JP GG/MS/MENU_TIM.T...".to_string(),
        });
        let raw = read_iso_f1_file(&mut iso, entry)?;
        let secs = raw.len().div_ceil(MODE2_F1_SIZE) as u32;
        write_overlay_file(out_dir, MENU_TIM_FILE, secs, &raw, &mut manifest_lines)?;
        total_bytes += raw.len() as u64;
        menus_installed = true;
    }
    if let Some(entry) = menu_tmd_entry {
        on_progress(ProgressEvent {
            fraction: 0.97,
            message: "Extracting JP GG/MS/MENU_TMD.T...".to_string(),
        });
        let raw = read_iso_f1_file(&mut iso, entry)?;
        let secs = raw.len().div_ceil(MODE2_F1_SIZE) as u32;
        write_overlay_file(out_dir, MENU_TMD_FILE, secs, &raw, &mut manifest_lines)?;
        total_bytes += raw.len() as u64;
        menus_installed = true;
    }
    if let Some(entry) = mis_entry {
        on_progress(ProgressEvent {
            fraction: 0.98,
            message: "Extracting and normalizing JP GG/MS/MIS.T...".to_string(),
        });
        let raw = read_iso_f1_file(&mut iso, entry)?;
        let norm = normalize_jp_mis_t(&raw)?;
        let secs = norm.len().div_ceil(MODE2_F1_SIZE) as u32;
        write_overlay_file(out_dir, MIS_ARCHIVE_FILE, secs, &norm, &mut manifest_lines)?;
        total_bytes += norm.len() as u64;
        menus_installed = true;
    }

    on_progress(ProgressEvent {
        fraction: 0.99,
        message: "Extracting JP menu dialogs and writing strings.ini...".to_string(),
    });
    let retail_pairs = extract_jp_fdat201_translations(&usa_fdat, &jp_fdat).unwrap_or_default();
    let strings_ini = build_jp_strings_ini(&retail_pairs);
    let strings_path = out_dir.join(LOCALE_STRINGS_FILE);
    fs::write(&strings_path, &strings_ini)
        .map_err(|e| format!("Failed writing {}: {e}", strings_path.display()))?;
    manifest_lines.push(format!(
        "{} {} {LOCALE_STRINGS_FILE}",
        strings_ini.len().div_ceil(MODE2_F1_SIZE),
        sha1_hex(&strings_ini)
    ));
    total_bytes += strings_ini.len() as u64;

    write_locale_ini(out_dir, "jp", "JAPANESE", "sjis", false)?;
    let manifest_path = out_dir.join("locale_manifest.txt");
    let mut manifest_text = manifest_lines.join("\n");
    manifest_text.push('\n');
    fs::write(&manifest_path, manifest_text)
        .map_err(|e| format!("Failed to write {}: {e}", manifest_path.display()))?;

    Ok((xa_count, str_count, true, true, menus_installed, total_bytes))
}

fn extract_ptbr_disc_overlay(
    ptbr_disc_path: &Path,
    base_disc_path: Option<&Path>,
    out_dir: &Path,
    on_progress: &mut dyn FnMut(ProgressEvent),
) -> Result<u64, String> {
    fs::create_dir_all(out_dir)
        .map_err(|e| format!("Failed to create output directory {}: {e}", out_dir.display()))?;
    let mut iso = IsoDisc::open(ptbr_disc_path)?;
    let files = iso.list_files()?;
    let fdat_entry = files
        .iter()
        .find(|f| normalize_iso_path(&f.path) == VOICE_FDAT_FILE)
        .ok_or_else(|| format!("GG/COM/FDAT.T not found in {}.", ptbr_disc_path.display()))?;
    let rtim_entry = files
        .iter()
        .find(|f| normalize_iso_path(&f.path) == RTIM_ARCHIVE_FILE)
        .ok_or_else(|| format!("GG/COM/RTIM.T not found in {}.", ptbr_disc_path.display()))?;
    let menu_tim_entry = files
        .iter()
        .find(|f| normalize_iso_path(&f.path) == MENU_TIM_FILE)
        .ok_or_else(|| format!("GG/MS/MENU_TIM.T not found in {}.", ptbr_disc_path.display()))?;
    let mis_entry = files
        .iter()
        .find(|f| normalize_iso_path(&f.path) == MIS_ARCHIVE_FILE)
        .ok_or_else(|| format!("GG/MS/MIS.T not found in {}.", ptbr_disc_path.display()))?;

    let mut total_bytes = 0u64;
    let mut manifest_lines = Vec::with_capacity(8);
    manifest_lines.push("# Armored Core PT-BR locale overlay manifest".to_string());

    on_progress(ProgressEvent {
        fraction: 0.15,
        message: "Reading PT-BR GG/COM/FDAT.T...".to_string(),
    });
    let ptbr_fdat = read_iso_f1_file(&mut iso, fdat_entry)?;

    on_progress(ProgressEvent {
        fraction: 0.30,
        message: "Extracting PT-BR subtitle text table...".to_string(),
    });
    let ptbr_subs = extract_jp_fdat200_subs(&ptbr_fdat)?;
    let sub_sectors = ptbr_subs.len().div_ceil(MODE2_F1_SIZE) as u32;
    write_overlay_file(
        out_dir,
        SUB_FDAT_FILE,
        sub_sectors,
        &ptbr_subs,
        &mut manifest_lines,
    )?;
    total_bytes += ptbr_subs.len() as u64;

    on_progress(ProgressEvent {
        fraction: 0.45,
        message: "Extracting PT-BR subtitle font...".to_string(),
    });
    let ptbr_font = extract_rtim100_font(&mut iso, rtim_entry, true)?;
    let font_sectors = ptbr_font.len().div_ceil(MODE2_F1_SIZE) as u32;
    write_overlay_file(
        out_dir,
        SUB_FONT_FILE,
        font_sectors,
        &ptbr_font,
        &mut manifest_lines,
    )?;
    total_bytes += ptbr_font.len() as u64;

    on_progress(ProgressEvent {
        fraction: 0.60,
        message: "Extracting PT-BR GG/MS/MENU_TIM.T...".to_string(),
    });
    let menu_tim_raw = read_iso_f1_file(&mut iso, menu_tim_entry)?;
    let menu_tim_secs = menu_tim_raw.len().div_ceil(MODE2_F1_SIZE) as u32;
    write_overlay_file(
        out_dir,
        MENU_TIM_FILE,
        menu_tim_secs,
        &menu_tim_raw,
        &mut manifest_lines,
    )?;
    total_bytes += menu_tim_raw.len() as u64;

    on_progress(ProgressEvent {
        fraction: 0.78,
        message: "Extracting PT-BR GG/MS/MIS.T...".to_string(),
    });
    let mis_raw = read_iso_f1_file(&mut iso, mis_entry)?;
    let mis_secs = mis_raw.len().div_ceil(MODE2_F1_SIZE) as u32;
    write_overlay_file(
        out_dir,
        MIS_ARCHIVE_FILE,
        mis_secs,
        &mis_raw,
        &mut manifest_lines,
    )?;
    total_bytes += mis_raw.len() as u64;

    on_progress(ProgressEvent {
        fraction: 0.90,
        message: "Extracting PT-BR menu dialogs and writing strings.ini...".to_string(),
    });
    let usa_fdat = load_usa_base_fdat(out_dir, base_disc_path)?;
    let retail_pairs = extract_usa_translation_fdat201_pairs(&usa_fdat, &ptbr_fdat)?;
    let strings_ini = build_ptbr_strings_ini(&retail_pairs);
    let strings_path = out_dir.join(LOCALE_STRINGS_FILE);
    fs::write(&strings_path, &strings_ini)
        .map_err(|e| format!("Failed writing {}: {e}", strings_path.display()))?;
    manifest_lines.push(format!(
        "{} {} {LOCALE_STRINGS_FILE}",
        strings_ini.len().div_ceil(MODE2_F1_SIZE),
        sha1_hex(&strings_ini)
    ));
    total_bytes += strings_ini.len() as u64;

    write_locale_ini(out_dir, "pt-br", "PT-BR", "ascii", true)?;
    let manifest_path = out_dir.join("locale_manifest.txt");
    let mut manifest_text = manifest_lines.join("\n");
    manifest_text.push('\n');
    fs::write(&manifest_path, manifest_text)
        .map_err(|e| format!("Failed to write {}: {e}", manifest_path.display()))?;

    Ok(total_bytes)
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

    write_locale_ini(out_dir, "jp", "JAPANESE", "sjis", false)?;
    let manifest_path = out_dir.join("locale_manifest.txt");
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

    if let Some(ref patch_path) = opts.patch_path {
        if !patch_path.is_file() {
            return Err(format!("Patch file not found: {}", patch_path.display()));
        }
        let target_dir = resolve_locale_out_dir(&opts.out_dir, "jp");
        fs::create_dir_all(&target_dir)
            .map_err(|e| format!("Failed to create output directory {}: {e}", target_dir.display()))?;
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

        let tmp_bin = target_dir.join(".undub_patched.tmp.bin");
        let _guard = TempFileGuard::new(tmp_bin.clone());
        apply_vcdiff_patch(&opts.disc_path, patch_path, &tmp_bin, on_progress)?;

        let (xa_count, str_count, fdat_installed, total_bytes) =
            extract_overlay_files(&tmp_bin, &target_dir, 0.72, 0.27, on_progress)?;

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
            out_dir: target_dir,
            locale_code: "jp".to_string(),
            xa_count,
            str_count,
            fdat_installed,
            jp_subs_installed: false,
            menus_installed: false,
            total_bytes,
        })
    } else {
        on_progress(ProgressEvent {
            fraction: 0.0,
            message: "Inspecting disc image...".to_string(),
        });
        let probe = inspect_voice_disc(&opts.disc_path)?;
        let target_dir = resolve_locale_out_dir(&opts.out_dir, &probe.detected_locale);
        fs::create_dir_all(&target_dir)
            .map_err(|e| format!("Failed to create output directory {}: {e}", target_dir.display()))?;
        if probe.is_ptbr {
            let total_bytes = extract_ptbr_disc_overlay(
                &opts.disc_path,
                opts.base_disc_path.as_deref(),
                &target_dir,
                on_progress,
            )?;
            on_progress(ProgressEvent {
                fraction: 1.0,
                message: "Installed PT-BR subtitles, font, menus, briefings, and strings.".to_string(),
            });
            return Ok(UndubResult {
                out_dir: target_dir,
                locale_code: "pt-br".to_string(),
                xa_count: 0,
                str_count: 0,
                fdat_installed: false,
                jp_subs_installed: true,
                menus_installed: true,
                total_bytes,
            });
        }
        if probe.is_japan {
            let (xa_count, str_count, fdat_installed, jp_subs_installed, menus_installed, total_bytes) =
                extract_jp_disc_overlay(
                    &opts.disc_path,
                    opts.base_disc_path.as_deref(),
                    &target_dir,
                    on_progress,
                )?;
            let msg = if menus_installed {
                format!(
                    "Installed {xa_count} voice XA, {str_count} FMV STR, spliced COM voice FDAT.T, JP subtitles/font, and JP menus."
                )
            } else {
                format!(
                    "Installed {xa_count} voice XA, {str_count} FMV STR, spliced COM voice FDAT.T, and JP subtitles/font."
                )
            };
            on_progress(ProgressEvent {
                fraction: 1.0,
                message: msg,
            });
            return Ok(UndubResult {
                out_dir: target_dir,
                locale_code: "jp".to_string(),
                xa_count,
                str_count,
                fdat_installed,
                jp_subs_installed,
                menus_installed,
                total_bytes,
            });
        }
        on_progress(ProgressEvent {
            fraction: 0.03,
            message: "Reading voice files from disc image...".to_string(),
        });
        let (xa_count, str_count, fdat_installed, total_bytes) =
            extract_overlay_files(&opts.disc_path, &target_dir, 0.05, 0.94, on_progress)?;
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
            out_dir: target_dir,
            locale_code: "jp".to_string(),
            xa_count,
            str_count,
            fdat_installed,
            jp_subs_installed: false,
            menus_installed: false,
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
            base_disc_path: None,
            out_dir: out_dir.clone(),
        };
        let res = run_install_undub(&opts, &mut |_| {}).unwrap();
        assert_eq!(res.xa_count, VOICE_XA_FILES.len());
        assert_eq!(res.str_count, ENDING_STR_FILES.len());
        assert!(res.fdat_installed);
        assert!(!res.jp_subs_installed);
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

        let manifest = fs::read_to_string(out_dir.join("locale_manifest.txt")).unwrap();
        assert!(manifest.contains("GG/BGM/TALK00.XA"));
        assert!(manifest.contains("GG/STR/ACED5.STR"));
        assert!(manifest.contains("GG/COM/FDAT.T"));
        let loc_ini = fs::read_to_string(out_dir.join("locale.ini")).unwrap();
        assert!(loc_ini.contains("code=jp"));
        assert!(loc_ini.contains("name=JAPANESE"));
        assert!(loc_ini.contains("encoding=sjis"));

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

    fn build_len_blocks(blocks: &[Vec<u8>]) -> Vec<u8> {
        let mut out = Vec::new();
        for b in blocks {
            out.extend_from_slice(&(b.len() as u32).to_le_bytes());
            out.extend_from_slice(b);
        }
        let padded = out.len().div_ceil(MODE2_F1_SIZE) * MODE2_F1_SIZE;
        out.resize(padded, 0);
        out
    }

    fn build_synthetic_fdat_t(tag: u8, voice_tag: u8, sub_tag: u8) -> Vec<u8> {
        let mut entries: Vec<Vec<u8>> = vec![Vec::new(); 205];
        // Even mission overlay (code) - must stay USA after splicing.
        entries[2] = vec![tag; 2048];
        // Odd mission data (19 blocks; voice blocks are 5 and 13..=18).
        let mut m3_blocks: Vec<Vec<u8>> = Vec::with_capacity(19);
        for bi in 0..19 {
            if VOICE_MISSION_BLOCK_INDICES.contains(&bi) {
                m3_blocks.push(vec![voice_tag.wrapping_add(bi as u8); 32]);
            } else {
                m3_blocks.push(vec![tag.wrapping_add(bi as u8); 32]);
            }
        }
        entries[3] = build_len_blocks(&m3_blocks);
        // System entry 200 (8 blocks; subtitle tables are 4..=6).
        let mut s200_blocks: Vec<Vec<u8>> = Vec::with_capacity(8);
        for bi in 0..8 {
            if (4..=6).contains(&bi) {
                s200_blocks.push(vec![sub_tag.wrapping_add(bi as u8); 128]);
            } else {
                s200_blocks.push(vec![tag; 32]);
            }
        }
        entries[200] = build_len_blocks(&s200_blocks);
        // System entry 201 (menu/UI) - must stay USA after splicing.
        entries[201] = vec![tag.wrapping_add(0x55); 2048];
        pack_fdat_entries(&entries).unwrap()
    }

    fn build_synthetic_tim(flags: u32, px: u16, py: u16, fill: u8) -> Vec<u8> {
        let mut tim = Vec::new();
        tim.extend_from_slice(&0x10u32.to_le_bytes());
        tim.extend_from_slice(&flags.to_le_bytes());
        if (flags & 8) != 0 {
            let clen = 12u32 + 32;
            tim.extend_from_slice(&clen.to_le_bytes());
            tim.extend_from_slice(&256u16.to_le_bytes());
            tim.extend_from_slice(&500u16.to_le_bytes());
            tim.extend_from_slice(&16u16.to_le_bytes());
            tim.extend_from_slice(&1u16.to_le_bytes());
            tim.extend_from_slice(&[0xFFu8; 32]);
        }
        let plen = 12u32 + 32;
        tim.extend_from_slice(&plen.to_le_bytes());
        tim.extend_from_slice(&px.to_le_bytes());
        tim.extend_from_slice(&py.to_le_bytes());
        tim.extend_from_slice(&4u16.to_le_bytes());
        tim.extend_from_slice(&4u16.to_le_bytes());
        tim.extend_from_slice(&vec![fill; 32]);
        tim
    }

    fn build_synthetic_jp_disc_and_usa_fdat() -> (Vec<u8>, Vec<u8>, Vec<u8>) {
        let usa_fdat = build_synthetic_fdat_t(0x10, 0x20, 0x30);
        let jp_fdat = build_synthetic_fdat_t(0x90, 0xC0, 0xE0);
        let mut rtim_100 = build_synthetic_tim(0x08, 320, 256, 0x11);
        let font_tim = build_synthetic_tim(0x08, 832, 256, 0x77);
        rtim_100.extend_from_slice(&font_tim);
        let mut rtim_entries: Vec<Vec<u8>> = vec![Vec::new(); 0x65];
        rtim_entries[0x64] = rtim_100;
        let jp_rtim = pack_fdat_entries(&rtim_entries).unwrap();

        let mut sectors: Vec<[u8; SECTOR_RAW]> = Vec::new();
        for lba in 0..16 {
            sectors.push(make_raw_mode2_sector(lba, &[0u8; 2048], [0; 8]));
        }
        let mut pvd = [0u8; 2048];
        pvd[0] = 1;
        pvd[1..6].copy_from_slice(b"CD001");
        pvd[158..162].copy_from_slice(&17u32.to_le_bytes());
        pvd[166..170].copy_from_slice(&2048u32.to_le_bytes());
        sectors.push(make_raw_mode2_sector(16, &pvd, [0; 8]));
        for lba in 17..22 {
            sectors.push(make_raw_mode2_sector(lba, &[0u8; 2048], [0; 8]));
        }
        let boot_lba = 22u32;
        sectors.push(make_raw_mode2_sector(boot_lba, &[0x55u8; 2048], [0; 8]));

        let mut bgm_dir = Vec::new();
        push_dir_record(&mut bgm_dir, 19, 2048, 0x02, &[0]);
        push_dir_record(&mut bgm_dir, 18, 2048, 0x02, &[1]);
        for (i, path) in VOICE_XA_FILES.iter().enumerate() {
            let name = path.rsplit('/').next().unwrap();
            let lba = sectors.len() as u32;
            let payload = [0xB0u8.wrapping_add(i as u8); 2048];
            let sub = [1, 0, 0x44 | 0x80, 0, 1, 0, 0x44 | 0x80, 0];
            sectors.push(make_raw_mode2_sector(lba, &payload, sub));
            push_dir_record(&mut bgm_dir, lba, 2048, 0x00, format!("{name};1").as_bytes());
        }

        let mut str_dir = Vec::new();
        push_dir_record(&mut str_dir, 20, 2048, 0x02, &[0]);
        push_dir_record(&mut str_dir, 18, 2048, 0x02, &[1]);
        for (i, path) in ALL_STR_FILES.iter().enumerate() {
            let name = path.rsplit('/').next().unwrap();
            let lba = sectors.len() as u32;
            let payload = [0xD0u8.wrapping_add(i as u8); 2048];
            let sub = [1, 0, 0x48, 0, 1, 0, 0x48, 0];
            sectors.push(make_raw_mode2_sector(lba, &payload, sub));
            push_dir_record(&mut str_dir, lba, 2048, 0x00, format!("{name};1").as_bytes());
        }

        let mut com_dir = Vec::new();
        push_dir_record(&mut com_dir, 21, 2048, 0x02, &[0]);
        push_dir_record(&mut com_dir, 18, 2048, 0x02, &[1]);
        let fdat_lba = sectors.len() as u32;
        for chunk in jp_fdat.chunks(MODE2_F1_SIZE) {
            sectors.push(make_raw_mode2_sector(sectors.len() as u32, chunk, [0; 8]));
        }
        push_dir_record(&mut com_dir, fdat_lba, jp_fdat.len() as u32, 0x00, b"FDAT.T;1");
        let rtim_lba = sectors.len() as u32;
        for chunk in jp_rtim.chunks(MODE2_F1_SIZE) {
            sectors.push(make_raw_mode2_sector(sectors.len() as u32, chunk, [0; 8]));
        }
        push_dir_record(&mut com_dir, rtim_lba, jp_rtim.len() as u32, 0x00, b"RTIM.T;1");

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
        push_dir_record(&mut root_dir, boot_lba, 2048, 0x00, b"SLPS_009.00;1");

        sectors[17] = make_raw_mode2_sector(17, &root_dir, [0; 8]);
        sectors[18] = make_raw_mode2_sector(18, &gg_dir, [0; 8]);
        sectors[19] = make_raw_mode2_sector(19, &bgm_dir, [0; 8]);
        sectors[20] = make_raw_mode2_sector(20, &str_dir, [0; 8]);
        sectors[21] = make_raw_mode2_sector(21, &com_dir, [0; 8]);

        let mut jp_disc = Vec::with_capacity(sectors.len() * SECTOR_RAW);
        for s in sectors {
            jp_disc.extend_from_slice(&s);
        }
        (jp_disc, usa_fdat, font_tim)
    }

    #[test]
    fn jp_disc_probe_splice_and_sub_extract() {
        let dir = temp_test_dir("jpdisc");
        let usa_bin = dir.join("usa.bin");
        let jp_bin = dir.join("jp.bin");
        let out_dir = dir.join("assets/ac1/locale/jp");
        let usa_fdat_path = dir.join("assets/ac1/disc/GG/COM/FDAT.T");
        fs::create_dir_all(usa_fdat_path.parent().unwrap()).unwrap();

        fs::write(&usa_bin, build_synthetic_ac1_bin(0x10)).unwrap();
        let usa_probe = inspect_voice_disc(&usa_bin).unwrap();
        assert!(!usa_probe.is_japan);
        assert_eq!(usa_probe.boot_name, "SLUS_013.23");

        let (jp_disc, usa_fdat, expected_font) = build_synthetic_jp_disc_and_usa_fdat();
        fs::write(&jp_bin, jp_disc).unwrap();
        fs::write(&usa_fdat_path, &usa_fdat).unwrap();

        // Confirm USA FDAT.T resolution works from both locale/jp/ (2 levels up) and legacy undub/ (1 level up).
        let loaded_two_up = load_usa_base_fdat(&out_dir, None).unwrap();
        assert_eq!(loaded_two_up, usa_fdat);
        let loaded_one_up = load_usa_base_fdat(&dir.join("assets/ac1/undub"), None).unwrap();
        assert_eq!(loaded_one_up, usa_fdat);

        let jp_probe = inspect_voice_disc(&jp_bin).unwrap();
        assert!(jp_probe.is_japan);
        assert_eq!(jp_probe.boot_name, "SLPS_009.00");
        assert!(jp_probe.has_fdat && jp_probe.has_rtim);

        let opts = UndubOptions {
            disc_path: jp_bin,
            patch_path: None,
            base_disc_path: None,
            out_dir: out_dir.clone(),
        };
        let res = run_install_undub(&opts, &mut |_| {}).unwrap();
        assert_eq!(res.xa_count, VOICE_XA_FILES.len());
        assert_eq!(res.str_count, ALL_STR_FILES.len());
        assert!(res.fdat_installed);
        assert!(res.jp_subs_installed);

        let spliced = fs::read(out_dir.join(VOICE_FDAT_FILE)).unwrap();
        let entries = unpack_fdat_entries(&spliced).unwrap();
        assert_eq!(entries.len(), 205);
        // Even mission overlay and system entry 201 must stay USA.
        assert_eq!(entries[2][0], 0x10);
        assert_eq!(entries[201][0], 0x65);
        // Odd mission entry 3: non-voice blocks stay USA, voice blocks come from JP.
        let m3 = walk_len_blocks(&entries[3], 19).unwrap();
        for (bi, blk) in m3.iter().enumerate() {
            let expected = if VOICE_MISSION_BLOCK_INDICES.contains(&bi) {
                0xC0u8.wrapping_add(bi as u8)
            } else {
                0x10u8.wrapping_add(bi as u8)
            };
            assert!(blk.iter().all(|&b| b == expected), "block {bi} mismatch");
        }
        assert!(verify_t_archive_entry_checksum(&entries[3]), "spliced FDAT[3] checksum mismatch");
        // System entry 200 inside spliced FDAT.T must stay USA.
        let s200 = walk_len_blocks(&entries[200], 8).unwrap();
        assert_eq!(s200[4][0], 0x34);

        let subs = fs::read(out_dir.join(SUB_FDAT_FILE)).unwrap();
        let sub_blks = walk_len_blocks(&subs, 3).unwrap();
        assert_eq!(sub_blks[0][0], 0xE4);
        assert_eq!(sub_blks[1][0], 0xE5);
        assert_eq!(sub_blks[2][0], 0xE6);

        let font = fs::read(out_dir.join(SUB_FONT_FILE)).unwrap();
        assert_eq!(font, expected_font);

        let loc_ini = fs::read_to_string(out_dir.join("locale.ini")).unwrap();
        assert!(loc_ini.contains("code=jp"));
        assert!(loc_ini.contains("name=JAPANESE"));
        assert!(loc_ini.contains("encoding=sjis"));

        let manifest = fs::read_to_string(out_dir.join("locale_manifest.txt")).unwrap();
        assert!(manifest.contains(SUB_FDAT_FILE));
        assert!(manifest.contains(SUB_FONT_FILE));
        assert!(manifest.contains("GG/STR/ACOPA.STR"));
        assert!(manifest.contains("GG/STR/STAFF.STR"));

        let _ = fs::remove_dir_all(&dir);
    }

    fn verify_t_archive_entry_checksum(entry: &[u8]) -> bool {
        if entry.len() < 4 || entry.len() % 4 != 0 {
            return false;
        }
        let body_end = entry.len() - 4;
        let mut sum = 0x1234_5678u32;
        for chunk in entry[..body_end].chunks_exact(4) {
            sum = sum.wrapping_add(u32::from_le_bytes([chunk[0], chunk[1], chunk[2], chunk[3]]));
        }
        let stored = u32::from_le_bytes([
            entry[body_end],
            entry[body_end + 1],
            entry[body_end + 2],
            entry[body_end + 3],
        ]);
        sum == stored
    }

    #[test]
    fn normalize_jp_mis_t_repacks_to_78_byte_even_records() {
        let mut entries: Vec<Vec<u8>> = vec![Vec::new(); 0x332];
        // Build two 38-byte JP lines: one even SJIS, one odd ASCII+SJIS.
        let mut desc = Vec::new();
        let mut l0 = [0u8; 38];
        l0[0..4].copy_from_slice(&[0x90, 0xB6, 0x91, 0xCC]); // 2 SJIS chars (even)
        l0[36..38].copy_from_slice(b"\r\n");
        let mut l1 = [0u8; 38];
        l1[0..3].copy_from_slice(b"ABC"); // 3 bytes (odd -> padded with 1 space)
        l1[36..38].copy_from_slice(b"\r\n");
        desc.extend_from_slice(&l0);
        desc.extend_from_slice(&l1);
        desc.resize(6144, 0);
        entries[0x331] = desc;

        let jp_mis = pack_fdat_entries(&entries).unwrap();
        let norm_mis = normalize_jp_mis_t(&jp_mis).unwrap();
        let out_entries = unpack_t_archive(&norm_mis).unwrap();
        let out_desc = &out_entries[0x331];
        assert!(out_desc.len() >= 0xC31 * 4);
        assert_eq!(out_desc.len() % MODE2_F1_SIZE, 0);
        assert!(verify_t_archive_entry_checksum(out_desc), "normalized MIS[0x331] checksum mismatch");
        // Record 0: 4 bytes + CRLF at [4..6]
        assert_eq!(&out_desc[0..6], &[0x90, 0xB6, 0x91, 0xCC, b'\r', b'\n']);
        // Record 1 at stride 78: "ABC \r\n" (even 4 bytes before CR)
        assert_eq!(&out_desc[78..84], b"ABC \r\n");
    }

    #[test]
    fn jp_ui_strings_valid_sjis_and_fit_boxes() {
        let mut seen = std::collections::HashSet::new();
        for &(key, val) in JP_UI_STRINGS {
            assert!(seen.insert(key), "duplicate [ui] key {key}");
            assert!(
                is_valid_gt_text_bytes(val),
                "invalid SJIS or >0x9872 glyph in {key}"
            );
            if key.starts_with("opt_desc_") || key.starts_with("opt_cat_desc_") || key.starts_with("ctrl_desc_") {
                assert_eq!(val.last(), Some(&b'>'), "{key} must end with '>'");
                assert!(val.len() - 1 <= 34, "{key} too wide ({} bytes)", val.len() - 1);
            } else if key.starts_with("dlg_") {
                assert_eq!(val.last(), Some(&b'>'), "{key} must end with '>'");
                assert!(val.len() - 1 <= 16, "{key} dialog too wide ({} bytes)", val.len() - 1);
            } else if key.starts_with("val_") {
                assert!(val.len() <= 12, "{key} value too wide ({} bytes)", val.len());
            }
        }
        let ini = build_jp_strings_ini(&[]);
        assert!(ini.starts_with(b"# Armored Core JP UI strings (Shift-JIS)\n[ui]\n"));
        assert!(ini.windows(10).any(|w| w == b"opt_cat_vs"));
    }

    #[test]
    fn strings_ini_escapes_sjis_trail_backslash_and_extracts_aligned() {
        let mut buf = vec![0u8; 0x100];
        let s1 = b"Hello>";
        buf[0x04..0x04 + s1.len()].copy_from_slice(s1);
        // Shift-JIS 0x94 0x5C (trail byte is ASCII '\') followed by '>'
        let s2 = [0x94u8, 0x5C, b'>'];
        buf[0x10..0x10 + s2.len()].copy_from_slice(&s2);
        // Unaligned junk ending in '>' must be ignored.
        buf[0x21..0x24].copy_from_slice(b"NO>");

        let extracted = extract_aligned_gt_strings(&buf, buf.len());
        assert_eq!(extracted.len(), 2);
        assert_eq!(extracted[0], s1);
        assert_eq!(extracted[1], s2);

        let pairs = vec![("Test>".to_string(), s2.to_vec())];
        let ini = build_jp_strings_ini(&pairs);
        assert!(ini.windows(b"Test>=\"\x94\\\\>\"".len()).any(|w| w == b"Test>=\"\x94\\\\>\""));
    }

    #[test]
    fn resolve_locale_out_dir_routes_locale_root_and_default_jp() {
        assert_eq!(
            resolve_locale_out_dir(Path::new("/a/b/locale"), "pt-br"),
            PathBuf::from("/a/b/locale/pt-br")
        );
        assert_eq!(
            resolve_locale_out_dir(Path::new("/a/b/locale"), "jp"),
            PathBuf::from("/a/b/locale/jp")
        );
        assert_eq!(
            resolve_locale_out_dir(Path::new("/a/b/locale/jp"), "pt-br"),
            PathBuf::from("/a/b/locale/pt-br")
        );
        assert_eq!(
            resolve_locale_out_dir(Path::new("/a/b/custom_out"), "pt-br"),
            PathBuf::from("/a/b/custom_out")
        );
    }

    #[test]
    fn ptbr_ui_strings_fit_boxes_and_escape_0x7f() {
        let mut seen = std::collections::HashSet::new();
        for &(key, val) in PTBR_UI_STRINGS {
            assert!(seen.insert(key), "duplicate PT-BR [ui] key {key}");
            assert!(
                val.iter().all(|&b| (0x20..=0x7F).contains(&b)),
                "unexpected byte in PT-BR {key}"
            );
            if key.starts_with("opt_desc_") || key.starts_with("opt_cat_desc_") || key.starts_with("ctrl_desc_") {
                assert_eq!(val.last(), Some(&b'>'), "{key} must end with '>'");
                assert!(val.len() - 1 <= 34, "{key} too wide ({} bytes)", val.len() - 1);
            } else if key.starts_with("dlg_") {
                assert_eq!(val.last(), Some(&b'>'), "{key} must end with '>'");
                assert!(val.len() - 1 <= 16, "{key} dialog too wide ({} bytes)", val.len() - 1);
            } else if key.starts_with("val_") {
                assert!(val.len() <= 12, "{key} value too wide ({} bytes)", val.len());
            }
        }
        let ini = build_ptbr_strings_ini(&[("A=B>".to_string(), b"rob\x7f l{mina>".to_vec())]);
        assert!(ini.windows(b"\"A=B>\"=\"rob\\x7f l{mina>\"".len()).any(|w| w == b"\"A=B>\"=\"rob\\x7f l{mina>\""));
    }

    #[test]
    fn extract_usa_translation_pairs_handles_ptbr_glyphs() {
        let mut usa_entries = vec![vec![0u8; 4]; 202];
        let mut tr_entries = vec![vec![0u8; 4]; 202];
        let mut u201 = vec![0u8; MODE2_F1_SIZE];
        let mut t201 = vec![0u8; MODE2_F1_SIZE];

        let u1 = b"You have new mail.>";
        let t1 = b"Nova mensagem.    >";
        u201[0x24..0x24 + u1.len()].copy_from_slice(u1);
        t201[0x24..0x24 + t1.len()].copy_from_slice(t1);

        let u2 = b"Robot blade>";
        let t2 = b"rob\x7f l{mina>";
        u201[0x40..0x40 + u2.len()].copy_from_slice(u2);
        t201[0x40..0x40 + t2.len()].copy_from_slice(t2);

        let u3 = b"Same>";
        u201[0x60..0x60 + u3.len()].copy_from_slice(u3);
        t201[0x60..0x60 + u3.len()].copy_from_slice(u3);

        usa_entries[201] = u201;
        tr_entries[201] = t201;

        let usa_fdat = pack_fdat_entries(&usa_entries).unwrap();
        let tr_fdat = pack_fdat_entries(&tr_entries).unwrap();
        let pairs = extract_usa_translation_fdat201_pairs(&usa_fdat, &tr_fdat).unwrap();
        assert_eq!(pairs.len(), 2);
        assert_eq!(pairs[0].0, "You have new mail.>");
        assert_eq!(pairs[0].1, t1);
        assert_eq!(pairs[1].0, "Robot blade>");
        assert_eq!(pairs[1].1, t2);
    }

    #[test]
    fn extract_rtim100_font_includes_second_page_when_requested() {
        let make_tim = |px: u16, py: u16, fill: u8| -> Vec<u8> {
            let mut t = Vec::new();
            t.extend_from_slice(&0x10u32.to_le_bytes()); // magic
            t.extend_from_slice(&0u32.to_le_bytes()); // 4bpp, no CLUT
            t.extend_from_slice(&20u32.to_le_bytes()); // plen = 12 + 8
            t.extend_from_slice(&px.to_le_bytes());
            t.extend_from_slice(&py.to_le_bytes());
            t.extend_from_slice(&2u16.to_le_bytes()); // pw
            t.extend_from_slice(&2u16.to_le_bytes()); // ph
            t.extend_from_slice(&[fill; 8]);
            t
        };
        let t1 = make_tim(832, 256, 0x11);
        let t2 = make_tim(896, 256, 0x22);
        let mut bundle = Vec::new();
        bundle.extend_from_slice(&t1);
        bundle.extend_from_slice(&t2);

        let one = extract_rtim100_font_from_bytes(&bundle, false).unwrap();
        assert_eq!(one, t1);
        let both = extract_rtim100_font_from_bytes(&bundle, true).unwrap();
        assert_eq!(both, bundle);
    }
}
