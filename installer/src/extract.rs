use std::env;
use std::fs::{self, File};
use std::io::{BufWriter, Write};
use std::path::{Path, PathBuf};

use sha1::{Digest, Sha1};

use crate::disc::{IsoDisc, MODE2_F1_SIZE, MODE2_XA_SIZE};
use crate::manifest::{is_boot_name, lookup_boot_hash, verify_manifest, write_manifest, DiscFile, SectorMode};

#[derive(Debug, Clone)]
pub struct DiscSummary {
    pub game: String,
    pub game_title: String,
    pub boot_name: String,
    pub boot_sha1: String,
    pub file_count: usize,
    pub total_bytes: u64,
}

#[derive(Debug, Clone)]
pub struct ProgressEvent {
    pub fraction: f32,
    pub message: String,
}

#[derive(Debug, Clone)]
pub struct ExtractOptions {
    pub input: PathBuf,
    pub out_dir: Option<PathBuf>,
    pub forced_game: Option<String>,
    pub verify_only: bool,
    pub write_manifest: Option<PathBuf>,
}

#[derive(Debug, Clone)]
pub struct ExtractResult {
    pub summary: DiscSummary,
    pub out_dir: Option<PathBuf>,
    pub fdat_count: usize,
}

pub fn sha1_hex(bytes: &[u8]) -> String {
    let digest = Sha1::digest(bytes);
    hex_lower(&digest)
}

fn hex_lower(bytes: &[u8]) -> String {
    const HEX: &[u8; 16] = b"0123456789abcdef";
    let mut s = String::with_capacity(bytes.len() * 2);
    for &b in bytes {
        s.push(HEX[(b >> 4) as usize] as char);
        s.push(HEX[(b & 0x0F) as usize] as char);
    }
    s
}

pub fn default_out_dir(game: &str) -> PathBuf {
    if let Ok(cwd) = env::current_dir() {
        if cwd.join("CMakeLists.txt").is_file() && cwd.join("configs").is_dir() {
            return cwd.join("assets").join(game);
        }
    }
    if let Ok(exe) = env::current_exe() {
        if let Some(dir) = exe.parent() {
            return dir.join("assets").join(game);
        }
    }
    PathBuf::from("assets").join(game)
}

pub(crate) fn sorted_disc_candidates(dir: &Path) -> Vec<PathBuf> {
    let Ok(entries) = fs::read_dir(dir) else {
        return Vec::new();
    };
    let mut cands: Vec<(u8, String, PathBuf)> = Vec::new();
    for entry in entries.flatten() {
        let path = entry.path();
        let Ok(meta) = entry.metadata() else {
            continue;
        };
        if !meta.is_file() {
            continue;
        }
        let Some(ext) = path.extension().and_then(|s| s.to_str()) else {
            continue;
        };
        let priority = match ext.to_ascii_lowercase().as_str() {
            "chd" => 0,
            "cue" => 1,
            "bin" => 2,
            "img" => 3,
            "iso" => 4,
            _ => continue,
        };
        if priority != 1 && meta.len() < 65536 {
            continue;
        }
        let name_lower = path
            .file_name()
            .and_then(|s| s.to_str())
            .map(|s| s.to_ascii_lowercase())
            .unwrap_or_default();
        cands.push((priority, name_lower, path));
    }
    cands.sort_by(|a, b| a.0.cmp(&b.0).then_with(|| a.1.cmp(&b.1)));
    cands.into_iter().map(|(_, _, p)| p).collect()
}

pub fn find_disc_in_dir(dir: &Path) -> Option<(PathBuf, DiscSummary)> {
    let mut fallback: Option<(PathBuf, DiscSummary)> = None;
    for path in sorted_disc_candidates(dir) {
        if let Ok(summary) = inspect_disc(&path) {
            if summary.game == "ac1" {
                return Some((path, summary));
            }
            if fallback.is_none() {
                fallback = Some((path, summary));
            }
        }
    }
    fallback
}

