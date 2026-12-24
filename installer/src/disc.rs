use std::convert::TryInto;
use std::fs::{self, File};
use std::io::{BufReader, Read, Seek, SeekFrom};
use std::path::{Path, PathBuf};

use chd::metadata::{KnownMetadata, Metadata};
use chd::Chd;

use crate::manifest::{DiscFile, SectorMode};

pub const SECTOR_RAW: usize = 2352;
pub const MODE2_SUBHDR_OFF: usize = 16;
pub const MODE2_XA_SIZE: usize = 2336;
pub const MODE2_F1_OFF: usize = 24;
pub const MODE2_F1_SIZE: usize = 2048;
pub const CHD_CD_FRAME_SIZE: usize = 2448;

pub trait SectorSource {
    fn read_raw_sector(&mut self, lba: u32, buf: &mut [u8; SECTOR_RAW]) -> Result<(), String>;
}

pub fn parse_cue_bin_name(cue_text: &str) -> Result<String, String> {
    for line in cue_text.lines() {
        let trimmed = line.trim_start();
        if trimmed.len() >= 5 && trimmed[..4].eq_ignore_ascii_case("FILE") {
            let after = &trimmed[4..];
            if !after
                .chars()
                .next()
                .map(char::is_whitespace)
                .unwrap_or(false)
            {
                continue;
            }
            let rest = after.trim_start();
            if let Some(quoted) = rest.strip_prefix('"') {
                if let Some(end) = quoted.find('"') {
                    return Ok(quoted[..end].to_string());
                }
            } else if let Some(tok) = rest.split_whitespace().next() {
                return Ok(tok.to_string());
            }
        }
    }
    Err("Could not find a FILE entry in .cue sheet.".to_string())
}

pub fn resolve_bin_from_cue(cue_path: &Path) -> Result<PathBuf, String> {
    let text = fs::read_to_string(cue_path)
        .map_err(|e| format!("Failed to read .cue file {}: {e}", cue_path.display()))?;
    let bin_name = parse_cue_bin_name(&text)
        .map_err(|e| format!("{e} ({})", cue_path.display()))?;
    let cue_dir = cue_path.parent().unwrap_or_else(|| Path::new("."));
    let direct = cue_dir.join(&bin_name);
    if direct.is_file() {
        return Ok(direct);
    }
    // Fall back to case-insensitive filename matching on Linux filesystems.
    if let Ok(entries) = fs::read_dir(cue_dir) {
        let target_name = Path::new(&bin_name)
            .file_name()
            .and_then(|s| s.to_str())
            .unwrap_or(&bin_name);
        for entry in entries.flatten() {
            let p = entry.path();
            if p.is_file() {
                if let Some(fname) = p.file_name().and_then(|s| s.to_str()) {
                    if fname.eq_ignore_ascii_case(target_name) {
                        return Ok(p);
                    }
                }
            }
        }
    }
    Err(format!(
        "BIN file referenced by .cue not found: {}",
        direct.display()
    ))
}

pub struct BinSectorSource {
    file: File,
    path: PathBuf,
}

impl BinSectorSource {
    pub fn open(bin_path: &Path) -> Result<Self, String> {
        let file = File::open(bin_path)
            .map_err(|e| format!("Failed to open disc image {}: {e}", bin_path.display()))?;
        Ok(Self {
            file,
            path: bin_path.to_path_buf(),
        })
    }
}

impl SectorSource for BinSectorSource {
    fn read_raw_sector(&mut self, lba: u32, buf: &mut [u8; SECTOR_RAW]) -> Result<(), String> {
        let offset = (lba as u64) * (SECTOR_RAW as u64);
        self.file
            .seek(SeekFrom::Start(offset))
            .map_err(|e| format!("Seek failed at LBA {lba} in {}: {e}", self.path.display()))?;
        self.file
            .read_exact(buf)
            .map_err(|e| format!("Short read at LBA {lba} in {}: {e}", self.path.display()))
    }
}

#[derive(Debug, Clone, PartialEq, Eq)]
pub struct TrackMeta {
    pub track: u32,
    pub track_type: String,
    pub pregap: u32,
}

pub fn parse_chd_track_meta(text: &str) -> TrackMeta {
    let mut track = 0u32;
    let mut track_type = String::new();
    let mut pregap = 0u32;
    for token in text.trim_end_matches('\0').split_whitespace() {
        if let Some(val) = token.strip_prefix("TRACK:") {
            track = val.parse().unwrap_or(0);
        } else if let Some(val) = token.strip_prefix("TYPE:") {
            track_type = val.to_ascii_uppercase();
        } else if let Some(val) = token.strip_prefix("PREGAP:") {
            pregap = val.parse().unwrap_or(0);
        }
    }
    TrackMeta {
        track,
        track_type,
        pregap,
    }
}

