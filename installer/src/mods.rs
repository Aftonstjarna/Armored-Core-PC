use std::collections::HashMap;
use std::fs;
use std::path::{Path, PathBuf};

use serde::{Deserialize, Serialize};

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum ModScope {
    Cosmetic,
    Gameplay,
}

impl ModScope {
    pub fn label(self) -> &'static str {
        match self {
            ModScope::Cosmetic => "Cosmetic",
            ModScope::Gameplay => "Gameplay",
        }
    }
}

#[derive(Debug, Clone, PartialEq, Eq)]
pub enum ModStatus {
    Ok,
    ErrJson(String),
    ErrVersion(String),
    ErrMissingDep(String),
    ErrConflict(String),
}

impl ModStatus {
    pub fn is_ok(&self) -> bool {
        matches!(self, ModStatus::Ok)
    }

    pub fn detail(&self) -> Option<&str> {
        match self {
            ModStatus::Ok => None,
            ModStatus::ErrJson(s)
            | ModStatus::ErrVersion(s)
            | ModStatus::ErrMissingDep(s)
            | ModStatus::ErrConflict(s) => Some(s.as_str()),
        }
    }
}

#[derive(Debug, Clone)]
pub struct ModEntry {
    pub id: String,
    pub name: String,
    pub version: String,
    pub author: String,
    pub description: String,
    pub dir: PathBuf,
    pub min_port_version: String,
    pub scope: ModScope,
    pub enabled: bool,
    pub active: bool,
    pub status: ModStatus,
    pub requires: Vec<String>,
    pub conflicts: Vec<String>,
    pub has_disc: bool,
    pub has_textures: bool,
    pub has_music: bool,
    pub has_cutscenes: bool,
    pub has_locale: bool,
    pub parse_error: Option<String>,
}

#[derive(Debug, Deserialize)]
struct RawModManifest {
    schema: Option<i64>,
    id: Option<String>,
    name: Option<String>,
    version: Option<String>,
    author: Option<String>,
    description: Option<String>,
    games: Option<Vec<String>>,
    min_port_version: Option<String>,
    scope: Option<String>,
    #[serde(default)]
    requires: Vec<String>,
    #[serde(default)]
    conflicts: Vec<String>,
    #[serde(default)]
    parts: Vec<String>,
    #[serde(default)]
    missions: Vec<String>,
}

#[derive(Debug, Serialize, Deserialize)]
struct LoadOrderFile {
    schema: i64,
    mods: Vec<LoadOrderItem>,
}

#[derive(Debug, Serialize, Deserialize)]
struct LoadOrderItem {
    id: String,
    enabled: bool,
}

pub fn valid_mod_id(id: &str) -> bool {
    !id.is_empty()
        && id.len() <= 63
        && id
            .bytes()
            .all(|b| b.is_ascii_lowercase() || b.is_ascii_digit() || matches!(b, b'.' | b'_' | b'-'))
}

fn parse_semver(s: &str) -> (i32, i32, i32) {
    let trimmed = s.trim().trim_start_matches(['v', 'V']);
    let mut parts = trimmed.split('.');
    let maj = parts.next().and_then(|p| p.parse::<i32>().ok()).unwrap_or(0);
    let min = parts.next().and_then(|p| p.parse::<i32>().ok()).unwrap_or(0);
    let pat = parts.next().and_then(|p| p.parse::<i32>().ok()).unwrap_or(0);
    (maj, min, pat)
}

pub fn compare_semver(a: &str, b: &str) -> std::cmp::Ordering {
    parse_semver(a).cmp(&parse_semver(b))
}