fn detect_game(
    iso: &mut IsoDisc,
    files: &[DiscFile],
    forced_game: Option<&str>,
) -> Result<(String, String, String, String), String> {
    let mut root_candidates: Vec<&DiscFile> = files
        .iter()
        .filter(|f| !f.path.contains('/') && is_boot_name(&f.path))
        .collect();
    root_candidates.sort_by(|a, b| a.path.to_ascii_uppercase().cmp(&b.path.to_ascii_uppercase()));

    for entry in root_candidates {
        let boot_bytes = iso.read_file_f1(entry.lba, entry.size)?;
        let digest = sha1_hex(&boot_bytes);
        if let Some((game, title)) = lookup_boot_hash(&digest) {
            if let Some(forced) = forced_game {
                if forced != game {
                    return Err(format!(
                        "Disc detected as '{game}' ({} SHA-1 {digest}), which does not match --game {forced}.",
                        entry.path
                    ));
                }
            }
            return Ok((
                game.to_string(),
                title.to_string(),
                entry.path.clone(),
                digest,
            ));
        }
        return Err(format!(
            "Unrecognized or patched boot executable: {} (SHA-1 {digest}).\nOnly clean retail USA dumps are supported.",
            entry.path
        ));
    }

    Err("No supported Armored Core USA boot executable found on disc.".to_string())
}

pub fn inspect_disc(input: &Path) -> Result<DiscSummary, String> {
    let mut iso = IsoDisc::open(input)?;
    let files = iso.list_files()?;
    let (game, game_title, boot_name, boot_sha1) = detect_game(&mut iso, &files, None)?;
    let total_bytes = files.iter().map(file_payload_bytes).sum();
    Ok(DiscSummary {
        game,
        game_title,
        boot_name,
        boot_sha1,
        file_count: files.len(),
        total_bytes,
    })
}

fn file_payload_bytes(f: &DiscFile) -> u64 {
    match f.mode {
        SectorMode::Xa => (f.sectors as u64) * (MODE2_XA_SIZE as u64),
        SectorMode::F1 => f.size,
    }
}

pub fn unpack_fdat(fdat_path: &Path, out_dir: &Path) -> Result<usize, String> {
    let data = fs::read(fdat_path)
        .map_err(|e| format!("Failed to read {}: {e}", fdat_path.display()))?;
    if data.len() < 4 {
        return Ok(0);
    }
    let count = u16::from_le_bytes([data[0], data[1]]) as usize;
    let table_end = 2 + (count + 1) * 2;
    if data.len() < table_end {
        return Err(format!("Truncated FDAT table in {}", fdat_path.display()));
    }
    fs::create_dir_all(out_dir)
        .map_err(|e| format!("Failed to create {}: {e}", out_dir.display()))?;
    let mut written = 0usize;
    for i in 0..count {
        let a_sec = u16::from_le_bytes([data[2 + i * 2], data[3 + i * 2]]) as usize;
        let b_sec = u16::from_le_bytes([data[4 + i * 2], data[5 + i * 2]]) as usize;
        let a = a_sec * MODE2_F1_SIZE;
        let b = b_sec * MODE2_F1_SIZE;
        if b <= a || b > data.len() {
            continue;
        }
        let dst = out_dir.join(format!("FDAT_{i:03}.BIN"));
        fs::write(&dst, &data[a..b])
            .map_err(|e| format!("Failed to write {}: {e}", dst.display()))?;
        written += 1;
    }
    Ok(written)
}

pub fn write_disc_index(
    path: &Path,
    game: &str,
    boot_name: &str,
    boot_sha1: &str,
    files: &[DiscFile],
) -> Result<(), String> {
    let mut lines = Vec::with_capacity(files.len() + 3);
    lines.push(format!("# game={game}"));
    lines.push(format!("# boot={boot_name} {boot_sha1}"));
    lines.push("# <lba> <sectors> <size> <f1|xa> <sha1> <path>".to_string());
    for e in files {
        lines.push(format!(
            "{} {} {} {} {} {}",
            e.lba,
            e.sectors,
            e.size,
            e.mode.as_str(),
            e.sha1,
            e.path
        ));
    }
    let mut body = lines.join("\n");
    body.push('\n');
    fs::write(path, body).map_err(|e| format!("Failed to write {}: {e}", path.display()))
}