pub fn frame_to_hunk(frame: u32, frames_per_hunk: u32) -> (u32, usize) {
    let hunk_idx = frame / frames_per_hunk;
    let frame_in_hunk = (frame % frames_per_hunk) as usize;
    (hunk_idx, frame_in_hunk)
}

pub struct ChdSectorSource {
    chd: Chd<BufReader<File>>,
    hunk_size: usize,
    frame_stride: usize,
    frames_per_hunk: u32,
    hunk_count: u32,
    start_frame: u32,
    cached_hunk: Option<u32>,
    hunk_buf: Vec<u8>,
    cmp_buf: Vec<u8>,
}

impl ChdSectorSource {
    pub fn open(chd_path: &Path) -> Result<Self, String> {
        let file = File::open(chd_path)
            .map_err(|e| format!("Failed to open CHD image {}: {e}", chd_path.display()))?;
        let mut chd = Chd::open(BufReader::new(file), None)
            .map_err(|e| format!("Failed to parse CHD {}: {e}", chd_path.display()))?;

        let hunk_size = chd.header().hunk_size() as usize;
        let hunk_count = chd.header().hunk_count();
        let frame_stride = if hunk_size > 0 && hunk_size % CHD_CD_FRAME_SIZE == 0 {
            CHD_CD_FRAME_SIZE
        } else if hunk_size > 0 && hunk_size % SECTOR_RAW == 0 {
            SECTOR_RAW
        } else {
            return Err(format!(
                "CHD {} does not appear to be a raw CD-ROM image (hunk_size={hunk_size}).",
                chd_path.display()
            ));
        };
        let frames_per_hunk = (hunk_size / frame_stride) as u32;

        let metas: Vec<Metadata> = chd
            .metadata_refs()
            .try_into()
            .map_err(|e: chd::Error| format!("Failed to read CHD metadata: {e}"))?;

        let mut track1: Option<TrackMeta> = None;
        for meta in metas {
            if meta.metatag == KnownMetadata::CdRomTrack2 as u32
                || meta.metatag == KnownMetadata::CdRomTrack as u32
            {
                if let Ok(s) = std::str::from_utf8(&meta.value) {
                    let parsed = parse_chd_track_meta(s);
                    let is_track1 = parsed.track == 1;
                    if is_track1 || track1.is_none() {
                        track1 = Some(parsed);
                        if is_track1 {
                            break;
                        }
                    }
                }
            }
        }

        let mut pregap = 0u32;
        if let Some(t1) = &track1 {
            pregap = t1.pregap;
            if !t1.track_type.is_empty()
                && !matches!(
                    t1.track_type.as_str(),
                    "MODE2_RAW" | "MODE2_FORM_MIX" | "MODE2_FORM1" | "MODE2"
                )
            {
                return Err(format!(
                    "Unsupported CHD Track 1 type '{}' (expected MODE2_RAW or MODE2_FORM_MIX).",
                    t1.track_type
                ));
            }
            if matches!(t1.track_type.as_str(), "MODE2_FORM1") {
                return Err(
                    "CHD Track 1 is MODE2_FORM1 (2048-byte only); a raw 2352-byte PlayStation dump is required."
                        .to_string(),
                );
            }
        }

        let hunk_buf = chd.get_hunksized_buffer();
        let mut src = Self {
            chd,
            hunk_size,
            frame_stride,
            frames_per_hunk,
            hunk_count,
            start_frame: 0,
            cached_hunk: None,
            hunk_buf,
            cmp_buf: Vec::new(),
        };

        // Probe Track 1 start frame offset (0 first, then pregap if set) by checking ISO9660 PVD.
        let mut test_sec = [0u8; SECTOR_RAW];
        let mut found_start = None;
        let candidates: Vec<u32> = if pregap > 0 {
            vec![0, pregap]
        } else {
            vec![0]
        };
        for cand in candidates {
            src.start_frame = cand;
            if src.read_raw_sector(16, &mut test_sec).is_ok()
                && &test_sec[MODE2_F1_OFF + 1..MODE2_F1_OFF + 6] == b"CD001"
            {
                found_start = Some(cand);
                break;
            }
        }
        src.start_frame = found_start.unwrap_or(0);
        Ok(src)
    }

