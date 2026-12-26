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
    pub xa_count: usize,
    pub str_count: usize,
    pub fdat_installed: bool,
    pub jp_subs_installed: bool,
    pub menus_installed: bool,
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

pub fn inspect_voice_disc(path: &Path) -> Result<VoiceDiscProbe, String> {
    let mut iso = IsoDisc::open(path)?;
    let files = iso.list_files()?;
    let mut boot_name = String::new();
    let mut xa_count = 0usize;
    let mut str_count = 0usize;
    let mut has_fdat = false;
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
            has_fdat = true;
        } else if norm == RTIM_ARCHIVE_FILE {
            has_rtim = true;
        }
    }

    if xa_count < VOICE_XA_FILES.len() {
        return Err(format!(
            "Incomplete voice disc: found {xa_count}/{} voice XA files in {}.",
            VOICE_XA_FILES.len(),
            path.display()
        ));
    }

    let is_japan = boot_name.starts_with("SLPS_") || boot_name.starts_with("SCPS_");
    Ok(VoiceDiscProbe {
        boot_name,
        is_japan,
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
            let padded_len = raw.len().div_ceil(MODE2_F1_SIZE) * MODE2_F1_SIZE;
            raw.resize(padded_len, 0);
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

fn extract_jp_rtim100_font(iso: &mut IsoDisc, rtim_entry: &DiscFile) -> Result<Vec<u8>, String> {
    let total_sectors = rtim_entry.size.div_ceil(MODE2_F1_SIZE as u64) as u32;
    let mut hdr = [0u8; MODE2_F1_SIZE];
    iso.read_f1_sector(rtim_entry.lba, &mut hdr)?;
    let count = u16::from_le_bytes([hdr[0], hdr[1]]) as usize;
    if count <= 0x64 || 2 + (count + 1) * 2 > MODE2_F1_SIZE {
        return Err(format!("JP RTIM.T does not contain entry 0x64 (count={count})."));
    }
    let off0 = u16::from_le_bytes([hdr[2 + 0x64 * 2], hdr[2 + 0x64 * 2 + 1]]) as u32;
    let off1 = u16::from_le_bytes([hdr[2 + 0x65 * 2], hdr[2 + 0x65 * 2 + 1]]) as u32;
    if off1 <= off0 || off1 > total_sectors {
        return Err(format!("Invalid JP RTIM.T entry 0x64 sector range {off0}..{off1}."));
    }
    let nsec = off1 - off0;
    let mut buf = vec![0u8; (nsec as usize) * MODE2_F1_SIZE];
    let mut sec = [0u8; MODE2_F1_SIZE];
    for s in 0..nsec {
        iso.read_f1_sector(rtim_entry.lba + off0 + s, &mut sec)?;
        let dst = (s as usize) * MODE2_F1_SIZE;
        buf[dst..dst + MODE2_F1_SIZE].copy_from_slice(&sec);
    }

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
        if (flags & 3) == 0 && px == 832 && py == 256 {
            return Ok(buf[pos..end].to_vec());
        }
        pos = end;
    }

    Err("JP 12x12 font TIM (4-bit at VRAM 832,256) not found in RTIM[0x64].".to_string())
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

fn write_locale_ini(out_dir: &Path, code: &str, name: &str, encoding: &str) -> Result<(), String> {
    let path = out_dir.join("locale.ini");
    let body = format!("code={code}\nname={name}\nencoding={encoding}\n");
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
    let padded_len = repacked.len().div_ceil(MODE2_F1_SIZE) * MODE2_F1_SIZE;
    repacked.resize(padded_len, 0);
    entries[0x331] = repacked;
    pack_fdat_entries(&entries)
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
    let jp_font = extract_jp_rtim100_font(&mut iso, rtim_entry)?;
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

    write_locale_ini(out_dir, "jp", "JAPANESE", "sjis")?;
    let manifest_path = out_dir.join("locale_manifest.txt");
    let mut manifest_text = manifest_lines.join("\n");
    manifest_text.push('\n');
    fs::write(&manifest_path, manifest_text)
        .map_err(|e| format!("Failed to write {}: {e}", manifest_path.display()))?;

    Ok((xa_count, str_count, true, true, menus_installed, total_bytes))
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

    write_locale_ini(out_dir, "jp", "JAPANESE", "sjis")?;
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
        if probe.is_japan {
            let (xa_count, str_count, fdat_installed, jp_subs_installed, menus_installed, total_bytes) =
                extract_jp_disc_overlay(
                    &opts.disc_path,
                    opts.base_disc_path.as_deref(),
                    &opts.out_dir,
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
                out_dir: opts.out_dir.clone(),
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
        // Record 0: 4 bytes + CRLF at [4..6]
        assert_eq!(&out_desc[0..6], &[0x90, 0xB6, 0x91, 0xCC, b'\r', b'\n']);
        // Record 1 at stride 78: "ABC \r\n" (even 4 bytes before CR)
        assert_eq!(&out_desc[78..84], b"ABC \r\n");
    }
}
