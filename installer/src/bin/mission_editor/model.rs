use std::fs;
use std::path::{Path, PathBuf};

use serde::{Deserialize, Serialize};

fn default_schema() -> u32 {
    1
}
fn default_true() -> bool {
    true
}
fn default_client() -> String {
    "Independent".to_string()
}
fn default_obj_type() -> String {
    "eliminate_targets".to_string()
}
fn default_unlock_type() -> String {
    "always".to_string()
}

#[derive(Debug, Clone, Serialize, Deserialize, PartialEq)]
pub struct SpawnPose {
    pub x: i32,
    pub y: i32,
    pub z: i32,
    pub yaw: i32,
}

impl Default for SpawnPose {
    fn default() -> Self {
        Self { x: 0, y: 0, z: 0, yaw: 0 }
    }
}

#[derive(Debug, Clone, Serialize, Deserialize, PartialEq)]
pub struct GoalBox {
    pub min: [i32; 3],
    pub max: [i32; 3],
}

#[derive(Debug, Clone, Serialize, Deserialize, PartialEq)]
pub struct ObjectiveDoc {
    #[serde(rename = "type", default = "default_obj_type")]
    pub obj_type: String,
    #[serde(skip_serializing_if = "Option::is_none")]
    pub time_limit_sec: Option<i32>,
    #[serde(skip_serializing_if = "Option::is_none")]
    pub require_targets_cleared: Option<bool>,
    #[serde(skip_serializing_if = "Option::is_none")]
    pub goal_box: Option<GoalBox>,
}

impl Default for ObjectiveDoc {
    fn default() -> Self {
        Self {
            obj_type: default_obj_type(),
            time_limit_sec: None,
            require_targets_cleared: None,
            goal_box: None,
        }
    }
}

#[derive(Debug, Clone, Serialize, Deserialize, PartialEq)]
pub struct UnlockRule {
    #[serde(rename = "type", default = "default_unlock_type")]
    pub unlock_type: String,
    #[serde(skip_serializing_if = "Option::is_none")]
    pub mission: Option<i32>,
    #[serde(skip_serializing_if = "Option::is_none")]
    pub mission_key: Option<String>,
    #[serde(skip_serializing_if = "Option::is_none")]
    pub sorties: Option<i32>,
}

impl Default for UnlockRule {
    fn default() -> Self {
        Self {
            unlock_type: default_unlock_type(),
            mission: None,
            mission_key: None,
            sorties: None,
        }
    }
}

#[derive(Debug, Clone, Serialize, Deserialize, PartialEq)]
pub struct RewardMail {
    pub id: String,
    #[serde(default)]
    pub subject: String,
    #[serde(default)]
    pub header: String,
    #[serde(default)]
    pub body: String,
}

#[derive(Debug, Clone, Serialize, Deserialize, PartialEq)]
pub struct CustomSpawn {
    pub x: i32,
    pub y: i32,
    pub z: i32,
    pub yaw: i32,
    #[serde(default = "default_true")]
    pub target: bool,
    #[serde(default = "default_true")]
    pub always_active: bool,
    #[serde(skip_serializing_if = "Option::is_none")]
    pub slot: Option<i32>,
    #[serde(skip_serializing_if = "Option::is_none")]
    pub template_slot: Option<i32>,
    #[serde(skip_serializing_if = "Option::is_none")]
    pub def: Option<i32>,
    #[serde(skip_serializing_if = "Option::is_none")]
    pub hp: Option<i32>,
    #[serde(skip_serializing_if = "Option::is_none")]
    pub bounty: Option<i32>,
}