    fn load_hunk(&mut self, hunk_idx: u32) -> Result<(), String> {
        if self.cached_hunk == Some(hunk_idx) {
            return Ok(());
        }
        if hunk_idx >= self.hunk_count {
            return Err(format!(
                "CHD hunk index {hunk_idx} out of range (total {}).",
                self.hunk_count
            ));
        }
        self.cached_hunk = None;
        if self.hunk_buf.len() != self.hunk_size {
            self.hunk_buf.resize(self.hunk_size, 0);
        }
        let mut hunk = self
            .chd
            .hunk(hunk_idx)
            .map_err(|e| format!("Failed to locate CHD hunk {hunk_idx}: {e}"))?;
        hunk.read_hunk_in(&mut self.cmp_buf, &mut self.hunk_buf)
            .map_err(|e| format!("Failed to decompress CHD hunk {hunk_idx}: {e}"))?;
        self.cached_hunk = Some(hunk_idx);
        Ok(())
    }
}

impl SectorSource for ChdSectorSource {
    fn read_raw_sector(&mut self, lba: u32, buf: &mut [u8; SECTOR_RAW]) -> Result<(), String> {
        let frame = self
            .start_frame
            .checked_add(lba)
            .ok_or_else(|| format!("Frame overflow at LBA {lba}"))?;
        let (hunk_idx, frame_in_hunk) = frame_to_hunk(frame, self.frames_per_hunk);
        self.load_hunk(hunk_idx)?;
        let off = frame_in_hunk * self.frame_stride;
        buf.copy_from_slice(&self.hunk_buf[off..off + SECTOR_RAW]);
        Ok(())
    }
}

pub struct IsoDisc {
    source: Box<dyn SectorSource>,
    root_lba: u32,
    root_size: u32,
    raw_buf: [u8; SECTOR_RAW],
}

impl IsoDisc {
    pub fn open(input_path: &Path) -> Result<Self, String> {
        let ext = input_path
            .extension()
            .and_then(|s| s.to_str())
            .map(|s| s.to_ascii_lowercase())
            .unwrap_or_default();

        let source: Box<dyn SectorSource> = match ext.as_str() {
            "chd" => Box::new(ChdSectorSource::open(input_path)?),
            "cue" => {
                let bin_path = resolve_bin_from_cue(input_path)?;
                Box::new(BinSectorSource::open(&bin_path)?)
            }
            "bin" | "img" | "iso" => {
                if !input_path.is_file() {
                    return Err(format!("Image not found: {}", input_path.display()));
                }
                Box::new(BinSectorSource::open(input_path)?)
            }
            other => {
                return Err(format!(
                    "Unsupported image extension '.{other}'. Pass a .chd, .cue, or .bin file."
                ));
            }
        };

        let mut disc = Self {
            source,
            root_lba: 0,
            root_size: 0,
            raw_buf: [0u8; SECTOR_RAW],
        };

        let mut pvd = [0u8; MODE2_F1_SIZE];
        disc.read_f1_sector(16, &mut pvd)?;
        if &pvd[1..6] != b"CD001" {
            return Err(format!(
                "Expected ISO9660 MODE2/2352 PVD ('CD001') at LBA 16 in {}.",
                input_path.display()
            ));
        }
        disc.root_lba = u32::from_le_bytes(pvd[158..162].try_into().unwrap());
        disc.root_size = u32::from_le_bytes(pvd[166..170].try_into().unwrap());
        Ok(disc)
    }

    pub fn read_f1_sector(&mut self, lba: u32, out: &mut [u8; MODE2_F1_SIZE]) -> Result<(), String> {
        self.source.read_raw_sector(lba, &mut self.raw_buf)?;
        out.copy_from_slice(&self.raw_buf[MODE2_F1_OFF..MODE2_F1_OFF + MODE2_F1_SIZE]);
        Ok(())
    }

    pub fn read_xa_sector(&mut self, lba: u32, out: &mut [u8; MODE2_XA_SIZE]) -> Result<(), String> {
        self.source.read_raw_sector(lba, &mut self.raw_buf)?;
        out.copy_from_slice(&self.raw_buf[MODE2_SUBHDR_OFF..MODE2_SUBHDR_OFF + MODE2_XA_SIZE]);
        Ok(())
    }

    pub fn read_file_f1(&mut self, lba: u32, size: u64) -> Result<Vec<u8>, String> {
        let mut out = Vec::with_capacity(size as usize);
        let sectors = size.div_ceil(MODE2_F1_SIZE as u64) as u32;
        let mut sec = [0u8; MODE2_F1_SIZE];
        let mut remaining = size as usize;
        for i in 0..sectors {
            self.read_f1_sector(lba + i, &mut sec)?;
            let take = remaining.min(MODE2_F1_SIZE);
            out.extend_from_slice(&sec[..take]);
            remaining -= take;
        }
        Ok(out)
    }

