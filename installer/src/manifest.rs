use std::collections::HashMap;
use std::fs;
use std::path::Path;

pub const ALL_BOOT_NAMES: &[&str] = &[
    "SCUS_941.82",
    "SLUS_013.23",
    "SLUS_006.70",
    "SLUS_010.30",
    "SLUS_010.81",
];

pub const VARIANT_IGNORE_HASH: &[&str] = &["SYSTEM.CNF", "GG/COM/CD.DAT"];

pub const MANIFEST_AC1: &str = include_str!("../../configs/ac1/manifest.txt");
pub const MANIFEST_PP: &str = include_str!("../../configs/pp/manifest.txt");
pub const MANIFEST_MOA: &str = include_str!("../../configs/moa/manifest.txt");

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum SectorMode {
    F1,
    Xa,
}

impl SectorMode {
    pub fn as_str(self) -> &'static str {
        match self {
            SectorMode::F1 => "f1",
            SectorMode::Xa => "xa",
        }
    }

    pub fn from_str(s: &str) -> Result<Self, String> {
        match s {
            "f1" => Ok(SectorMode::F1),
            "xa" => Ok(SectorMode::Xa),
            other => Err(format!("Unknown sector mode '{other}' in manifest")),
        }
    }
}

#[derive(Debug, Clone)]
pub struct DiscFile {
    pub path: String,
    pub lba: u32,
    pub size: u64,
    pub sectors: u32,
    pub mode: SectorMode,
    pub sha1: String,
}

#[derive(Debug, Clone, PartialEq, Eq)]
pub struct ManifestEntry {
    pub mode: SectorMode,
    pub size: u64,
    pub sha1: Option<String>,
    pub path_upper: String,
}

pub fn lookup_boot_hash(sha1: &str) -> Option<(&'static str, &'static str)> {
    match sha1 {
        "ee884a2cb3ce30bc13255142fecd5a2f02ba04ad" => Some(("ac1", "Armored Core (USA)")),
        "da86650bea31f93d22cab9e390e5260bbf0944cd" => {
            Some(("pp", "Armored Core: Project Phantasma (USA)"))
        }
        "a96ad7b9cd6b43cf2e17065ed18c5b68c19d6f2f" => {
            Some(("moa", "Armored Core: Master of Arena (USA)"))
        }
        _ => None,
    }
}

pub fn embedded_manifest(game: &str) -> Option<&'static str> {
    match game {
        "ac1" => Some(MANIFEST_AC1),
        "pp" => Some(MANIFEST_PP),
        "moa" => Some(MANIFEST_MOA),
        _ => None,
    }
}

pub fn is_boot_name(name: &str) -> bool {
    let upper = name.to_ascii_uppercase();
    ALL_BOOT_NAMES.iter().any(|&b| b == upper)
}

pub fn canonical_manifest_key(rel_path: &str) -> String {
    let upper = rel_path.to_ascii_uppercase();
    if !upper.contains('/') && ALL_BOOT_NAMES.iter().any(|&b| b == upper) {
        "@BOOT_EXE".to_string()
    } else {
        upper
    }
}

pub fn parse_manifest(text: &str) -> Result<Vec<ManifestEntry>, String> {
    let mut entries = Vec::new();
    for (idx, raw_line) in text.lines().enumerate() {
        let line = raw_line.trim();
        if line.is_empty() || line.starts_with('#') {
            continue;
        }
        let mut parts = line.splitn(4, char::is_whitespace);
        let mode_s = parts
            .next()
            .filter(|s| !s.is_empty())
            .ok_or_else(|| format!("Invalid manifest line {}", idx + 1))?;
        let rest = line[mode_s.len()..].trim_start();
        let mut parts = rest.splitn(2, char::is_whitespace);
        let size_s = parts
            .next()
            .ok_or_else(|| format!("Missing size on manifest line {}", idx + 1))?;
        let rest = parts
            .next()
            .map(str::trim_start)
            .ok_or_else(|| format!("Missing hash on manifest line {}", idx + 1))?;
        let mut parts = rest.splitn(2, char::is_whitespace);
        let digest_s = parts
            .next()
            .ok_or_else(|| format!("Missing hash on manifest line {}", idx + 1))?;
        let mpath = parts
            .next()
            .map(str::trim)
            .filter(|s| !s.is_empty())
            .ok_or_else(|| format!("Missing path on manifest line {}", idx + 1))?;

        let mode = SectorMode::from_str(mode_s)?;
        let size = size_s
            .parse::<u64>()
            .map_err(|e| format!("Invalid size '{size_s}' on manifest line {}: {e}", idx + 1))?;
        let sha1 = if digest_s == "*" {
            None
        } else {
            Some(digest_s.to_ascii_lowercase())
        };
        entries.push(ManifestEntry {
            mode,
            size,
            sha1,
            path_upper: mpath.to_ascii_uppercase(),
        });
    }
    Ok(entries)
}