#[derive(Debug, Clone, Serialize, Deserialize, PartialEq)]
pub struct SpawnOverride {
    pub slot: i32,
    #[serde(skip_serializing_if = "Option::is_none")]
    pub disabled: Option<bool>,
    #[serde(skip_serializing_if = "Option::is_none")]
    pub hp: Option<i32>,
    #[serde(skip_serializing_if = "Option::is_none")]
    pub hp_scale: Option<f64>,
    #[serde(skip_serializing_if = "Option::is_none")]
    pub bounty: Option<i32>,
    #[serde(skip_serializing_if = "Option::is_none")]
    pub x: Option<i32>,
    #[serde(skip_serializing_if = "Option::is_none")]
    pub y: Option<i32>,
    #[serde(skip_serializing_if = "Option::is_none")]
    pub z: Option<i32>,
    #[serde(skip_serializing_if = "Option::is_none")]
    pub yaw: Option<i32>,
    #[serde(skip_serializing_if = "Option::is_none")]
    pub target: Option<bool>,
}

impl SpawnOverride {
    pub fn is_empty(&self) -> bool {
        self.disabled.is_none()
            && self.hp.is_none()
            && self.hp_scale.is_none()
            && self.bounty.is_none()
            && self.x.is_none()
            && self.y.is_none()
            && self.z.is_none()
            && self.yaw.is_none()
            && self.target.is_none()
    }
}

#[derive(Debug, Clone, Serialize, Deserialize, PartialEq)]
pub struct MissionDoc {
    #[serde(default = "default_schema")]
    pub schema: u32,
    pub id: String,
    pub title: String,
    #[serde(default = "default_client")]
    pub client: String,
    pub base_mission: u8,
    #[serde(skip_serializing_if = "Option::is_none")]
    pub music: Option<i32>,
    #[serde(default)]
    pub advance: i32,
    #[serde(default)]
    pub reward: i32,
    #[serde(default)]
    pub rank_points: i32,
    #[serde(default = "default_true")]
    pub repeatable: bool,
    #[serde(default)]
    pub clear_vanilla_spawns: bool,
    #[serde(default = "default_true")]
    pub skip_intro_carrier: bool,
    #[serde(default)]
    pub unlock: UnlockRule,
    #[serde(default, skip_serializing_if = "Vec::is_empty")]
    pub briefing: Vec<String>,
    #[serde(skip_serializing_if = "Option::is_none")]
    pub player_spawn: Option<SpawnPose>,
    #[serde(default)]
    pub objective: ObjectiveDoc,
    #[serde(default, skip_serializing_if = "Vec::is_empty")]
    pub overrides: Vec<SpawnOverride>,
    #[serde(default, skip_serializing_if = "Vec::is_empty")]
    pub spawns: Vec<CustomSpawn>,
    #[serde(skip_serializing_if = "Option::is_none")]
    pub reward_part: Option<String>,
    #[serde(skip_serializing_if = "Option::is_none")]
    pub reward_mail: Option<RewardMail>,
    #[serde(skip_serializing_if = "Option::is_none")]
    pub custom_stage: Option<String>,
}

#[derive(Debug, Clone)]
pub struct ModMeta {
    pub mod_id: String,
    pub mod_name: String,
    pub mod_author: String,
    pub mod_description: String,
    pub overwrite_manifest: bool,
}

impl ModMeta {
    pub fn for_mission(base_id: u8) -> Self {
        Self {
            mod_id: format!("mission_{base_id}_remix"),
            mod_name: format!("Mission {base_id} Remix"),
            mod_author: String::new(),
            mod_description: format!("Custom AC1 mission remix based on stage {base_id}."),
            overwrite_manifest: false,
        }
    }
}

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct ModManifest {
    #[serde(default = "default_schema")]
    pub schema: u32,
    pub id: String,
    pub name: String,
    #[serde(default = "default_version")]
    pub version: String,
    #[serde(default)]
    pub author: String,
    #[serde(default)]
    pub description: String,
    #[serde(default = "default_true")]
    pub gameplay: bool,
}

fn default_version() -> String {
    "1.0.0".to_string()
}

#[derive(Debug, Clone)]
pub struct DiscoveredMission {
    pub mod_id: String,
    #[allow(dead_code)]
    pub mod_name: String,
    pub title: String,
    pub base_mission: u8,
    pub path: PathBuf,
}