    pub fn list_files(&mut self) -> Result<Vec<DiscFile>, String> {
        let mut files = Vec::new();
        self.walk_dir(self.root_lba, self.root_size, "", &mut files)?;
        files.sort_by_key(|f| f.lba);
        Ok(files)
    }

    fn walk_dir(
        &mut self,
        dir_lba: u32,
        dir_size: u32,
        prefix: &str,
        out: &mut Vec<DiscFile>,
    ) -> Result<(), String> {
        let dir_secs = (dir_size as usize).div_ceil(MODE2_F1_SIZE);
        let mut buf = vec![0u8; dir_secs * MODE2_F1_SIZE];
        let mut sec = [0u8; MODE2_F1_SIZE];
        for i in 0..dir_secs {
            self.read_f1_sector(dir_lba + i as u32, &mut sec)?;
            let dst = i * MODE2_F1_SIZE;
            buf[dst..dst + MODE2_F1_SIZE].copy_from_slice(&sec);
        }

        let mut pos = 0usize;
        while pos < buf.len() {
            let rlen = buf[pos] as usize;
            if rlen == 0 {
                let next_sec = ((pos / MODE2_F1_SIZE) + 1) * MODE2_F1_SIZE;
                if next_sec <= pos {
                    break;
                }
                pos = next_sec;
                continue;
            }
            if pos + rlen > buf.len() || rlen < 33 {
                return Err("Malformed ISO9660 directory entry.".to_string());
            }
            let lba = u32::from_le_bytes(buf[pos + 2..pos + 6].try_into().unwrap());
            let size = u32::from_le_bytes(buf[pos + 10..pos + 14].try_into().unwrap()) as u64;
            let flags = buf[pos + 25];
            let nlen = buf[pos + 32] as usize;
            let raw_name = &buf[pos + 33..pos + 33 + nlen];
            pos += rlen;

            if raw_name == [0] || raw_name == [1] {
                continue;
            }
            let ascii: String = raw_name
                .iter()
                .filter(|b| b.is_ascii())
                .map(|&b| b as char)
                .collect();
            let name = ascii.split(';').next().unwrap_or("");
            if name.is_empty() {
                continue;
            }
            let rel = if prefix.is_empty() {
                name.to_string()
            } else {
                format!("{prefix}/{name}")
            };

            if (flags & 0x02) != 0 {
                self.walk_dir(lba, size as u32, &rel, out)?;
            } else {
                let sectors = size.div_ceil(MODE2_F1_SIZE as u64) as u32;
                let upper = name.to_ascii_uppercase();
                let mode = if upper.ends_with(".XA") || upper.ends_with(".STR") {
                    SectorMode::Xa
                } else {
                    SectorMode::F1
                };
                out.push(DiscFile {
                    path: rel,
                    lba,
                    size,
                    sectors,
                    mode,
                    sha1: String::new(),
                });
            }
        }
        Ok(())
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn cue_parser_handles_quoted_unquoted_and_case() {
        assert_eq!(
            parse_cue_bin_name("FILE \"Armored Core (USA).bin\" BINARY\n  TRACK 01 MODE2/2352")
                .unwrap(),
            "Armored Core (USA).bin"
        );
        assert_eq!(
            parse_cue_bin_name("file disc.bin BINARY\n  TRACK 01 MODE2/2352").unwrap(),
            "disc.bin"
        );
        assert!(parse_cue_bin_name("CATALOG 0000000000000").is_err());
    }

    #[test]
    fn chd_metadata_and_frame_math() {
        let meta = parse_chd_track_meta(
            "TRACK:1 TYPE:MODE2_RAW SUBTYPE:NONE FRAMES:12345 PREGAP:150 PGTYPE:MODE1 PGSUB:NONE POSTGAP:0\0",
        );
        assert_eq!(meta.track, 1);
        assert_eq!(meta.track_type, "MODE2_RAW");
        assert_eq!(meta.pregap, 150);

        assert_eq!(frame_to_hunk(0, 8), (0, 0));
        assert_eq!(frame_to_hunk(7, 8), (0, 7));
        assert_eq!(frame_to_hunk(16, 8), (2, 0));
        assert_eq!(frame_to_hunk(19, 8), (2, 3));
    }
}