fn parse_mod_folder(dir: &Path, folder_name: &str, game_id: &str) -> Option<ModEntry> {
    let manifest_path = dir.join("mod.json");
    if !manifest_path.is_file() {
        return None;
    }

    let make_err = |id: String, name: String, msg: String| ModEntry {
        id,
        name,
        version: String::new(),
        author: String::new(),
        description: String::new(),
        dir: dir.to_path_buf(),
        min_port_version: String::new(),
        scope: ModScope::Cosmetic,
        enabled: false,
        active: false,
        status: ModStatus::ErrJson(msg.clone()),
        requires: Vec::new(),
        conflicts: Vec::new(),
        has_disc: false,
        has_textures: false,
        has_music: false,
        has_cutscenes: false,
        has_locale: false,
        parse_error: Some(msg),
    };

    let text = match fs::read_to_string(&manifest_path) {
        Ok(t) => t,
        Err(_) => {
            return Some(make_err(
                folder_name.to_string(),
                folder_name.to_string(),
                "Could not read mod.json.".to_string(),
            ));
        }
    };

    let raw: RawModManifest = match serde_json::from_str(&text) {
        Ok(r) => r,
        Err(_) => {
            return Some(make_err(
                folder_name.to_string(),
                folder_name.to_string(),
                "Invalid JSON in mod.json.".to_string(),
            ));
        }
    };

    let fallback_id = raw.id.clone().unwrap_or_else(|| folder_name.to_string());
    let fallback_name = raw.name.clone().unwrap_or_else(|| folder_name.to_string());

    let Some(ref games) = raw.games else {
        return Some(make_err(
            fallback_id,
            fallback_name,
            "Missing or empty 'games' list.".to_string(),
        ));
    };
    if games.is_empty() {
        return Some(make_err(
            fallback_id,
            fallback_name,
            "Missing or empty 'games' list.".to_string(),
        ));
    }
    if !games.iter().any(|g| g.eq_ignore_ascii_case(game_id)) {
        return None;
    }

    if raw.schema != Some(1) {
        return Some(make_err(
            fallback_id,
            fallback_name,
            "Unsupported mod.json schema.".to_string(),
        ));
    }

    let id = match raw.id {
        Some(ref s) if valid_mod_id(s) => s.clone(),
        _ => {
            return Some(make_err(
                folder_name.to_string(),
                fallback_name,
                "Invalid mod 'id'.".to_string(),
            ));
        }
    };

    let (Some(name), Some(version)) = (
        raw.name.filter(|s| !s.is_empty()),
        raw.version.filter(|s| !s.is_empty()),
    ) else {
        return Some(make_err(
            id.clone(),
            fallback_name,
            "Missing 'name' or 'version'.".to_string(),
        ));
    };

    let has_disc = dir.join("disc").is_dir();
    let has_textures = dir.join("textures").is_dir();
    let has_music = dir.join("music").is_dir();
    let has_cutscenes = dir.join("cutscenes").is_dir();
    let has_locale = dir.join("locale").is_dir();

    let mut scope = match raw.scope.as_deref() {
        Some(s) if s.eq_ignore_ascii_case("gameplay") => ModScope::Gameplay,
        _ => ModScope::Cosmetic,
    };
    if !raw.parts.is_empty() || !raw.missions.is_empty() || has_disc {
        scope = ModScope::Gameplay;
    }

    Some(ModEntry {
        id,
        name,
        version,
        author: raw.author.unwrap_or_default(),
        description: raw.description.unwrap_or_default(),
        dir: dir.to_path_buf(),
        min_port_version: raw.min_port_version.unwrap_or_default(),
        scope,
        enabled: false,
        active: false,
        status: ModStatus::Ok,
        requires: raw.requires,
        conflicts: raw.conflicts,
        has_disc,
        has_textures,
        has_music,
        has_cutscenes,
        has_locale,
        parse_error: None,
    })
}

pub struct ModManager {
    pub game_id: String,
    pub port_version: String,
    pub exe_mods_dir: Option<PathBuf>,
    pub data_mods_dir: Option<PathBuf>,
    pub order_path: PathBuf,
    pub mods: Vec<ModEntry>,
    pub dirty: bool,
}

impl ModManager {
    pub fn load(
        game_id: &str,
        port_version: &str,
        exe_dir: Option<&Path>,
        data_dir: Option<&Path>,
    ) -> Self {
        let exe_mods_dir = exe_dir.map(|d| d.join("mods"));
        let data_mods_dir = data_dir.map(|d| d.join("mods"));
        let order_root = data_mods_dir
            .clone()
            .or_else(|| exe_mods_dir.clone())
            .unwrap_or_else(|| PathBuf::from("mods"));
        let order_path = order_root.join("load_order.json");
        let mut mgr = Self {
            game_id: game_id.to_string(),
            port_version: port_version.to_string(),
            exe_mods_dir,
            data_mods_dir,
            order_path,
            mods: Vec::new(),
            dirty: false,
        };
        mgr.reload();
        mgr
    }