pub fn default_mission(base_id: u8) -> MissionDoc {
    MissionDoc {
        schema: 1,
        id: format!("mission_{base_id}_remix"),
        title: format!("Mission {base_id} Remix"),
        client: "Independent".to_string(),
        base_mission: base_id,
        music: None,
        advance: 0,
        reward: 25000,
        rank_points: 0,
        repeatable: true,
        clear_vanilla_spawns: true,
        skip_intro_carrier: true,
        unlock: UnlockRule::default(),
        briefing: vec!["Eliminate all marked targets\ninside the sector.".to_string()],
        player_spawn: Some(SpawnPose::default()),
        objective: ObjectiveDoc::default(),
        overrides: Vec::new(),
        spawns: Vec::new(),
        reward_part: None,
        reward_mail: None,
        custom_stage: None,
    }
}

pub fn validate_safe_id(id: &str) -> Result<(), String> {
    if id.is_empty() || id.len() > 60 {
        return Err("ID must be 1 to 60 characters.".to_string());
    }
    if !id
        .bytes()
        .all(|b| b.is_ascii_alphanumeric() || b == b'_' || b == b'-')
    {
        return Err("ID may only contain ASCII letters, digits, '_' and '-'.".to_string());
    }
    Ok(())
}

pub fn discover_mod_missions(roots: &[PathBuf]) -> Vec<DiscoveredMission> {
    let mut out = Vec::new();
    let mut seen = Vec::<PathBuf>::new();
    for root in roots {
        let Ok(entries) = fs::read_dir(root) else {
            continue;
        };
        let mut mod_dirs: Vec<PathBuf> = entries
            .filter_map(|e| e.ok().map(|e| e.path()))
            .filter(|p| p.is_dir())
            .collect();
        mod_dirs.sort();

        for mod_dir in mod_dirs {
            let missions_dir = mod_dir.join("missions");
            if !missions_dir.is_dir() {
                continue;
            }
            let manifest: Option<ModManifest> = fs::read_to_string(mod_dir.join("mod.json"))
                .ok()
                .and_then(|s| serde_json::from_str(&s).ok());
            let fallback_id = mod_dir
                .file_name()
                .and_then(|s| s.to_str())
                .unwrap_or("mod")
                .to_string();
            let mod_id = manifest
                .as_ref()
                .map(|m| m.id.clone())
                .unwrap_or_else(|| fallback_id.clone());
            let mod_name = manifest
                .as_ref()
                .map(|m| m.name.clone())
                .unwrap_or(fallback_id);

            let Ok(m_entries) = fs::read_dir(&missions_dir) else {
                continue;
            };
            let mut files: Vec<PathBuf> = m_entries
                .filter_map(|e| e.ok().map(|e| e.path()))
                .filter(|p| p.is_file() && p.extension().and_then(|x| x.to_str()) == Some("json"))
                .collect();
            files.sort();
            for mfile in files {
                let canon = fs::canonicalize(&mfile).unwrap_or_else(|_| mfile.clone());
                if seen.contains(&canon) {
                    continue;
                }
                seen.push(canon);
                let Ok(text) = fs::read_to_string(&mfile) else {
                    continue;
                };
                let Ok(doc) = serde_json::from_str::<MissionDoc>(&text) else {
                    continue;
                };
                out.push(DiscoveredMission {
                    mod_id: mod_id.clone(),
                    mod_name: mod_name.clone(),
                    title: doc.title,
                    base_mission: doc.base_mission,
                    path: mfile,
                });
            }
        }
    }
    out
}

pub fn load_mission_file(path: &Path) -> Result<(ModMeta, MissionDoc), String> {
    let text = fs::read_to_string(path).map_err(|e| format!("Failed to read {}: {e}", path.display()))?;
    let doc: MissionDoc =
        serde_json::from_str(&text).map_err(|e| format!("Invalid mission JSON: {e}"))?;

    let mod_dir = path.parent().and_then(|p| p.parent());
    let mut meta = ModMeta::for_mission(doc.base_mission);
    if let Some(dir) = mod_dir {
        if let Some(name) = dir.file_name().and_then(|s| s.to_str()) {
            meta.mod_id = name.to_string();
            meta.mod_name = name.to_string();
        }
        let mf = dir.join("mod.json");
        if mf.is_file() {
            if let Ok(s) = fs::read_to_string(&mf) {
                if let Ok(m) = serde_json::from_str::<ModManifest>(&s) {
                    meta.mod_id = m.id;
                    meta.mod_name = m.name;
                    meta.mod_author = m.author;
                    meta.mod_description = m.description;
                }
            }
        }
    }
    Ok((meta, doc))
}

