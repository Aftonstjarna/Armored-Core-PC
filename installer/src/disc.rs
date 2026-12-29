use std::convert::TryInto;
use std::fs::{self, File};
use std::io::{BufReader, BufWriter, Read, Seek, SeekFrom, Write};
use std::path::{Path, PathBuf};

use chd::metadata::{KnownMetadata, Metadata};
use chd::Chd;

use crate::extract::sha1_hex;
use crate::manifest::{is_boot_name, lookup_boot_hash, DiscFile, SectorMode};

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
    // Fall back to case-insensitive filename matching on Linux filesystems,
    // then <cue_stem>.bin/.img, then a sole .bin/.img in the same directory
    // (handles fan translations whose .cue still names the original USA .bin).
    if let Ok(entries) = fs::read_dir(cue_dir) {
        let target_name = Path::new(&bin_name)
            .file_name()
            .and_then(|s| s.to_str())
            .unwrap_or(&bin_name);
        let cue_stem = cue_path.file_stem().and_then(|s| s.to_str());
        let mut stem_match: Option<PathBuf> = None;
        let mut single_bin: Option<PathBuf> = None;
        let mut bin_count = 0usize;

        for entry in entries.flatten() {
            let p = entry.path();
            if !p.is_file() {
                continue;
            }
            let Some(fname) = p.file_name().and_then(|s| s.to_str()) else {
                continue;
            };
            if fname.eq_ignore_ascii_case(target_name) {
                return Ok(p);
            }
            let ext_is_bin = p
                .extension()
                .and_then(|s| s.to_str())
                .map(|s| s.eq_ignore_ascii_case("bin") || s.eq_ignore_ascii_case("img"))
                .unwrap_or(false);
            if ext_is_bin {
                if let Some(stem) = cue_stem {
                    let fstem = p.file_stem().and_then(|s| s.to_str()).unwrap_or("");
                    if fstem.eq_ignore_ascii_case(stem) && stem_match.is_none() {
                        stem_match = Some(p.clone());
                    }
                }
                bin_count += 1;
                if bin_count == 1 {
                    single_bin = Some(p);
                } else {
                    single_bin = None;
                }
            }
        }
        if let Some(p) = stem_match {
            return Ok(p);
        }
        if bin_count == 1 {
            if let Some(p) = single_bin {
                return Ok(p);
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
    pub subtype: String,
    pub frames: u32,
    pub pregap: u32,
    pub pgtype: String,
    pub pgsub: String,
    pub postgap: u32,
}

impl TrackMeta {
    pub fn data_size(&self) -> Result<usize, String> {
        match self.track_type.as_str() {
            "MODE1" | "MODE2_FORM1" => Ok(2048),
            "MODE1_RAW" | "MODE2_RAW" | "AUDIO" => Ok(2352),
            "MODE2" | "MODE2_FORM_MIX" => Ok(2336),
            "MODE2_FORM2" => Ok(2324),
            other => Err(format!(
                "Unsupported CHD track {} type '{other}'.",
                self.track
            )),
        }
    }

    pub fn cue_type(&self) -> Result<&'static str, String> {
        match self.track_type.as_str() {
            "MODE1" => Ok("MODE1/2048"),
            "MODE1_RAW" => Ok("MODE1/2352"),
            "MODE2" | "MODE2_FORM_MIX" => Ok("MODE2/2336"),
            "MODE2_FORM1" => Ok("MODE2/2048"),
            "MODE2_FORM2" => Ok("MODE2/2324"),
            "MODE2_RAW" => Ok("MODE2/2352"),
            "AUDIO" => Ok("AUDIO"),
            other => Err(format!(
                "Unsupported CHD track {} type '{other}'.",
                self.track
            )),
        }
    }

    pub fn is_audio(&self) -> bool {
        self.track_type == "AUDIO"
    }

    /// True when pregap sectors are physically stored in the CHD (matches chdman's pgdatasize > 0).
    pub fn pregap_in_file(&self) -> bool {
        self.pregap > 0
            && !self.pgtype.is_empty()
            && !self.pgtype.starts_with('V')
            && self.pgtype != "NONE"
    }

    /// MAME pads every CD track inside a CHD to a 4-frame boundary (CD_TRACK_PADDING).
    pub fn chd_padded_frames(&self) -> u32 {
        self.frames.div_ceil(4) * 4
    }
}

pub fn parse_chd_track_meta(text: &str) -> TrackMeta {
    let mut track = 0u32;
    let mut track_type = String::new();
    let mut subtype = String::new();
    let mut frames = 0u32;
    let mut pregap = 0u32;
    let mut pgtype = String::new();
    let mut pgsub = String::new();
    let mut postgap = 0u32;
    for token in text.trim_end_matches('\0').split_whitespace() {
        if let Some(val) = token.strip_prefix("TRACK:") {
            track = val.parse().unwrap_or(0);
        } else if let Some(val) = token.strip_prefix("TYPE:") {
            track_type = val.to_ascii_uppercase();
        } else if let Some(val) = token.strip_prefix("SUBTYPE:") {
            subtype = val.to_ascii_uppercase();
        } else if let Some(val) = token.strip_prefix("FRAMES:") {
            frames = val.parse().unwrap_or(0);
        } else if let Some(val) = token.strip_prefix("PREGAP:") {
            pregap = val.parse().unwrap_or(0);
        } else if let Some(val) = token.strip_prefix("PGTYPE:") {
            pgtype = val.to_ascii_uppercase();
        } else if let Some(val) = token.strip_prefix("PGSUB:") {
            pgsub = val.to_ascii_uppercase();
        } else if let Some(val) = token.strip_prefix("POSTGAP:") {
            postgap = val.parse().unwrap_or(0);
        }
    }
    TrackMeta {
        track,
        track_type,
        subtype,
        frames,
        pregap,
        pgtype,
        pgsub,
        postgap,
    }
}

pub fn msf_from_frames(frames: u32) -> String {
    let mm = frames / (75 * 60);
    let ss = (frames / 75) % 60;
    let ff = frames % 75;
    format!("{mm:02}:{ss:02}:{ff:02}")
}

pub fn build_cue_sheet(bin_filename: &str, tracks: &[TrackMeta]) -> Result<String, String> {
    if tracks.is_empty() {
        return Err("CHD contains no CD-ROM track metadata.".to_string());
    }
    let mut out = format!("FILE \"{bin_filename}\" BINARY\n");
    let mut frameoffs = 0u32;
    for t in tracks {
        let cue_type = t.cue_type()?;
        out.push_str(&format!("  TRACK {:02} {cue_type}\n", t.track));
        if t.pregap > 0 && !t.pregap_in_file() {
            out.push_str(&format!("    PREGAP {}\n", msf_from_frames(t.pregap)));
            out.push_str(&format!("    INDEX 01 {}\n", msf_from_frames(frameoffs)));
        } else if t.pregap > 0 && t.pregap_in_file() {
            out.push_str(&format!("    INDEX 00 {}\n", msf_from_frames(frameoffs)));
            out.push_str(&format!(
                "    INDEX 01 {}\n",
                msf_from_frames(frameoffs + t.pregap)
            ));
        } else {
            out.push_str(&format!("    INDEX 01 {}\n", msf_from_frames(frameoffs)));
        }
        if t.postgap > 0 {
            out.push_str(&format!("    POSTGAP {}\n", msf_from_frames(t.postgap)));
        }
        frameoffs = frameoffs
            .checked_add(t.frames)
            .ok_or_else(|| "Frame counter overflow while building .cue sheet.".to_string())?;
    }
    Ok(out)
}

#[derive(Debug, Clone)]
pub struct ChdSummary {
    pub tracks: Vec<TrackMeta>,
    pub total_frames: u32,
    pub total_bytes: u64,
}

#[derive(Debug, Clone)]
pub struct ChdExtractResult {
    pub cue_path: PathBuf,
    pub bin_path: PathBuf,
    pub track_count: usize,
    pub total_frames: u32,
    pub total_bytes: u64,
}

pub fn resolve_chd_output_paths(
    chd_path: &Path,
    out: Option<&Path>,
) -> Result<(PathBuf, PathBuf), String> {
    let stem = chd_path
        .file_stem()
        .and_then(|s| s.to_str())
        .filter(|s| !s.is_empty())
        .unwrap_or("disc");
    match out {
        None => {
            let dir = chd_path.parent().unwrap_or_else(|| Path::new("."));
            let dir = if dir.as_os_str().is_empty() {
                Path::new(".")
            } else {
                dir
            };
            Ok((dir.join(format!("{stem}.cue")), dir.join(format!("{stem}.bin"))))
        }
        Some(p) => {
            let is_cue = p
                .extension()
                .and_then(|s| s.to_str())
                .map(|s| s.eq_ignore_ascii_case("cue"))
                .unwrap_or(false);
            if is_cue {
                Ok((p.to_path_buf(), p.with_extension("bin")))
            } else {
                Ok((p.join(format!("{stem}.cue")), p.join(format!("{stem}.bin"))))
            }
        }
    }
}

fn read_chd_tracks(chd: &mut Chd<BufReader<File>>) -> Result<Vec<TrackMeta>, String> {
    let metas: Vec<Metadata> = chd
        .metadata_refs()
        .try_into()
        .map_err(|e: chd::Error| format!("Failed to read CHD metadata: {e}"))?;
    let mut tracks = Vec::new();
    for meta in metas {
        if meta.metatag == KnownMetadata::CdRomTrack2 as u32
            || meta.metatag == KnownMetadata::CdRomTrack as u32
            || meta.metatag == KnownMetadata::GdRomTrack as u32
        {
            if let Ok(s) = std::str::from_utf8(&meta.value) {
                tracks.push(parse_chd_track_meta(s));
            }
        }
    }
    tracks.sort_by_key(|t| t.track);
    Ok(tracks)
}

fn open_chd_image(
    chd_path: &Path,
) -> Result<(Chd<BufReader<File>>, usize, usize, u32, u32, Vec<TrackMeta>), String> {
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
    let tracks = read_chd_tracks(&mut chd)?;
    Ok((chd, hunk_size, frame_stride, frames_per_hunk, hunk_count, tracks))
}

fn validate_tracks_for_extract(chd_path: &Path, tracks: &[TrackMeta]) -> Result<(u32, u64), String> {
    if tracks.is_empty() {
        return Err(format!(
            "CHD {} contains no CD-ROM track metadata.",
            chd_path.display()
        ));
    }
    let mut total_frames = 0u32;
    let mut total_bytes = 0u64;
    for t in tracks {
        if t.frames == 0 {
            return Err(format!(
                "CHD {} track {} has 0 frames.",
                chd_path.display(),
                t.track
            ));
        }
        let sector_bytes = t.data_size()? as u64;
        total_frames = total_frames
            .checked_add(t.frames)
            .ok_or_else(|| "Total frame count overflow in CHD metadata.".to_string())?;
        total_bytes = total_bytes
            .checked_add((t.frames as u64) * sector_bytes)
            .ok_or_else(|| "Total byte size overflow in CHD metadata.".to_string())?;
    }
    Ok((total_frames, total_bytes))
}

pub fn inspect_chd(chd_path: &Path) -> Result<ChdSummary, String> {
    let (_chd, _hunk_size, _frame_stride, _frames_per_hunk, _hunk_count, tracks) =
        open_chd_image(chd_path)?;
    let (total_frames, total_bytes) = validate_tracks_for_extract(chd_path, &tracks)?;
    Ok(ChdSummary {
        tracks,
        total_frames,
        total_bytes,
    })
}

pub fn extract_chd_to_cue_bin(
    chd_path: &Path,
    out: Option<&Path>,
    on_progress: &mut dyn FnMut(f32, String),
) -> Result<ChdExtractResult, String> {
    let (chd, hunk_size, frame_stride, frames_per_hunk, hunk_count, tracks) =
        open_chd_image(chd_path)?;
    let (total_frames, total_bytes) = validate_tracks_for_extract(chd_path, &tracks)?;
    let (cue_path, bin_path) = resolve_chd_output_paths(chd_path, out)?;
    let bin_filename = bin_path
        .file_name()
        .and_then(|s| s.to_str())
        .filter(|s| !s.is_empty())
        .ok_or_else(|| format!("Invalid output .bin filename: {}", bin_path.display()))?;
    let cue_text = build_cue_sheet(bin_filename, &tracks)?;

    if let Some(parent) = bin_path.parent() {
        if !parent.as_os_str().is_empty() {
            fs::create_dir_all(parent)
                .map_err(|e| format!("Failed to create {}: {e}", parent.display()))?;
        }
    }
    if let Some(parent) = cue_path.parent() {
        if !parent.as_os_str().is_empty() {
            fs::create_dir_all(parent)
                .map_err(|e| format!("Failed to create {}: {e}", parent.display()))?;
        }
    }

    let bin_file = File::create(&bin_path)
        .map_err(|e| format!("Failed to create {}: {e}", bin_path.display()))?;
    let mut src = ChdSectorSource::with_chd(chd, hunk_size, frame_stride, frames_per_hunk, hunk_count, 1);

    let write_res = (|| -> Result<(), String> {
        let mut writer = BufWriter::with_capacity(1024 * 1024, bin_file);
        let mut chd_frame_cursor = 0u32;
        let mut written_frames = 0u32;
        let mut sector_buf = [0u8; SECTOR_RAW];

        for t in &tracks {
            let data_size = t.data_size()?;
            let is_audio = t.is_audio();
            on_progress(
                written_frames as f32 / total_frames as f32,
                format!(
                    "Extracting track {:02} ({}, {} frames)...",
                    t.track, t.track_type, t.frames
                ),
            );
            for f in 0..t.frames {
                let frame = chd_frame_cursor
                    .checked_add(f)
                    .ok_or_else(|| format!("Frame overflow while extracting track {}.", t.track))?;
                let (hunk_idx, frame_in_hunk) = frame_to_hunk(frame, src.frames_per_hunk);
                let slot = src.load_hunk(hunk_idx)?;
                let off = frame_in_hunk * src.frame_stride;
                sector_buf[..data_size].copy_from_slice(&src.cache[slot].data[off..off + data_size]);
                if is_audio {
                    for pair in sector_buf[..data_size].chunks_exact_mut(2) {
                        pair.swap(0, 1);
                    }
                }
                writer
                    .write_all(&sector_buf[..data_size])
                    .map_err(|e| format!("Failed writing {}: {e}", bin_path.display()))?;
                written_frames += 1;
                if written_frames % 128 == 0 {
                    on_progress(
                        written_frames as f32 / total_frames as f32,
                        format!("Extracting track {:02} ({written_frames}/{total_frames} frames)...", t.track),
                    );
                }
            }
            chd_frame_cursor = chd_frame_cursor
                .checked_add(t.chd_padded_frames())
                .ok_or_else(|| "CHD frame cursor overflow.".to_string())?;
        }

        writer
            .flush()
            .map_err(|e| format!("Failed flushing {}: {e}", bin_path.display()))?;
        fs::write(&cue_path, cue_text)
            .map_err(|e| format!("Failed writing {}: {e}", cue_path.display()))?;
        Ok(())
    })();

    if let Err(err) = write_res {
        let _ = fs::remove_file(&bin_path);
        let _ = fs::remove_file(&cue_path);
        return Err(err);
    }

    on_progress(1.0, format!("Extracted {} ({} tracks).", cue_path.display(), tracks.len()));
    Ok(ChdExtractResult {
        cue_path,
        bin_path,
        track_count: tracks.len(),
        total_frames,
        total_bytes,
    })
}

pub fn frame_to_hunk(frame: u32, frames_per_hunk: u32) -> (u32, usize) {
    let hunk_idx = frame / frames_per_hunk;
    let frame_in_hunk = (frame % frames_per_hunk) as usize;
    (hunk_idx, frame_in_hunk)
}

pub const CHD_CACHE_SLOTS: usize = 32;

struct ChdCacheSlot {
    idx: Option<u32>,
    last_use: u64,
    data: Vec<u8>,
}

pub struct ChdSectorSource {
    chd: Chd<BufReader<File>>,
    hunk_size: usize,
    frame_stride: usize,
    frames_per_hunk: u32,
    hunk_count: u32,
    start_frame: u32,
    cache: Vec<ChdCacheSlot>,
    cache_tick: u64,
    cmp_buf: Vec<u8>,
}

impl ChdSectorSource {
    fn with_chd(
        chd: Chd<BufReader<File>>,
        hunk_size: usize,
        frame_stride: usize,
        frames_per_hunk: u32,
        hunk_count: u32,
        cache_slots: usize,
    ) -> Self {
        let slots = cache_slots.max(1);
        let mut cache = Vec::with_capacity(slots);
        for _ in 0..slots {
            cache.push(ChdCacheSlot {
                idx: None,
                last_use: 0,
                data: Vec::new(),
            });
        }
        Self {
            chd,
            hunk_size,
            frame_stride,
            frames_per_hunk,
            hunk_count,
            start_frame: 0,
            cache,
            cache_tick: 0,
            cmp_buf: Vec::new(),
        }
    }

    pub fn open(chd_path: &Path) -> Result<Self, String> {
        let (chd, hunk_size, frame_stride, frames_per_hunk, hunk_count, tracks) =
            open_chd_image(chd_path)?;

        let track1 = tracks
            .iter()
            .find(|t| t.track == 1)
            .or_else(|| tracks.first());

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

        let mut src = Self::with_chd(
            chd,
            hunk_size,
            frame_stride,
            frames_per_hunk,
            hunk_count,
            CHD_CACHE_SLOTS,
        );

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

    fn load_hunk(&mut self, hunk_idx: u32) -> Result<usize, String> {
        self.cache_tick = self.cache_tick.wrapping_add(1);
        for (i, slot) in self.cache.iter_mut().enumerate() {
            if slot.idx == Some(hunk_idx) {
                slot.last_use = self.cache_tick;
                return Ok(i);
            }
        }
        if hunk_idx >= self.hunk_count {
            return Err(format!(
                "CHD hunk index {hunk_idx} out of range (total {}).",
                self.hunk_count
            ));
        }
        let mut target = 0usize;
        for (i, slot) in self.cache.iter().enumerate() {
            if slot.idx.is_none() {
                target = i;
                break;
            }
            if slot.last_use < self.cache[target].last_use {
                target = i;
            }
        }
        let slot = &mut self.cache[target];
        slot.idx = None;
        if slot.data.len() != self.hunk_size {
            slot.data.resize(self.hunk_size, 0);
        }
        let mut hunk = self
            .chd
            .hunk(hunk_idx)
            .map_err(|e| format!("Failed to locate CHD hunk {hunk_idx}: {e}"))?;
        hunk.read_hunk_in(&mut self.cmp_buf, &mut slot.data)
            .map_err(|e| format!("Failed to decompress CHD hunk {hunk_idx}: {e}"))?;
        slot.idx = Some(hunk_idx);
        slot.last_use = self.cache_tick;
        Ok(target)
    }
}

impl SectorSource for ChdSectorSource {
    fn read_raw_sector(&mut self, lba: u32, buf: &mut [u8; SECTOR_RAW]) -> Result<(), String> {
        let frame = self
            .start_frame
            .checked_add(lba)
            .ok_or_else(|| format!("Frame overflow at LBA {lba}"))?;
        let (hunk_idx, frame_in_hunk) = frame_to_hunk(frame, self.frames_per_hunk);
        let slot = self.load_hunk(hunk_idx)?;
        let off = frame_in_hunk * self.frame_stride;
        buf.copy_from_slice(&self.cache[slot].data[off..off + SECTOR_RAW]);
        Ok(())
    }
}

pub fn open_raw_sector_source(input_path: &Path) -> Result<(Box<dyn SectorSource>, u64), String> {
    let ext = input_path
        .extension()
        .and_then(|s| s.to_str())
        .map(|s| s.to_ascii_lowercase())
        .unwrap_or_default();

    match ext.as_str() {
        "chd" => {
            let summary = inspect_chd(input_path)?;
            let src = ChdSectorSource::open(input_path)?;
            let t1_frames = summary
                .tracks
                .iter()
                .find(|t| t.track == 1)
                .or_else(|| summary.tracks.first())
                .map(|t| t.frames.saturating_sub(src.start_frame))
                .unwrap_or(0);
            let total_bytes = (t1_frames as u64) * (SECTOR_RAW as u64);
            Ok((Box::new(src), total_bytes))
        }
        "cue" => {
            let bin_path = resolve_bin_from_cue(input_path)?;
            let len = fs::metadata(&bin_path)
                .map_err(|e| format!("Failed to stat {}: {e}", bin_path.display()))?
                .len();
            Ok((Box::new(BinSectorSource::open(&bin_path)?), len))
        }
        "bin" | "img" | "iso" => {
            if !input_path.is_file() {
                return Err(format!("Image not found: {}", input_path.display()));
            }
            let len = fs::metadata(input_path)
                .map_err(|e| format!("Failed to stat {}: {e}", input_path.display()))?
                .len();
            Ok((Box::new(BinSectorSource::open(input_path)?), len))
        }
        other => Err(format!(
            "Unsupported image extension '.{other}'. Pass a .chd, .cue, or .bin file."
        )),
    }
}

pub struct DirectDisc {
    iso: IsoDisc,
    files: Vec<DiscFile>,
}

impl DirectDisc {
    pub fn open(path: &Path, require_ac1: bool) -> Result<Self, String> {
        let mut iso = IsoDisc::open(path)?;
        let files = iso.list_files()?;
        if require_ac1 {
            let boot = files
                .iter()
                .find(|f| is_boot_name(&f.path))
                .ok_or_else(|| {
                    format!(
                        "No Armored Core boot executable found in {}.",
                        path.display()
                    )
                })?;
            let bytes = iso.read_file_f1(boot.lba, boot.size)?;
            let sha = sha1_hex(&bytes);
            match lookup_boot_hash(&sha) {
                Some(("ac1", _)) => {}
                Some((_, title)) => {
                    return Err(format!(
                        "Disc image is {title}, expected Armored Core (USA)."
                    ));
                }
                None => {
                    return Err(format!(
                        "Unrecognized boot executable {} (sha1={sha}) in {}.",
                        boot.path,
                        path.display()
                    ));
                }
            }
        }
        Ok(Self { iso, files })
    }

    pub fn files(&self) -> &[DiscFile] {
        &self.files
    }

    pub fn read_sector_body(
        &mut self,
        lba: u32,
        is_xa: bool,
        body: &mut [u8; MODE2_XA_SIZE],
    ) -> Result<(), String> {
        if is_xa {
            self.iso.read_xa_sector(lba, body)
        } else {
            body.fill(0);
            let mut f1 = [0u8; MODE2_F1_SIZE];
            self.iso.read_f1_sector(lba, &mut f1)?;
            body[8..8 + MODE2_F1_SIZE].copy_from_slice(&f1);
            Ok(())
        }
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
        assert_eq!(meta.subtype, "NONE");
        assert_eq!(meta.frames, 12345);
        assert_eq!(meta.pregap, 150);
        assert_eq!(meta.pgtype, "MODE1");
        assert_eq!(meta.pgsub, "NONE");
        assert_eq!(meta.postgap, 0);
        assert_eq!(meta.data_size().unwrap(), 2352);
        assert_eq!(meta.cue_type().unwrap(), "MODE2/2352");
        assert!(!meta.is_audio());
        assert!(meta.pregap_in_file());
        assert_eq!(meta.chd_padded_frames(), 12348);

        let vpregap = parse_chd_track_meta(
            "TRACK:2 TYPE:AUDIO SUBTYPE:NONE FRAMES:100 PREGAP:150 PGTYPE:VAUDIO PGSUB:NONE POSTGAP:75\0",
        );
        assert!(vpregap.is_audio());
        assert!(!vpregap.pregap_in_file());
        assert_eq!(vpregap.data_size().unwrap(), 2352);
        assert_eq!(vpregap.cue_type().unwrap(), "AUDIO");
        assert_eq!(vpregap.postgap, 75);
        assert_eq!(vpregap.chd_padded_frames(), 100);

        assert_eq!(frame_to_hunk(0, 8), (0, 0));
        assert_eq!(frame_to_hunk(7, 8), (0, 7));
        assert_eq!(frame_to_hunk(16, 8), (2, 0));
        assert_eq!(frame_to_hunk(19, 8), (2, 3));
    }

    #[test]
    fn cue_sheet_generation_matches_chdman() {
        assert_eq!(msf_from_frames(0), "00:00:00");
        assert_eq!(msf_from_frames(150), "00:02:00");
        assert_eq!(msf_from_frames(75 * 61 + 12), "01:01:12");

        let tracks = vec![
            parse_chd_track_meta(
                "TRACK:1 TYPE:MODE2_RAW SUBTYPE:NONE FRAMES:1000 PREGAP:0 PGTYPE:MODE1 PGSUB:NONE POSTGAP:0",
            ),
            parse_chd_track_meta(
                "TRACK:2 TYPE:AUDIO SUBTYPE:NONE FRAMES:300 PREGAP:150 PGTYPE:VAUDIO PGSUB:NONE POSTGAP:0",
            ),
            parse_chd_track_meta(
                "TRACK:3 TYPE:AUDIO SUBTYPE:NONE FRAMES:450 PREGAP:150 PGTYPE:AUDIO PGSUB:NONE POSTGAP:75",
            ),
        ];
        let cue = build_cue_sheet("Test Game.bin", &tracks).unwrap();
        let expected = "\
FILE \"Test Game.bin\" BINARY
  TRACK 01 MODE2/2352
    INDEX 01 00:00:00
  TRACK 02 AUDIO
    PREGAP 00:02:00
    INDEX 01 00:13:25
  TRACK 03 AUDIO
    INDEX 00 00:17:25
    INDEX 01 00:19:25
    POSTGAP 00:01:00
";
        assert_eq!(cue, expected);
    }

    #[test]
    fn synthetic_chd_extract_to_cue_bin_and_audio_swap() {
        let frames_per_hunk = 4u32;
        let hunk_bytes = frames_per_hunk as usize * CHD_CD_FRAME_SIZE;
        // Track 1: 5 frames -> padded to 8; Track 2: 2 frames -> padded to 4; total = 12 frames = 3 hunks.
        let total_padded_frames = 12u32;
        let hunk_count = total_padded_frames / frames_per_hunk;
        let logical_bytes = total_padded_frames as u64 * CHD_CD_FRAME_SIZE as u64;

        let t1_meta = b"TRACK:1 TYPE:MODE2_RAW SUBTYPE:NONE FRAMES:5 PREGAP:0 PGTYPE:MODE1 PGSUB:NONE POSTGAP:0\0";
        let t2_meta = b"TRACK:2 TYPE:AUDIO SUBTYPE:NONE FRAMES:2 PREGAP:0 PGTYPE:AUDIO PGSUB:NONE POSTGAP:0\0";
        let meta1_off = 124u64;
        let meta2_off = meta1_off + 16 + t1_meta.len() as u64;
        let map_off = meta2_off + 16 + t2_meta.len() as u64;
        assert!((map_off as usize) + (hunk_count as usize * 4) <= hunk_bytes);

        let mut chd_bytes = vec![0u8; (hunk_count as usize + 1) * hunk_bytes];
        // V5 header (124 bytes, uncompressed: compression codecs all 0)
        chd_bytes[0..8].copy_from_slice(b"MComprHD");
        chd_bytes[8..12].copy_from_slice(&124u32.to_be_bytes());
        chd_bytes[12..16].copy_from_slice(&5u32.to_be_bytes());
        // compression[0..4] already 0 (CodecType::None)
        chd_bytes[32..40].copy_from_slice(&logical_bytes.to_be_bytes());
        chd_bytes[40..48].copy_from_slice(&map_off.to_be_bytes());
        chd_bytes[48..56].copy_from_slice(&meta1_off.to_be_bytes());
        chd_bytes[56..60].copy_from_slice(&(hunk_bytes as u32).to_be_bytes());
        chd_bytes[60..64].copy_from_slice(&(CHD_CD_FRAME_SIZE as u32).to_be_bytes());

        // CHT2 metadata entries
        let write_meta = |buf: &mut [u8], off: usize, data: &[u8], next: u64| {
            buf[off..off + 4].copy_from_slice(b"CHT2");
            buf[off + 4] = 0x01;
            let [_, a, b, c] = (data.len() as u32).to_be_bytes();
            buf[off + 5..off + 8].copy_from_slice(&[a, b, c]);
            buf[off + 8..off + 16].copy_from_slice(&next.to_be_bytes());
            buf[off + 16..off + 16 + data.len()].copy_from_slice(data);
        };
        write_meta(&mut chd_bytes, meta1_off as usize, t1_meta, meta2_off);
        write_meta(&mut chd_bytes, meta2_off as usize, t2_meta, 0);

        // Uncompressed V5 map: each entry is u32 BE block index in units of hunk_bytes
        for i in 0..hunk_count {
            let entry_off = map_off as usize + (i as usize * 4);
            chd_bytes[entry_off..entry_off + 4].copy_from_slice(&(i + 1).to_be_bytes());
        }

        // Populate Track 1 frames 0..5 with distinct bytes; padding frames 5..8 with 0xEE
        let data_start = hunk_bytes;
        for f in 0..5usize {
            let off = data_start + f * CHD_CD_FRAME_SIZE;
            chd_bytes[off..off + SECTOR_RAW].fill(0x10 + f as u8);
        }
        for f in 5..8usize {
            let off = data_start + f * CHD_CD_FRAME_SIZE;
            chd_bytes[off..off + SECTOR_RAW].fill(0xEE);
        }
        // Populate Track 2 frames at padded cursor 8..10 with big-endian PCM pattern
        for f in 8..10usize {
            let off = data_start + f * CHD_CD_FRAME_SIZE;
            for s in (0..SECTOR_RAW).step_by(4) {
                chd_bytes[off + s..off + s + 4].copy_from_slice(&[0x12, 0x34, 0xAB, 0xCD]);
            }
        }

        let tmp = std::env::temp_dir().join(format!("ac_installer_chd_test_{}", std::process::id()));
        let _ = fs::remove_dir_all(&tmp);
        fs::create_dir_all(&tmp).unwrap();
        let chd_path = tmp.join("SampleDisc.chd");
        fs::write(&chd_path, &chd_bytes).unwrap();

        let summary = inspect_chd(&chd_path).unwrap();
        assert_eq!(summary.tracks.len(), 2);
        assert_eq!(summary.total_frames, 7);
        assert_eq!(summary.total_bytes, 7 * SECTOR_RAW as u64);

        let out_dir = tmp.join("out");
        let res = extract_chd_to_cue_bin(&chd_path, Some(&out_dir), &mut |_, _| {}).unwrap();
        assert_eq!(res.cue_path, out_dir.join("SampleDisc.cue"));
        assert_eq!(res.bin_path, out_dir.join("SampleDisc.bin"));
        assert_eq!(res.track_count, 2);
        assert_eq!(res.total_frames, 7);
        assert_eq!(res.total_bytes, 7 * SECTOR_RAW as u64);

        let cue = fs::read_to_string(&res.cue_path).unwrap();
        assert_eq!(
            cue,
            "\
FILE \"SampleDisc.bin\" BINARY
  TRACK 01 MODE2/2352
    INDEX 01 00:00:00
  TRACK 02 AUDIO
    INDEX 01 00:00:05
"
        );

        let bin = fs::read(&res.bin_path).unwrap();
        assert_eq!(bin.len(), 7 * SECTOR_RAW);
        for f in 0..5usize {
            let sec = &bin[f * SECTOR_RAW..(f + 1) * SECTOR_RAW];
            assert!(sec.iter().all(|&b| b == 0x10 + f as u8));
        }
        for f in 5..7usize {
            let sec = &bin[f * SECTOR_RAW..(f + 1) * SECTOR_RAW];
            assert_eq!(&sec[0..4], &[0x34, 0x12, 0xCD, 0xAB]);
            assert_eq!(&sec[SECTOR_RAW - 4..SECTOR_RAW], &[0x34, 0x12, 0xCD, 0xAB]);
        }

        let _ = fs::remove_dir_all(&tmp);
    }

    #[test]
    fn direct_disc_reads_form1_xa_and_caches_hunks() {
        // Minimal valid MODE2/2352 CHD v5 with ISO9660 PVD (LBA 16), root dir (LBA 18),
        // Form 1 file TEST.BIN (LBA 20), and XA file AUDIO.XA (LBA 28, in a separate hunk).
        let frames_per_hunk = 4u32;
        let hunk_bytes = frames_per_hunk as usize * CHD_CD_FRAME_SIZE;
        let total_frames = 32u32; // 8 hunks
        let hunk_count = total_frames / frames_per_hunk;
        let logical_bytes = total_frames as u64 * CHD_CD_FRAME_SIZE as u64;

        let t1_meta = b"TRACK:1 TYPE:MODE2_RAW SUBTYPE:NONE FRAMES:32 PREGAP:0 PGTYPE:MODE1 PGSUB:NONE POSTGAP:0\0";
        let meta_off = 124u64;
        let map_off = meta_off + 16 + t1_meta.len() as u64;
        assert!((map_off as usize) + (hunk_count as usize * 4) <= hunk_bytes);

        let mut chd_bytes = vec![0u8; (hunk_count as usize + 1) * hunk_bytes];
        chd_bytes[0..8].copy_from_slice(b"MComprHD");
        chd_bytes[8..12].copy_from_slice(&124u32.to_be_bytes());
        chd_bytes[12..16].copy_from_slice(&5u32.to_be_bytes());
        chd_bytes[32..40].copy_from_slice(&logical_bytes.to_be_bytes());
        chd_bytes[40..48].copy_from_slice(&map_off.to_be_bytes());
        chd_bytes[48..56].copy_from_slice(&meta_off.to_be_bytes());
        chd_bytes[56..60].copy_from_slice(&(hunk_bytes as u32).to_be_bytes());
        chd_bytes[60..64].copy_from_slice(&(CHD_CD_FRAME_SIZE as u32).to_be_bytes());

        chd_bytes[meta_off as usize..meta_off as usize + 4].copy_from_slice(b"CHT2");
        chd_bytes[meta_off as usize + 4] = 0x01;
        let [_, a, b, c] = (t1_meta.len() as u32).to_be_bytes();
        chd_bytes[meta_off as usize + 5..meta_off as usize + 8].copy_from_slice(&[a, b, c]);
        chd_bytes[meta_off as usize + 16..meta_off as usize + 16 + t1_meta.len()]
            .copy_from_slice(t1_meta);

        for i in 0..hunk_count {
            let entry_off = map_off as usize + (i as usize * 4);
            chd_bytes[entry_off..entry_off + 4].copy_from_slice(&(i + 1).to_be_bytes());
        }

        let data_start = hunk_bytes;
        let write_f1 = |buf: &mut [u8], lba: usize, payload: &[u8]| {
            let off = data_start + lba * CHD_CD_FRAME_SIZE + MODE2_F1_OFF;
            buf[off..off + payload.len()].copy_from_slice(payload);
        };
        let write_xa = |buf: &mut [u8], lba: usize, payload: &[u8]| {
            let off = data_start + lba * CHD_CD_FRAME_SIZE + MODE2_SUBHDR_OFF;
            buf[off..off + payload.len()].copy_from_slice(payload);
        };

        // PVD at LBA 16
        let mut pvd = [0u8; MODE2_F1_SIZE];
        pvd[1..6].copy_from_slice(b"CD001");
        pvd[158..162].copy_from_slice(&18u32.to_le_bytes()); // root_lba
        pvd[166..170].copy_from_slice(&(MODE2_F1_SIZE as u32).to_le_bytes()); // root_size
        write_f1(&mut chd_bytes, 16, &pvd);

        // Root directory at LBA 18
        let mut root = [0u8; MODE2_F1_SIZE];
        let mut pos = 0usize;
        let add_entry = |dir: &mut [u8], pos: &mut usize, name: &[u8], lba: u32, size: u32| {
            let nlen = name.len();
            let mut rlen = 33 + nlen;
            if rlen % 2 == 1 {
                rlen += 1;
            }
            dir[*pos] = rlen as u8;
            dir[*pos + 2..*pos + 6].copy_from_slice(&lba.to_le_bytes());
            dir[*pos + 10..*pos + 14].copy_from_slice(&size.to_le_bytes());
            dir[*pos + 25] = 0; // file
            dir[*pos + 32] = nlen as u8;
            dir[*pos + 33..*pos + 33 + nlen].copy_from_slice(name);
            *pos += rlen;
        };
        add_entry(&mut root, &mut pos, b"TEST.BIN;1", 20, 2048);
        add_entry(&mut root, &mut pos, b"AUDIO.XA;1", 28, 2048);
        write_f1(&mut chd_bytes, 18, &root);

        // Payloads in distinct hunks (LBA 20 -> hunk 5, LBA 28 -> hunk 7)
        let f1_payload: Vec<u8> = (0..MODE2_F1_SIZE).map(|i| (i.wrapping_mul(31) & 0xFF) as u8).collect();
        let xa_payload: Vec<u8> = (0..MODE2_XA_SIZE).map(|i| (i.wrapping_mul(17).wrapping_add(3) & 0xFF) as u8).collect();
        write_f1(&mut chd_bytes, 20, &f1_payload);
        write_xa(&mut chd_bytes, 28, &xa_payload);

        let tmp = std::env::temp_dir().join(format!("ac_direct_disc_test_{}", std::process::id()));
        let _ = fs::remove_dir_all(&tmp);
        fs::create_dir_all(&tmp).unwrap();
        let chd_path = tmp.join("DirectTest.chd");
        fs::write(&chd_path, &chd_bytes).unwrap();

        let mut dd = DirectDisc::open(&chd_path, false).unwrap();
        assert_eq!(dd.files().len(), 2);
        assert_eq!(dd.files()[0].path, "TEST.BIN");
        assert_eq!(dd.files()[0].mode, SectorMode::F1);
        assert_eq!(dd.files()[1].path, "AUDIO.XA");
        assert_eq!(dd.files()[1].mode, SectorMode::Xa);

        // Interleave reads across hunks 5 and 7 to exercise the LRU cache
        let mut body = [0u8; MODE2_XA_SIZE];
        for _ in 0..3 {
            dd.read_sector_body(20, false, &mut body).unwrap();
            assert!(body[..8].iter().all(|&b| b == 0));
            assert_eq!(&body[8..8 + MODE2_F1_SIZE], &f1_payload[..]);
            assert!(body[8 + MODE2_F1_SIZE..].iter().all(|&b| b == 0));

            dd.read_sector_body(28, true, &mut body).unwrap();
            assert_eq!(&body[..], &xa_payload[..]);
        }

        let _ = fs::remove_dir_all(&tmp);
    }

    #[test]
    fn resolve_bin_from_cue_handles_renamed_companion_bin() {
        let tmp = std::env::temp_dir().join(format!("ac_cue_fallback_test_{}", std::process::id()));
        let _ = fs::remove_dir_all(&tmp);
        fs::create_dir_all(&tmp).unwrap();

        let cue = tmp.join("Armored Core (PTBR).cue");
        let bin = tmp.join("Armored Core (PTBR).bin");
        let other = tmp.join("Other Game.bin");
        fs::write(
            &cue,
            "FILE \"Armored Core (USA).bin\" BINARY\r\n  TRACK 01 MODE2/2352\r\n    INDEX 01 00:00:00\r\n",
        )
        .unwrap();
        fs::write(&bin, b"ptbr").unwrap();
        fs::write(&other, b"other").unwrap();

        // Prefers <cue_stem>.bin when multiple .bin files exist.
        assert_eq!(resolve_bin_from_cue(&cue).unwrap(), bin);

        // Falls back to the sole .bin in directory even if stem differs.
        fs::remove_file(&bin).unwrap();
        assert_eq!(resolve_bin_from_cue(&cue).unwrap(), other);

        let _ = fs::remove_dir_all(&tmp);
    }
}