    pub fn display_mods_dir(&self) -> PathBuf {
        self.order_path
            .parent()
            .map(Path::to_path_buf)
            .unwrap_or_else(|| PathBuf::from("mods"))
    }

    fn scan_dir(dir: &Path, game_id: &str, out: &mut Vec<ModEntry>, index: &mut HashMap<String, usize>) {
        let Ok(entries) = fs::read_dir(dir) else {
            return;
        };
        for item in entries.flatten() {
            let path = item.path();
            if !path.is_dir() {
                continue;
            }
            let Some(name) = item.file_name().to_str().map(|s| s.to_string()) else {
                continue;
            };
            if name.starts_with('.') {
                continue;
            }
            if let Some(entry) = parse_mod_folder(&path, &name, game_id) {
                if let Some(&pos) = index.get(&entry.id) {
                    out[pos] = entry;
                } else {
                    index.insert(entry.id.clone(), out.len());
                    out.push(entry);
                }
            }
        }
    }

    pub fn reload(&mut self) {
        let mut discovered: Vec<ModEntry> = Vec::new();
        let mut index: HashMap<String, usize> = HashMap::new();

        if let Some(ref d) = self.exe_mods_dir {
            Self::scan_dir(d, &self.game_id, &mut discovered, &mut index);
        }
        if let Some(ref d) = self.data_mods_dir {
            if self.exe_mods_dir.as_ref() != Some(d) {
                Self::scan_dir(d, &self.game_id, &mut discovered, &mut index);
            }
        }

        let mut used = vec![false; discovered.len()];
        let mut ordered: Vec<ModEntry> = Vec::new();

        if let Ok(text) = fs::read_to_string(&self.order_path) {
            if let Ok(file) = serde_json::from_str::<LoadOrderFile>(&text) {
                for saved in file.mods {
                    if let Some((i, entry)) = discovered
                        .iter()
                        .enumerate()
                        .find(|(idx, m)| !used[*idx] && m.id == saved.id)
                    {
                        let mut m = entry.clone();
                        m.enabled = saved.enabled;
                        ordered.push(m);
                        used[i] = true;
                    }
                }
            }
        }

        let mut remaining: Vec<ModEntry> = discovered
            .into_iter()
            .enumerate()
            .filter_map(|(i, mut m)| {
                if used[i] {
                    None
                } else {
                    m.enabled = false; // Default OFF for newly discovered mods.
                    Some(m)
                }
            })
            .collect();
        remaining.sort_by(|a, b| a.id.cmp(&b.id));
        ordered.extend(remaining);

        self.mods = ordered;
        self.dirty = false;
        self.revalidate();
    }

    pub fn revalidate(&mut self) {
        let id_map: HashMap<String, usize> = self
            .mods
            .iter()
            .enumerate()
            .map(|(i, m)| (m.id.clone(), i))
            .collect();

        for m in &mut self.mods {
            m.active = false;
            if let Some(ref err) = m.parse_error {
                m.status = ModStatus::ErrJson(err.clone());
                continue;
            }
            m.status = ModStatus::Ok;
            if !m.min_port_version.is_empty() && !self.port_version.is_empty() {
                if compare_semver(&self.port_version, &m.min_port_version).is_lt() {
                    m.status = ModStatus::ErrVersion(format!(
                        "Requires port v{} or newer.",
                        m.min_port_version
                    ));
                }
            }
        }

        // Check conflicts among enabled mods.
        let mut conflicts_to_set: Vec<(usize, String)> = Vec::new();
        for i in 0..self.mods.len() {
            if !self.mods[i].enabled || !self.mods[i].status.is_ok() {
                continue;
            }
            for cid in &self.mods[i].conflicts {
                if let Some(&j) = id_map.get(cid) {
                    if self.mods[j].enabled {
                        conflicts_to_set.push((i, format!("Conflicts with {cid}.")));
                        let self_id = self.mods[i].id.clone();
                        conflicts_to_set.push((j, format!("Conflicts with {self_id}.")));
                        break;
                    }
                }
            }
        }
        for (idx, msg) in conflicts_to_set {
            if self.mods[idx].status.is_ok() {
                self.mods[idx].status = ModStatus::ErrConflict(msg);
            }
        }

        // Resolve dependencies iteratively to fixed point.
        loop {
            let mut changed = false;
            for i in 0..self.mods.len() {
                if !self.mods[i].enabled || !self.mods[i].status.is_ok() {
                    continue;
                }
                let missing = self.mods[i].requires.iter().find(|dep| match id_map.get(*dep) {
                    Some(&j) => !self.mods[j].enabled || !self.mods[j].status.is_ok(),
                    None => true,
                });
                if let Some(dep) = missing.cloned() {
                    self.mods[i].status = ModStatus::ErrMissingDep(format!("Requires {dep}."));
                    changed = true;
                }
            }
            if !changed {
                break;
            }
        }

        for m in &mut self.mods {
            m.active = m.enabled && m.status.is_ok();
        }
    }