pub fn save_mission_to_mod(
    mods_dir: &Path,
    meta: &ModMeta,
    mission: &MissionDoc,
) -> Result<(PathBuf, PathBuf), String> {
    let mod_id = meta.mod_id.trim();
    let mission_id = mission.id.trim();
    validate_safe_id(mod_id)?;
    validate_safe_id(mission_id)?;

    let mod_dir = mods_dir.join(mod_id);
    let missions_dir = mod_dir.join("missions");
    fs::create_dir_all(&missions_dir)
        .map_err(|e| format!("Failed to create {}: {e}", missions_dir.display()))?;

    let mission_path = missions_dir.join(format!("{mission_id}.json"));
    let json = serde_json::to_string_pretty(mission)
        .map_err(|e| format!("Failed to serialize mission: {e}"))?;
    fs::write(&mission_path, format!("{json}\n"))
        .map_err(|e| format!("Failed to write {}: {e}", mission_path.display()))?;

    let manifest_path = mod_dir.join("mod.json");
    if !manifest_path.is_file() || meta.overwrite_manifest {
        let manifest = ModManifest {
            schema: 1,
            id: mod_id.to_string(),
            name: if meta.mod_name.trim().is_empty() {
                mod_id.to_string()
            } else {
                meta.mod_name.trim().to_string()
            },
            version: "1.0.0".to_string(),
            author: meta.mod_author.trim().to_string(),
            description: if meta.mod_description.trim().is_empty() {
                format!("Custom AC1 mission remix ({mission_id}).")
            } else {
                meta.mod_description.trim().to_string()
            },
            gameplay: true,
        };
        let mjson = serde_json::to_string_pretty(&manifest)
            .map_err(|e| format!("Failed to serialize mod.json: {e}"))?;
        fs::write(&manifest_path, format!("{mjson}\n"))
            .map_err(|e| format!("Failed to write {}: {e}", manifest_path.display()))?;
    }

    Ok((mission_path, manifest_path))
}

fn escape_kv(s: &str) -> String {
    s.replace('\\', "\\\\")
        .replace('"', "\\\"")
        .replace('\r', "")
        .replace('\n', "\\n")
        .replace('\t', "\\t")
}

fn fmt_num(v: f32) -> String {
    if (v - v.round()).abs() < 1e-4 {
        format!("{}", v.round() as i64)
    } else {
        let s = format!("{v:.3}");
        s.trim_end_matches('0').trim_end_matches('.').to_string()
    }
}

fn ac1_yaw_to_tb_angle(yaw: i32) -> i32 {
    let deg = (((yaw & 0xFFF) as f64) * 360.0 / 4096.0 + 90.0).rem_euclid(360.0);
    (deg.round() as i32).rem_euclid(360)
}

fn ac1_to_tb_pos(x: f32, y: f32, z: f32, scale: f32) -> (f32, f32, f32) {
    (x / scale, z / scale, -y / scale)
}