fn process_file(
    iso: &mut IsoDisc,
    entry: &mut DiscFile,
    mut writer: Option<&mut BufWriter<File>>,
    bytes_done: &mut u64,
    total_bytes: u64,
    max_frac: f32,
    on_progress: &mut dyn FnMut(ProgressEvent),
) -> Result<(), String> {
    let mut hasher = Sha1::new();
    let mut last_report = *bytes_done;
    let report_step = (total_bytes / 200).max(512 * 1024);

    match entry.mode {
        SectorMode::Xa => {
            let mut sec = [0u8; MODE2_XA_SIZE];
            for i in 0..entry.sectors {
                iso.read_xa_sector(entry.lba + i, &mut sec)?;
                hasher.update(sec);
                if let Some(w) = writer.as_deref_mut() {
                    w.write_all(&sec)
                        .map_err(|e| format!("Write error on {}: {e}", entry.path))?;
                }
                *bytes_done += MODE2_XA_SIZE as u64;
                if *bytes_done - last_report >= report_step {
                    last_report = *bytes_done;
                    let frac = if total_bytes > 0 {
                        ((*bytes_done as f64 / total_bytes as f64) as f32).clamp(0.0, 1.0)
                            * max_frac
                    } else {
                        max_frac
                    };
                    on_progress(ProgressEvent {
                        fraction: frac,
                        message: entry.path.clone(),
                    });
                }
            }
        }
        SectorMode::F1 => {
            let mut sec = [0u8; MODE2_F1_SIZE];
            let mut remaining = entry.size as usize;
            for i in 0..entry.sectors {
                iso.read_f1_sector(entry.lba + i, &mut sec)?;
                let take = remaining.min(MODE2_F1_SIZE);
                let chunk = &sec[..take];
                hasher.update(chunk);
                if let Some(w) = writer.as_deref_mut() {
                    w.write_all(chunk)
                        .map_err(|e| format!("Write error on {}: {e}", entry.path))?;
                }
                remaining -= take;
                *bytes_done += take as u64;
                if *bytes_done - last_report >= report_step {
                    last_report = *bytes_done;
                    let frac = if total_bytes > 0 {
                        ((*bytes_done as f64 / total_bytes as f64) as f32).clamp(0.0, 1.0)
                            * max_frac
                    } else {
                        max_frac
                    };
                    on_progress(ProgressEvent {
                        fraction: frac,
                        message: entry.path.clone(),
                    });
                }
            }
        }
    }

    if let Some(w) = writer {
        w.flush()
            .map_err(|e| format!("Flush error on {}: {e}", entry.path))?;
    }
    entry.sha1 = hex_lower(&hasher.finalize());
    Ok(())
}