    pub fn set_enabled(&mut self, idx: usize, enabled: bool) {
        if let Some(m) = self.mods.get_mut(idx) {
            if m.enabled != enabled {
                m.enabled = enabled;
                self.dirty = true;
                self.revalidate();
            }
        }
    }

    pub fn disable_all(&mut self) {
        let mut changed = false;
        for m in &mut self.mods {
            if m.enabled {
                m.enabled = false;
                changed = true;
            }
        }
        if changed {
            self.dirty = true;
            self.revalidate();
        }
    }

    pub fn move_mod(&mut self, idx: usize, delta: isize) -> usize {
        if idx >= self.mods.len() || delta == 0 {
            return idx;
        }
        let target = (idx as isize + delta)
            .clamp(0, self.mods.len().saturating_sub(1) as isize) as usize;
        if target == idx {
            return idx;
        }
        let entry = self.mods.remove(idx);
        self.mods.insert(target, entry);
        self.dirty = true;
        self.revalidate();
        target
    }

    pub fn has_gameplay_mods(&self) -> bool {
        self.mods
            .iter()
            .any(|m| m.active && m.scope == ModScope::Gameplay)
    }

    pub fn save_order(&mut self) -> Result<(), String> {
        if let Some(parent) = self.order_path.parent() {
            fs::create_dir_all(parent)
                .map_err(|e| format!("Failed to create mods folder: {e}"))?;
        }
        let payload = LoadOrderFile {
            schema: 1,
            mods: self
                .mods
                .iter()
                .map(|m| LoadOrderItem {
                    id: m.id.clone(),
                    enabled: m.enabled,
                })
                .collect(),
        };
        let mut json = serde_json::to_string_pretty(&payload)
            .map_err(|e| format!("Failed to serialize load_order.json: {e}"))?;
        json.push('\n');
        let tmp = self.order_path.with_extension("json.tmp");
        fs::write(&tmp, json).map_err(|e| format!("Failed to write temp load order: {e}"))?;
        let _ = fs::remove_file(&self.order_path);
        fs::rename(&tmp, &self.order_path)
            .map_err(|e| format!("Failed to save load_order.json: {e}"))?;
        self.dirty = false;
        Ok(())
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use std::time::{SystemTime, UNIX_EPOCH};

    fn make_temp_dir(tag: &str) -> PathBuf {
        let nanos = SystemTime::now()
            .duration_since(UNIX_EPOCH)
            .unwrap()
            .as_nanos();
        let dir = std::env::temp_dir().join(format!("ac_mod_rs_test_{tag}_{nanos}"));
        let _ = fs::remove_dir_all(&dir);
        fs::create_dir_all(&dir).unwrap();
        dir
    }

    fn write_mod(root: &Path, folder: &str, json: &str) -> PathBuf {
        let d = root.join("mods").join(folder);
        fs::create_dir_all(&d).unwrap();
        fs::write(d.join("mod.json"), json).unwrap();
        d
    }

    #[test]
    fn semver_ordering() {
        assert!(compare_semver("0.5.1", "0.5.1").is_eq());
        assert!(compare_semver("0.5.1", "0.5.2").is_lt());
        assert!(compare_semver("1.0.0", "0.9.9").is_gt());
        assert!(compare_semver("v0.5.1", "0.5.0").is_gt());
    }

    #[test]
    fn scan_filter_default_off_and_auto_promote() {
        let root = make_temp_dir("scan");
        let tex_dir = write_mod(
            &root,
            "b-tex",
            r#"{"schema":1,"id":"b-tex","name":"Tex Pack","version":"1.0.0","games":["ac1"],"scope":"cosmetic"}"#,
        );
        fs::create_dir_all(tex_dir.join("textures")).unwrap();
        let disc_dir = write_mod(
            &root,
            "a-disc",
            r#"{"schema":1,"id":"a-disc","name":"Disc Mod","version":"0.2.0","games":["ac1"],"scope":"cosmetic"}"#,
        );
        fs::create_dir_all(disc_dir.join("disc")).unwrap();
        write_mod(
            &root,
            "pp-only",
            r#"{"schema":1,"id":"pp-only","name":"PP Mod","version":"1.0.0","games":["acpp"]}"#,
        );

        let mgr = ModManager::load("ac1", "0.5.1", None, Some(&root));
        assert_eq!(mgr.mods.len(), 2);
        assert_eq!(mgr.mods[0].id, "a-disc");
        assert!(!mgr.mods[0].enabled);
        assert_eq!(mgr.mods[0].scope, ModScope::Gameplay);
        assert_eq!(mgr.mods[1].id, "b-tex");
        assert!(!mgr.mods[1].enabled);
        assert_eq!(mgr.mods[1].scope, ModScope::Cosmetic);
        let _ = fs::remove_dir_all(&root);
    }

    #[test]
    fn deps_conflicts_version_and_round_trip() {
        let root = make_temp_dir("rules");
        write_mod(
            &root,
            "base",
            r#"{"schema":1,"id":"base","name":"Base","version":"1.0.0","games":["ac1"]}"#,
        );
        write_mod(
            &root,
            "addon",
            r#"{"schema":1,"id":"addon","name":"Addon","version":"1.0.0","games":["ac1"],"requires":["base"],"conflicts":["rival"]}"#,
        );
        write_mod(
            &root,
            "rival",
            r#"{"schema":1,"id":"rival","name":"Rival","version":"1.0.0","games":["ac1"]}"#,
        );
        write_mod(
            &root,
            "future",
            r#"{"schema":1,"id":"future","name":"Future","version":"1.0.0","games":["ac1"],"min_port_version":"9.0.0"}"#,
        );

        let mut mgr = ModManager::load("ac1", "0.5.1", None, Some(&root));
        let addon_idx = mgr.mods.iter().position(|m| m.id == "addon").unwrap();
        mgr.set_enabled(addon_idx, true);
        assert!(matches!(mgr.mods[addon_idx].status, ModStatus::ErrMissingDep(_)));

        let base_idx = mgr.mods.iter().position(|m| m.id == "base").unwrap();
        mgr.set_enabled(base_idx, true);
        assert!(mgr.mods[addon_idx].active);

        let rival_idx = mgr.mods.iter().position(|m| m.id == "rival").unwrap();
        mgr.set_enabled(rival_idx, true);
        assert!(matches!(mgr.mods[addon_idx].status, ModStatus::ErrConflict(_)));
        mgr.set_enabled(rival_idx, false);

        let future_idx = mgr.mods.iter().position(|m| m.id == "future").unwrap();
        mgr.set_enabled(future_idx, true);
        assert!(matches!(mgr.mods[future_idx].status, ModStatus::ErrVersion(_)));

        mgr.move_mod(addon_idx, -1);
        let moved_id = mgr.mods[0].id.clone();
        mgr.save_order().unwrap();

        let mgr2 = ModManager::load("ac1", "0.5.1", None, Some(&root));
        assert_eq!(mgr2.mods[0].id, moved_id);
        let addon2 = mgr2.mods.iter().find(|m| m.id == "addon").unwrap();
        assert!(addon2.enabled && addon2.active);
        let _ = fs::remove_dir_all(&root);
    }
}