/// Pure-Rust TrenchBroom Valve 220 `.map` exporter matching `tools/tb_compile.py`.
pub fn export_mission_to_tb_map(
    mission: &MissionDoc,
    scale: f32,
    include_stage_preview: bool,
) -> String {
    let scale = if scale > 0.0 { scale } else { 4.0 };
    let mut lines = Vec::new();
    let kv = |k: &str, v: &str| format!("\"{}\" \"{}\"", escape_kv(k), escape_kv(v));

    lines.push("// Game: Armored Core 1".to_string());
    lines.push("// Format: Valve".to_string());
    lines.push("{".to_string());
    lines.push(kv("classname", "worldspawn"));
    lines.push(kv("mission_id", &mission.id));
    lines.push(kv("title", &mission.title));
    lines.push(kv("client", &mission.client));
    lines.push(kv("base_mission", &mission.base_mission.to_string()));
    if let Some(music) = mission.music {
        if music >= 0 {
            lines.push(kv("music", &music.to_string()));
        }
    }
    lines.push(kv("advance", &mission.advance.to_string()));
    lines.push(kv("reward", &mission.reward.to_string()));
    lines.push(kv("rank_points", &mission.rank_points.to_string()));
    lines.push(kv("repeatable", if mission.repeatable { "1" } else { "0" }));
    lines.push(kv("unlock_type", &mission.unlock.unlock_type));
    match mission.unlock.unlock_type.as_str() {
        "after_mission" => {
            if let Some(m) = mission.unlock.mission {
                lines.push(kv("unlock_param", &m.to_string()));
            }
        }
        "sorties" => {
            if let Some(s) = mission.unlock.sorties {
                lines.push(kv("unlock_param", &s.to_string()));
            }
        }
        "after_custom_mission" => {
            if let Some(k) = &mission.unlock.mission_key {
                if !k.is_empty() {
                    lines.push(kv("unlock_param", k));
                }
            }
        }
        _ => {}
    }
    lines.push(kv(
        "clear_vanilla_spawns",
        if mission.clear_vanilla_spawns { "1" } else { "0" },
    ));
    lines.push(kv(
        "skip_intro_carrier",
        if mission.skip_intro_carrier { "1" } else { "0" },
    ));
    lines.push(kv("objective_type", &mission.objective.obj_type));
    if let Some(t) = mission.objective.time_limit_sec {
        if t > 0 {
            lines.push(kv("time_limit_sec", &t.to_string()));
        }
    }
    if mission.objective.require_targets_cleared == Some(true) {
        lines.push(kv("require_targets_cleared", "1"));
    }
    for (idx, page) in mission.briefing.iter().take(8).enumerate() {
        if !page.trim().is_empty() {
            lines.push(kv(&format!("briefing_{}", idx + 1), page));
        }
    }
    if let Some(rp) = &mission.reward_part {
        if !rp.trim().is_empty() {
            lines.push(kv("reward_part", rp.trim()));
        }
    }
    if let Some(rm) = &mission.reward_mail {
        if !rm.id.trim().is_empty() {
            lines.push(kv("reward_mail_id", rm.id.trim()));
            if !rm.subject.is_empty() {
                lines.push(kv("reward_mail_subject", &rm.subject));
            }
            if !rm.body.is_empty() {
                lines.push(kv("reward_mail_body", &rm.body));
            }
        }
    }
    lines.push(kv("coord_scale", &fmt_num(scale)));
    lines.push("}".to_string());

    if include_stage_preview {
        lines.push("{".to_string());
        lines.push(kv("classname", "ac1_stage_preview"));
        lines.push(kv("origin", "0 0 0"));
        lines.push(kv(
            "stage_model",
            &format!("models/stage_{:02}.obj", mission.base_mission),
        ));
        lines.push("}".to_string());
    }

    if let Some(ps) = &mission.player_spawn {
        let (tx, ty, tz) = ac1_to_tb_pos(ps.x as f32, ps.y as f32, ps.z as f32, scale);
        lines.push("{".to_string());
        lines.push(kv("classname", "info_player_start"));
        lines.push(kv(
            "origin",
            &format!("{} {} {}", fmt_num(tx), fmt_num(ty), fmt_num(tz)),
        ));
        lines.push(kv("angle", &ac1_yaw_to_tb_angle(ps.yaw).to_string()));
        lines.push("}".to_string());
    }

    for sp in &mission.spawns {
        let (tx, ty, tz) = ac1_to_tb_pos(sp.x as f32, sp.y as f32, sp.z as f32, scale);
        lines.push("{".to_string());
        lines.push(kv("classname", "ac1_enemy_spawn"));
        lines.push(kv(
            "origin",
            &format!("{} {} {}", fmt_num(tx), fmt_num(ty), fmt_num(tz)),
        ));
        lines.push(kv("angle", &ac1_yaw_to_tb_angle(sp.yaw).to_string()));
        if let Some(slot) = sp.slot {
            if slot >= 4 {
                lines.push(kv("slot", &slot.to_string()));
            }
        }
        if let Some(tmpl) = sp.template_slot {
            if tmpl >= 4 {
                lines.push(kv("template_slot", &tmpl.to_string()));
            }
        }
        if let Some(def) = sp.def {
            if def >= 0 {
                lines.push(kv("def", &def.to_string()));
            }
        }
        if let Some(hp) = sp.hp {
            if hp > 0 {
                lines.push(kv("hp", &hp.to_string()));
            }
        }
        if let Some(b) = sp.bounty {
            if b >= 0 {
                lines.push(kv("bounty", &b.to_string()));
            }
        }
        lines.push(kv("target", if sp.target { "1" } else { "0" }));
        lines.push(kv("always_active", if sp.always_active { "1" } else { "0" }));
        lines.push("}".to_string());
    }

    for ov in &mission.overrides {
        if ov.slot < 4 {
            continue;
        }
        lines.push("{".to_string());
        lines.push(kv("classname", "ac1_enemy_override"));
        lines.push(kv("slot", &ov.slot.to_string()));
        if ov.disabled == Some(true) {
            lines.push(kv("disabled", "1"));
        } else {
            if let Some(hp) = ov.hp {
                if hp > 0 {
                    lines.push(kv("hp", &hp.to_string()));
                }
            } else if let Some(hs) = ov.hp_scale {
                if (hs - 1.0).abs() > 1e-4 {
                    lines.push(kv("hp_scale", &fmt_num(hs as f32)));
                }
            }
            if let Some(b) = ov.bounty {
                if b >= 0 {
                    lines.push(kv("bounty", &b.to_string()));
                }
            }
            if let Some(yaw) = ov.yaw {
                lines.push(kv("angle", &ac1_yaw_to_tb_angle(yaw).to_string()));
            }
            if let Some(tgt) = ov.target {
                lines.push(kv("target", if tgt { "1" } else { "0" }));
            }
        }
        lines.push("}".to_string());
    }

    if let Some(gb) = &mission.objective.goal_box {
        let x0 = fmt_num((gb.min[0].min(gb.max[0]) as f32) / scale);
        let x1 = fmt_num((gb.min[0].max(gb.max[0]) as f32) / scale);
        let y0 = fmt_num((gb.min[2].min(gb.max[2]) as f32) / scale);
        let y1 = fmt_num((gb.min[2].max(gb.max[2]) as f32) / scale);
        // AC1 Y = -TB Z -> swap min/max when negating.
        let z0 = fmt_num(-(gb.min[1].max(gb.max[1]) as f32) / scale);
        let z1 = fmt_num(-(gb.min[1].min(gb.max[1]) as f32) / scale);
        lines.push("{".to_string());
        lines.push(kv("classname", "trigger_goal"));
        lines.push("{".to_string());
        lines.push(format!("( {x0} {y1} {z1} ) ( {x1} {y1} {z1} ) ( {x1} {y0} {z1} ) trigger [ 1 0 0 0 ] [ 0 -1 0 0 ] 0 1 1"));
        lines.push(format!("( {x0} {y0} {z0} ) ( {x1} {y0} {z0} ) ( {x1} {y1} {z0} ) trigger [ 1 0 0 0 ] [ 0 -1 0 0 ] 0 1 1"));
        lines.push(format!("( {x0} {y1} {z1} ) ( {x0} {y0} {z1} ) ( {x0} {y0} {z0} ) trigger [ 0 1 0 0 ] [ 0 0 -1 0 ] 0 1 1"));
        lines.push(format!("( {x1} {y1} {z0} ) ( {x1} {y0} {z0} ) ( {x1} {y0} {z1} ) trigger [ 0 1 0 0 ] [ 0 0 -1 0 ] 0 1 1"));
        lines.push(format!("( {x1} {y1} {z1} ) ( {x0} {y1} {z1} ) ( {x0} {y1} {z0} ) trigger [ 1 0 0 0 ] [ 0 0 -1 0 ] 0 1 1"));
        lines.push(format!("( {x0} {y0} {z1} ) ( {x1} {y0} {z1} ) ( {x1} {y0} {z0} ) trigger [ 1 0 0 0 ] [ 0 0 -1 0 ] 0 1 1"));
        lines.push("}".to_string());
        lines.push("}".to_string());
    }

    lines.push(String::new());
    lines.join("\n")
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn validate_safe_id_rules() {
        assert!(validate_safe_id("guard_post_remix").is_ok());
        assert!(validate_safe_id("M2-Test_01").is_ok());
        assert!(validate_safe_id("").is_err());
        assert!(validate_safe_id("../escape").is_err());
        assert!(validate_safe_id("a/b").is_err());
        assert!(validate_safe_id("has space").is_err());
    }

    #[test]
    fn save_discover_load_roundtrip() {
        let tmp = std::env::temp_dir().join(format!(
            "ac1_me_test_{}_{}",
            std::process::id(),
            std::time::SystemTime::now()
                .duration_since(std::time::UNIX_EPOCH)
                .unwrap()
                .as_nanos()
        ));
        fs::create_dir_all(&tmp).unwrap();
        let meta = ModMeta {
            mod_id: "unit_mod".into(),
            mod_name: "Unit Mod".into(),
            mod_author: "Tester".into(),
            mod_description: "Test".into(),
            overwrite_manifest: false,
        };
        let mut mission = default_mission(2);
        mission.id = "m2_unit".into();
        mission.title = "M2 Unit".into();
        mission.spawns.push(CustomSpawn {
            x: 100,
            y: -200,
            z: 400,
            yaw: 2048,
            target: true,
            always_active: true,
            slot: None,
            template_slot: Some(5),
            def: Some(1),
            hp: Some(1600),
            bounty: Some(2000),
        });
        mission.objective.goal_box = Some(GoalBox {
            min: [-200, -256, -100],
            max: [200, 0, 300],
        });

        let (mpath, manifest_path) = save_mission_to_mod(&tmp, &meta, &mission).expect("save");
        assert!(mpath.is_file());
        assert!(manifest_path.is_file());

        let found = discover_mod_missions(&[tmp.clone()]);
        assert_eq!(found.len(), 1);
        assert_eq!(found[0].mod_id, "unit_mod");

        let (loaded_meta, loaded_mission) = load_mission_file(&found[0].path).expect("load");
        assert_eq!(loaded_meta.mod_author, "Tester");
        assert_eq!(loaded_mission, mission);

        let _ = fs::remove_dir_all(&tmp);
    }

    #[test]
    fn tb_map_export_contains_expected_entities() {
        let mut mission = default_mission(2);
        mission.objective.obj_type = "reach_goal".into();
        mission.objective.goal_box = Some(GoalBox {
            min: [-200, -256, -100],
            max: [200, 0, 300],
        });
        mission.spawns.push(CustomSpawn {
            x: 40,
            y: -120,
            z: 80,
            yaw: 0,
            target: true,
            always_active: true,
            slot: None,
            template_slot: Some(5),
            def: Some(1),
            hp: Some(1600),
            bounty: Some(2000),
        });
        mission.overrides.push(SpawnOverride {
            slot: 7,
            disabled: Some(true),
            hp: None,
            hp_scale: None,
            bounty: None,
            x: None,
            y: None,
            z: None,
            yaw: None,
            target: None,
        });
        let map_text = export_mission_to_tb_map(&mission, 4.0, true);
        assert!(map_text.contains("\"classname\" \"worldspawn\""));
        assert!(map_text.contains("\"classname\" \"ac1_stage_preview\""));
        assert!(map_text.contains("\"stage_model\" \"models/stage_02.obj\""));
        assert!(map_text.contains("\"classname\" \"info_player_start\""));
        assert!(map_text.contains("\"classname\" \"ac1_enemy_spawn\""));
        assert!(map_text.contains("\"classname\" \"ac1_enemy_override\""));
        assert!(map_text.contains("\"classname\" \"trigger_goal\""));
    }
}