pub fn run_extract(
    opts: &ExtractOptions,
    on_progress: &mut dyn FnMut(ProgressEvent),
) -> Result<ExtractResult, String> {
    let mut iso = IsoDisc::open(&opts.input)?;
    let mut files = iso.list_files()?;
    let (game, game_title, boot_name, boot_sha1) =
        detect_game(&mut iso, &files, opts.forced_game.as_deref())?;
    let total_bytes: u64 = files.iter().map(file_payload_bytes).sum();
    let summary = DiscSummary {
        game: game.clone(),
        game_title,
        boot_name: boot_name.clone(),
        boot_sha1: boot_sha1.clone(),
        file_count: files.len(),
        total_bytes,
    };

    on_progress(ProgressEvent {
        fraction: 0.0,
        message: format!("Detected {} ({})", summary.game_title, summary.boot_name),
    });

    let writing_files = !opts.verify_only && opts.write_manifest.is_none();
    if !writing_files {
        let mut bytes_done = 0u64;
        for entry in &mut files {
            on_progress(ProgressEvent {
                fraction: if total_bytes > 0 {
                    (bytes_done as f64 / total_bytes as f64) as f32
                } else {
                    0.0
                },
                message: format!("Verifying {}", entry.path),
            });
            process_file(
                &mut iso,
                entry,
                None,
                &mut bytes_done,
                total_bytes,
                1.0,
                on_progress,
            )?;
        }
        if let Some(mp) = &opts.write_manifest {
            write_manifest(mp, &game, &boot_sha1, &files)?;
        } else {
            verify_manifest(&game, &files)?;
        }
        on_progress(ProgressEvent {
            fraction: 1.0,
            message: "Verification complete.".to_string(),
        });
        return Ok(ExtractResult {
            summary,
            out_dir: None,
            fdat_count: 0,
        });
    }

    let out_dir = opts
        .out_dir
        .clone()
        .unwrap_or_else(|| default_out_dir(&game));
    let disc_dir = out_dir.join("disc");
    let created_out = !out_dir.exists();
    let created_disc = !disc_dir.exists();
    fs::create_dir_all(&disc_dir)
        .map_err(|e| format!("Failed to create {}: {e}", disc_dir.display()))?;

    let mut bytes_done = 0u64;
    let extract_res: Result<(), String> = (|| {
        for entry in &mut files {
            let dst = disc_dir.join(&entry.path);
            if let Some(parent) = dst.parent() {
                fs::create_dir_all(parent)
                    .map_err(|e| format!("Failed to create {}: {e}", parent.display()))?;
            }
            let file = File::create(&dst)
                .map_err(|e| format!("Failed to create {}: {e}", dst.display()))?;
            let mut bw = BufWriter::new(file);
            on_progress(ProgressEvent {
                fraction: if total_bytes > 0 {
                    (bytes_done as f64 / total_bytes as f64) as f32 * 0.92
                } else {
                    0.0
                },
                message: format!("Extracting {}", entry.path),
            });
            process_file(
                &mut iso,
                entry,
                Some(&mut bw),
                &mut bytes_done,
                total_bytes,
                0.92,
                on_progress,
            )?;
        }
        verify_manifest(&game, &files)?;
        Ok(())
    })();

    if let Err(err) = extract_res {
        if created_out {
            let _ = fs::remove_dir_all(&out_dir);
        } else if created_disc {
            let _ = fs::remove_dir_all(&disc_dir);
        }
        return Err(err);
    }

    let mut fdat_count = 0usize;
    let fdat_path = disc_dir.join("GG").join("COM").join("FDAT.T");
    if fdat_path.is_file() {
        on_progress(ProgressEvent {
            fraction: 0.93,
            message: "Unpacking GG/COM/FDAT.T...".to_string(),
        });
        fdat_count = unpack_fdat(&fdat_path, &out_dir.join("fdat"))?;
    }

    on_progress(ProgressEvent {
        fraction: 0.98,
        message: "Writing disc_index.txt...".to_string(),
    });
    let index_path = out_dir.join("disc_index.txt");
    write_disc_index(&index_path, &game, &boot_name, &boot_sha1, &files)?;

    on_progress(ProgressEvent {
        fraction: 1.0,
        message: "Extraction complete.".to_string(),
    });

    Ok(ExtractResult {
        summary,
        out_dir: Some(out_dir),
        fdat_count,
    })
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::disc::SECTOR_RAW;
    use std::time::{SystemTime, UNIX_EPOCH};

    fn make_raw_sector(data: &[u8]) -> [u8; SECTOR_RAW] {
        let mut s = [0u8; SECTOR_RAW];
        s[0..12].copy_from_slice(&[
            0x00, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0x00,
        ]);
        s[15] = 2; // Mode 2
        let copy = data.len().min(MODE2_F1_SIZE);
        s[24..24 + copy].copy_from_slice(&data[..copy]);
        s
    }

    fn write_dir_record(buf: &mut Vec<u8>, lba: u32, size: u32, flags: u8, name: &[u8]) {
        let mut rec_len = 33 + name.len();
        if rec_len % 2 == 1 {
            rec_len += 1;
        }
        let mut rec = vec![0u8; rec_len];
        rec[0] = rec_len as u8;
        rec[2..6].copy_from_slice(&lba.to_le_bytes());
        rec[10..14].copy_from_slice(&size.to_le_bytes());
        rec[25] = flags;
        rec[32] = name.len() as u8;
        rec[33..33 + name.len()].copy_from_slice(name);
        buf.extend_from_slice(&rec);
    }

    fn make_synthetic_fdat(a: &[u8], b: &[u8]) -> Vec<u8> {
        let mut out = vec![0u8; 2048];
        out[0..2].copy_from_slice(&2u16.to_le_bytes());
        out[2..4].copy_from_slice(&1u16.to_le_bytes());
        out[4..6].copy_from_slice(&2u16.to_le_bytes());
        out[6..8].copy_from_slice(&3u16.to_le_bytes());
        let mut s1 = vec![0u8; 2048];
        s1[..a.len()].copy_from_slice(a);
        let mut s2 = vec![0u8; 2048];
        s2[..b.len()].copy_from_slice(b);
        out.extend_from_slice(&s1);
        out.extend_from_slice(&s2);
        out
    }

    #[test]
    fn synthetic_mode2_iso_extract_and_unpack() {
        let stamp = SystemTime::now()
            .duration_since(UNIX_EPOCH)
            .unwrap()
            .as_nanos();
        let tmp = env::temp_dir().join(format!("ac_inst_test_{stamp}"));
        fs::create_dir_all(&tmp).unwrap();

        let total_secs = 32usize;
        let mut sectors: Vec<[u8; SECTOR_RAW]> = vec![[0u8; SECTOR_RAW]; total_secs];

        // LBA 16: PVD pointing to root dir at LBA 18
        let mut pvd = vec![0u8; MODE2_F1_SIZE];
        pvd[0] = 1;
        pvd[1..6].copy_from_slice(b"CD001");
        pvd[156 + 2..156 + 6].copy_from_slice(&18u32.to_le_bytes());
        pvd[156 + 10..156 + 14].copy_from_slice(&2048u32.to_le_bytes());
        sectors[16] = make_raw_sector(&pvd);

        // LBA 21: TEST.BIN (f1)
        let f1_payload = b"hello armored core f1 payload";
        sectors[21] = make_raw_sector(f1_payload);

        // LBA 22: CLIP.XA (xa, 2336 bytes starting at offset 16)
        let mut xa_payload = [0u8; MODE2_XA_SIZE];
        for (i, b) in xa_payload.iter_mut().enumerate() {
            *b = (i as u8).wrapping_mul(37).wrapping_add(5);
        }
        sectors[22][16..16 + MODE2_XA_SIZE].copy_from_slice(&xa_payload);

        // LBA 23..25: GG/COM/FDAT.T (3 sectors = 1 header + 2 entries)
        let fdat = make_synthetic_fdat(b"entry-zero", b"entry-one");
        for i in 0..3 {
            sectors[23 + i] = make_raw_sector(&fdat[i * 2048..(i + 1) * 2048]);
        }

        // LBA 18: root dir (TEST.BIN, CLIP.XA, GG/)
        let mut root_dir = Vec::new();
        write_dir_record(&mut root_dir, 18, 2048, 0x02, &[0]);
        write_dir_record(&mut root_dir, 18, 2048, 0x02, &[1]);
        write_dir_record(
            &mut root_dir,
            21,
            f1_payload.len() as u32,
            0x00,
            b"TEST.BIN;1",
        );
        write_dir_record(&mut root_dir, 22, 2048, 0x00, b"CLIP.XA;1");
        write_dir_record(&mut root_dir, 19, 2048, 0x02, b"GG");
        sectors[18] = make_raw_sector(&root_dir);

        // LBA 19: GG dir (COM/)
        let mut gg_dir = Vec::new();
        write_dir_record(&mut gg_dir, 19, 2048, 0x02, &[0]);
        write_dir_record(&mut gg_dir, 18, 2048, 0x02, &[1]);
        write_dir_record(&mut gg_dir, 20, 2048, 0x02, b"COM");
        sectors[19] = make_raw_sector(&gg_dir);

        // LBA 20: COM dir (FDAT.T)
        let mut com_dir = Vec::new();
        write_dir_record(&mut com_dir, 20, 2048, 0x02, &[0]);
        write_dir_record(&mut com_dir, 19, 2048, 0x02, &[1]);
        write_dir_record(&mut com_dir, 23, fdat.len() as u32, 0x00, b"FDAT.T;1");
        sectors[20] = make_raw_sector(&com_dir);

        let bin_path = tmp.join("synth.bin");
        let cue_path = tmp.join("synth.cue");
        let mut bin_bytes = Vec::with_capacity(total_secs * SECTOR_RAW);
        for s in &sectors {
            bin_bytes.extend_from_slice(s);
        }
        fs::write(&bin_path, &bin_bytes).unwrap();
        fs::write(
            &cue_path,
            "FILE \"synth.bin\" BINARY\n  TRACK 01 MODE2/2352\n    INDEX 01 00:00:00\n",
        )
        .unwrap();

        let mut iso = IsoDisc::open(&cue_path).unwrap();
        let mut files = iso.list_files().unwrap();
        assert_eq!(files.len(), 3);
        assert_eq!(files[0].path, "TEST.BIN");
        assert_eq!(files[0].mode, SectorMode::F1);
        assert_eq!(files[1].path, "CLIP.XA");
        assert_eq!(files[1].mode, SectorMode::Xa);
        assert_eq!(files[2].path, "GG/COM/FDAT.T");

        let out_dir = tmp.join("out");
        let disc_dir = out_dir.join("disc");
        let mut bytes_done = 0u64;
        for f in &mut files {
            let dst = disc_dir.join(&f.path);
            fs::create_dir_all(dst.parent().unwrap()).unwrap();
            let mut bw = BufWriter::new(File::create(&dst).unwrap());
            process_file(
                &mut iso,
                f,
                Some(&mut bw),
                &mut bytes_done,
                10000,
                1.0,
                &mut |_| {},
            )
            .unwrap();
        }

        assert_eq!(fs::read(disc_dir.join("TEST.BIN")).unwrap(), f1_payload);
        assert_eq!(fs::read(disc_dir.join("CLIP.XA")).unwrap(), xa_payload);
        assert_eq!(files[0].sha1, sha1_hex(f1_payload));
        assert_eq!(files[1].sha1, sha1_hex(&xa_payload));

        let n_fdat = unpack_fdat(&disc_dir.join("GG/COM/FDAT.T"), &out_dir.join("fdat")).unwrap();
        assert_eq!(n_fdat, 2);
        assert_eq!(
            &fs::read(out_dir.join("fdat/FDAT_000.BIN")).unwrap()[..10],
            b"entry-zero"
        );
        assert_eq!(
            &fs::read(out_dir.join("fdat/FDAT_001.BIN")).unwrap()[..9],
            b"entry-one"
        );

        let idx_path = out_dir.join("disc_index.txt");
        write_disc_index(&idx_path, "ac1", "SLUS_013.23", "deadbeef", &files).unwrap();
        let idx = fs::read_to_string(&idx_path).unwrap();
        assert!(idx.contains("# game=ac1\n"));
        assert!(idx.contains("# boot=SLUS_013.23 deadbeef\n"));
        assert!(idx.contains("21 1 29 f1 "));
        assert!(idx.contains("22 1 2048 xa "));
        assert!(idx.contains("GG/COM/FDAT.T\n"));

        let _ = fs::remove_dir_all(&tmp);
    }

    #[test]
    fn sorted_candidates_priority_and_filter() {
        let tmp = std::env::temp_dir().join(format!("ac_find_disc_test_{}", std::process::id()));
        let _ = fs::remove_dir_all(&tmp);
        fs::create_dir_all(&tmp).unwrap();

        let big = vec![0u8; 70_000];
        fs::write(tmp.join("tiny_helper.bin"), b"small").unwrap();
        fs::write(tmp.join("settings.ini"), b"scale=1").unwrap();
        fs::write(tmp.join("README.md"), b"readme").unwrap();
        fs::write(tmp.join("ac1"), &big).unwrap();
        fs::write(tmp.join("e_game.iso"), &big).unwrap();
        fs::write(tmp.join("d_game.img"), &big).unwrap();
        fs::write(tmp.join("c_game.bin"), &big).unwrap();
        fs::write(tmp.join("b_game.cue"), b"FILE \"c_game.bin\" BINARY\n").unwrap();
        fs::write(tmp.join("a_game.chd"), &big).unwrap();

        let names: Vec<String> = sorted_disc_candidates(&tmp)
            .into_iter()
            .map(|p| p.file_name().unwrap().to_string_lossy().to_string())
            .collect();
        assert_eq!(
            names,
            vec!["a_game.chd", "b_game.cue", "c_game.bin", "d_game.img", "e_game.iso"]
        );

        assert!(find_disc_in_dir(&tmp).is_none());
        let _ = fs::remove_dir_all(&tmp);
    }
}