pub fn verify_manifest(game: &str, files: &[DiscFile]) -> Result<(), String> {
    let text = embedded_manifest(game)
        .ok_or_else(|| format!("No embedded manifest available for game '{game}'"))?;
    let expected = parse_manifest(text)?;
    verify_manifest_entries(&expected, game, files)
}

pub fn verify_manifest_entries(
    expected: &[ManifestEntry],
    game: &str,
    files: &[DiscFile],
) -> Result<(), String> {
    let mut actual: HashMap<String, &DiscFile> = HashMap::with_capacity(files.len());
    for f in files {
        actual.insert(canonical_manifest_key(&f.path), f);
    }

    let mut errors = Vec::new();
    let mut sorted: Vec<&ManifestEntry> = expected.iter().collect();
    sorted.sort_by(|a, b| a.path_upper.cmp(&b.path_upper));

    for exp in sorted {
        let Some(got) = actual.get(&exp.path_upper) else {
            errors.push(format!("missing: {}", exp.path_upper));
            continue;
        };
        if got.mode != exp.mode {
            errors.push(format!(
                "mode mismatch on {}: got {}, want {}",
                exp.path_upper,
                got.mode.as_str(),
                exp.mode.as_str()
            ));
        }
        let Some(want_sha1) = &exp.sha1 else {
            continue;
        };
        if got.size != exp.size {
            errors.push(format!(
                "size mismatch on {}: got {}, want {}",
                exp.path_upper, got.size, exp.size
            ));
        }
        if got.sha1 != *want_sha1 {
            errors.push(format!(
                "SHA-1 mismatch on {}: got {}, want {}",
                exp.path_upper, got.sha1, want_sha1
            ));
        }
    }

    if !errors.is_empty() {
        let shown = errors
            .iter()
            .take(20)
            .cloned()
            .collect::<Vec<_>>()
            .join("\n  ");
        return Err(format!("Manifest verification failed ({game}):\n  {shown}"));
    }
    Ok(())
}

pub fn write_manifest(
    path: &Path,
    game: &str,
    boot_sha1: &str,
    files: &[DiscFile],
) -> Result<(), String> {
    if let Some(parent) = path.parent() {
        if !parent.as_os_str().is_empty() {
            fs::create_dir_all(parent)
                .map_err(|e| format!("Failed to create manifest dir {}: {e}", parent.display()))?;
        }
    }
    let mut lines = vec![
        format!("# Hash-only disc manifest for {game} (no game data)."),
        format!("# boot_sha1={boot_sha1}"),
        "# <mode> <size> <sha1> <path>".to_string(),
    ];
    for e in files {
        let upper = e.path.to_ascii_uppercase();
        let key = canonical_manifest_key(&e.path);
        if VARIANT_IGNORE_HASH.iter().any(|&ig| ig == upper) {
            lines.push(format!("{} {} * {}", e.mode.as_str(), e.size, e.path));
        } else {
            let disp = if key == "@BOOT_EXE" {
                "@BOOT_EXE"
            } else {
                e.path.as_str()
            };
            lines.push(format!(
                "{} {} {} {}",
                e.mode.as_str(),
                e.size,
                e.sha1,
                disp
            ));
        }
    }
    let mut body = lines.join("\n");
    body.push('\n');
    fs::write(path, body).map_err(|e| format!("Failed to write manifest {}: {e}", path.display()))
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn embedded_manifests_parse_cleanly() {
        let ac1 = parse_manifest(MANIFEST_AC1).unwrap();
        let pp = parse_manifest(MANIFEST_PP).unwrap();
        let moa = parse_manifest(MANIFEST_MOA).unwrap();
        assert_eq!(ac1.len(), 124);
        assert_eq!(pp.len(), 120);
        assert_eq!(moa.len(), 125);
        assert!(ac1.iter().any(|e| e.path_upper == "@BOOT_EXE"));
        assert!(ac1
            .iter()
            .any(|e| e.path_upper == "SYSTEM.CNF" && e.sha1.is_none()));
        assert!(ac1
            .iter()
            .any(|e| e.path_upper == "GG/BGM/BGM00.XA" && e.mode == SectorMode::Xa));
    }

    #[test]
    fn canonical_key_maps_boot_exe() {
        assert_eq!(canonical_manifest_key("SLUS_013.23"), "@BOOT_EXE");
        assert_eq!(canonical_manifest_key("scus_941.82"), "@BOOT_EXE");
        assert_eq!(canonical_manifest_key("gg/com/fdat.t"), "GG/COM/FDAT.T");
    }
}
