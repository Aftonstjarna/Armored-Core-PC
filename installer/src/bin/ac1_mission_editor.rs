mod mission_editor;

use std::path::{Path, PathBuf};
use std::sync::{Arc, Mutex};

use eframe::egui::{self, Color32, Pos2, Rect, RichText, Stroke, Vec2};
use eframe::egui_glow;
use eframe::glow;

use mission_editor::fdat::{list_available_stages, load_stage, StageData, VanillaSpawn};
use mission_editor::math::{
    ac1_forward_xz, ac1_to_viewer, camera_vp, deg_to_yaw, project_to_screen, ray_plane_ac1_y,
    raycast_stage, screen_to_ray, yaw_to_deg, CameraState,
};
use mission_editor::model::{
    default_mission, discover_mod_missions, export_mission_to_tb_map, load_mission_file,
    save_mission_to_mod, validate_safe_id, CustomSpawn, DiscoveredMission, GoalBox, MissionDoc,
    ModMeta, RewardMail, SpawnOverride, SpawnPose,
};
use mission_editor::viewport3d::StageGlRenderer;

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
enum Tool {
    Select,
    PlaceEnemy,
    SetPlayer,
    SetGoal,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
enum InspectorTab {
    Entity,
    Mission,
    Briefing,
    Save,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
enum Selected {
    Player,
    Custom(usize),
    Vanilla(usize),
    Goal,
}

#[derive(Debug, Clone)]
enum DragMode {
    Orbit {
        start_pos: Pos2,
        start_yaw: f32,
        start_pitch: f32,
    },
    Pan {
        start_pos: Pos2,
        start_target: [f32; 3],
    },
    MoveEntity {
        target: Selected,
        start_pos: Pos2,
        start_y: i32,
    },
    GoalDrag {
        start_ac1: [i32; 3],
        cur_ac1: [i32; 3],
    },
}

struct EditorApp {
    assets_dir: PathBuf,
    mods_dir: PathBuf,
    extra_mod_roots: Vec<PathBuf>,
    available_stages: Vec<(u8, &'static str)>,
    discovered: Vec<DiscoveredMission>,
    stage: Option<Arc<StageData>>,
    stage_revision: u64,
    gl_renderer: Arc<Mutex<Option<StageGlRenderer>>>,
    mission: MissionDoc,
    mod_meta: ModMeta,
    selected: Selected,
    tool: Tool,
    tab: InspectorTab,
    cam: CameraState,
    wireframe: bool,
    show_vanilla: bool,
    y_cut_ratio: f32,
    hover_ac1: Option<[i32; 3]>,
    drag: Option<DragMode>,
    export_scale: f32,
    export_include_preview: bool,
    export_save_to_mod: bool,
    status: String,
    status_is_error: bool,
}

impl EditorApp {
    fn new(
        cc: &eframe::CreationContext<'_>,
        assets_dir: PathBuf,
        mods_dir: PathBuf,
        extra_mod_roots: Vec<PathBuf>,
    ) -> Self {
        let renderer = cc.gl.as_ref().and_then(|gl| match StageGlRenderer::new(gl) {
            Ok(r) => Some(r),
            Err(e) => {
                eprintln!("[ac1-mission-editor] GL init error: {e}");
                None
            }
        });

        let available_stages = list_available_stages(&assets_dir);
        let initial_id = available_stages
            .iter()
            .find(|(id, _)| *id == 2)
            .or_else(|| available_stages.first())
            .map(|(id, _)| *id)
            .unwrap_or(2);

        let mut app = Self {
            assets_dir,
            mods_dir,
            extra_mod_roots,
            available_stages,
            discovered: Vec::new(),
            stage: None,
            stage_revision: 0,
            gl_renderer: Arc::new(Mutex::new(renderer)),
            mission: default_mission(initial_id),
            mod_meta: ModMeta::for_mission(initial_id),
            selected: Selected::Player,
            tool: Tool::Select,
            tab: InspectorTab::Entity,
            cam: CameraState::default(),
            wireframe: false,
            show_vanilla: true,
            y_cut_ratio: 1.0,
            hover_ac1: None,
            drag: None,
            export_scale: 4.0,
            export_include_preview: true,
            export_save_to_mod: true,
            status: "Ready".to_string(),
            status_is_error: false,
        };
        app.refresh_discovered();
        if !app.available_stages.is_empty() {
            app.load_stage_by_id(initial_id, true);
        } else {
            app.set_error(format!(
                "No FDAT_*.BIN stages found in {}. Use Assets... to pick assets/ac1.",
                app.assets_dir.display()
            ));
        }
        app
    }

    fn set_status(&mut self, msg: impl Into<String>) {
        self.status = msg.into();
        self.status_is_error = false;
    }

    fn set_error(&mut self, msg: impl Into<String>) {
        self.status = msg.into();
        self.status_is_error = true;
    }

    fn refresh_discovered(&mut self) {
        let mut roots = vec![self.mods_dir.clone()];
        for r in &self.extra_mod_roots {
            if !roots.contains(r) {
                roots.push(r.clone());
            }
        }
        self.discovered = discover_mod_missions(&roots);
    }

    fn load_stage_by_id(&mut self, id: u8, reset_player_and_cam: bool) {
        match load_stage(&self.assets_dir, id) {
            Ok(stage) => {
                let ps = stage.player_spawn.clone();
                let faces = stage.face_count;
                self.stage = Some(Arc::new(stage));
                self.stage_revision += 1;
                self.y_cut_ratio = 1.0;
                if reset_player_and_cam {
                    self.mission.player_spawn = Some(ps);
                    self.reset_camera();
                } else if self.cam.dist == 8000.0 {
                    self.reset_camera();
                }
                self.set_status(format!("Loaded stage {id} ({faces} faces)"));
            }
            Err(e) => self.set_error(e),
        }
    }

    fn reset_camera(&mut self) {
        let Some(st) = &self.stage else { return };
        let bmin = st.bounds_ac1_min;
        let bmax = st.bounds_ac1_max;
        let cx = (bmin[0] + bmax[0]) as f32 * 0.5;
        let cy = -((bmin[1] + bmax[1]) as f32 * 0.5);
        let cz = (bmin[2] + bmax[2]) as f32 * 0.5;
        let sx = ((bmax[0] - bmin[0]) as f32).max(500.0);
        let sy = ((bmax[1] - bmin[1]) as f32).max(500.0);
        let sz = ((bmax[2] - bmin[2]) as f32).max(500.0);
        let diag = (sx * sx + sy * sy + sz * sz).sqrt();
        self.cam.target = [cx, cy, cz];
        self.cam.dist = (diag * 0.85).max(1500.0);
        self.cam.ortho_scale = sx.max(sz).max(2000.0) * 1.15;
        self.cam.yaw = 0.7;
        self.cam.pitch = 0.65;
    }

    fn focus_selected(&mut self) {
        let pt = match self.selected {
            Selected::Player => self
                .mission
                .player_spawn
                .as_ref()
                .map(|ps| ac1_to_viewer(ps.x, ps.y, ps.z)),
            Selected::Custom(i) => self
                .mission
                .spawns
                .get(i)
                .map(|sp| ac1_to_viewer(sp.x, sp.y, sp.z)),
            Selected::Vanilla(slot) => self.stage.as_ref().and_then(|st| {
                st.vanilla_spawns.iter().find(|v| v.slot == slot).map(|vs| {
                    let ov = self.get_override(slot);
                    ac1_to_viewer(
                        ov.and_then(|o| o.x).unwrap_or(vs.x),
                        ov.and_then(|o| o.y).unwrap_or(vs.y),
                        ov.and_then(|o| o.z).unwrap_or(vs.z),
                    )
                })
            }),
            Selected::Goal => self.mission.objective.goal_box.as_ref().map(|gb| {
                ac1_to_viewer(
                    (gb.min[0] + gb.max[0]) / 2,
                    (gb.min[1] + gb.max[1]) / 2,
                    (gb.min[2] + gb.max[2]) / 2,
                )
            }),
        };
        if let Some(p) = pt {
            self.cam.target = p;
        }
    }

    fn max_viewer_y(&self) -> f32 {
        if self.y_cut_ratio >= 0.999 {
            return 1e9;
        }
        let Some(st) = &self.stage else {
            return 1e9;
        };
        let lo = -(st.bounds_ac1_max[1] as f32);
        let hi = -(st.bounds_ac1_min[1] as f32);
        lo + (hi - lo) * self.y_cut_ratio
    }

    fn get_override(&self, slot: usize) -> Option<&SpawnOverride> {
        self.mission.overrides.iter().find(|o| o.slot == slot as i32)
    }

    fn ensure_override(&mut self, slot: usize) -> &mut SpawnOverride {
        let s = slot as i32;
        if let Some(idx) = self.mission.overrides.iter().position(|o| o.slot == s) {
            return &mut self.mission.overrides[idx];
        }
        self.mission.overrides.push(SpawnOverride {
            slot: s,
            disabled: None,
            hp: None,
            hp_scale: None,
            bounty: None,
            x: None,
            y: None,
            z: None,
            yaw: None,
            target: None,
        });
        let last = self.mission.overrides.len() - 1;
        &mut self.mission.overrides[last]
    }

    fn cleanup_empty_overrides(&mut self) {
        self.mission.overrides.retain(|o| !o.is_empty());
    }

    fn clone_vanilla_to_custom(&mut self, vs: &VanillaSpawn) {
        self.mission.spawns.push(CustomSpawn {
            x: vs.x,
            y: vs.y,
            z: vs.z,
            yaw: vs.yaw,
            target: true,
            always_active: true,
            slot: None,
            template_slot: Some(vs.slot as i32),
            def: Some(vs.def),
            hp: Some(vs.hp),
            bounty: Some(vs.bounty),
        });
        self.selected = Selected::Custom(self.mission.spawns.len() - 1);
        self.set_status(format!("Cloned vanilla slot {} to custom spawns", vs.slot));
    }

    fn load_mission_from_path(&mut self, path: &Path) {
        match load_mission_file(path) {
            Ok((meta, doc)) => {
                let base_id = doc.base_mission;
                self.mod_meta = meta;
                self.mission = doc;
                self.selected = Selected::Player;
                self.load_stage_by_id(base_id, false);
                self.reset_camera();
                self.set_status(format!("Loaded {}", self.mission.id));
            }
            Err(e) => self.set_error(e),
        }
    }

    fn marker_screen_list(&self, vp: [f32; 16], rect: Rect) -> Vec<(Selected, Pos2, f32, i32, i32, i32, i32)> {
        let mut out = Vec::new();
        if let Some(ps) = &self.mission.player_spawn {
            if let Some(p) = project_to_screen(vp, ac1_to_viewer(ps.x, ps.y, ps.z), rect) {
                out.push((Selected::Player, Pos2::new(p[0], p[1]), p[2], ps.x, ps.y, ps.z, ps.yaw));
            }
        }
        for (i, sp) in self.mission.spawns.iter().enumerate() {
            if let Some(p) = project_to_screen(vp, ac1_to_viewer(sp.x, sp.y, sp.z), rect) {
                out.push((Selected::Custom(i), Pos2::new(p[0], p[1]), p[2], sp.x, sp.y, sp.z, sp.yaw));
            }
        }
        if self.show_vanilla {
            if let Some(st) = &self.stage {
                for vs in &st.vanilla_spawns {
                    let ov = self.get_override(vs.slot);
                    let x = ov.and_then(|o| o.x).unwrap_or(vs.x);
                    let y = ov.and_then(|o| o.y).unwrap_or(vs.y);
                    let z = ov.and_then(|o| o.z).unwrap_or(vs.z);
                    let yaw = ov.and_then(|o| o.yaw).unwrap_or(vs.yaw);
                    if let Some(p) = project_to_screen(vp, ac1_to_viewer(x, y, z), rect) {
                        out.push((Selected::Vanilla(vs.slot), Pos2::new(p[0], p[1]), p[2], x, y, z, yaw));
                    }
                }
            }
        }
        out
    }

    fn draw_top_bar(&mut self, ui: &mut egui::Ui) {
        ui.horizontal_wrapped(|ui| {
            ui.label(RichText::new("AC1 Mission Remix Editor").strong());
            ui.separator();

            for (tool, label) in [
                (Tool::Select, "Select [1]"),
                (Tool::PlaceEnemy, "Place Enemy [2]"),
                (Tool::SetPlayer, "Set Player [3]"),
                (Tool::SetGoal, "Set Goal Box [4]"),
            ] {
                if ui.selectable_label(self.tool == tool, label).clicked() {
                    self.tool = tool;
                }
            }
            ui.separator();

            if ui.selectable_label(!self.cam.top_down, "3D Orbit").clicked() {
                self.cam.top_down = false;
            }
            if ui.selectable_label(self.cam.top_down, "Top-Down").clicked() {
                self.cam.top_down = true;
            }
            ui.checkbox(&mut self.wireframe, "Wire");
            ui.checkbox(&mut self.show_vanilla, "Vanilla");

            ui.label("Y-Cut");
            let mut pct = (self.y_cut_ratio * 100.0).round();
            if ui.add(egui::Slider::new(&mut pct, 0.0..=100.0).show_value(false)).changed() {
                self.y_cut_ratio = pct / 100.0;
            }
            ui.monospace(if pct >= 100.0 {
                "off".to_string()
            } else {
                format!("{:.0}%", pct)
            });

            ui.separator();
            if ui.button("Reset [R]").clicked() {
                self.reset_camera();
            }
            if ui.button("Focus [F]").clicked() {
                self.focus_selected();
            }
            ui.separator();
            if ui.button("Assets...").clicked() {
                if let Some(dir) = rfd::FileDialog::new()
                    .set_title("Select extracted assets/ac1 directory")
                    .set_directory(&self.assets_dir)
                    .pick_folder()
                {
                    self.assets_dir = dir;
                    self.available_stages = list_available_stages(&self.assets_dir);
                    if let Some(&(first_id, _)) = self
                        .available_stages
                        .iter()
                        .find(|(id, _)| *id == self.mission.base_mission)
                        .or_else(|| self.available_stages.first())
                    {
                        self.mission.base_mission = first_id;
                        self.load_stage_by_id(first_id, true);
                    } else {
                        self.set_error("No FDAT_*.BIN files found in selected folder.");
                    }
                }
            }
            if ui.button("Mods...").clicked() {
                if let Some(dir) = rfd::FileDialog::new()
                    .set_title("Select writable mods directory")
                    .set_directory(&self.mods_dir)
                    .pick_folder()
                {
                    self.mods_dir = dir;
                    self.refresh_discovered();
                    self.set_status(format!("Mods dir: {}", self.mods_dir.display()));
                }
            }
        });
    }

    fn draw_left_panel(&mut self, ui: &mut egui::Ui) {
        ui.horizontal(|ui| {
            ui.label(RichText::new("Mission").strong());
            if ui.button("New Remix").clicked() {
                let id = self.mission.base_mission;
                self.mission = default_mission(id);
                self.mod_meta = ModMeta::for_mission(id);
                if let Some(st) = &self.stage {
                    self.mission.player_spawn = Some(st.player_spawn.clone());
                }
                self.selected = Selected::Player;
                self.set_status(format!("Created new remix for stage {id}"));
            }
            if ui.button("Open JSON...").clicked() {
                if let Some(path) = rfd::FileDialog::new()
                    .set_title("Open Mission JSON")
                    .add_filter("JSON", &["json"])
                    .set_directory(&self.mods_dir)
                    .pick_file()
                {
                    self.load_mission_from_path(&path);
                }
            }
        });

        let mut pending_load: Option<PathBuf> = None;
        egui::ComboBox::from_id_salt("load_existing_mission")
            .width(ui.available_width())
            .selected_text("Load existing mission...")
            .show_ui(ui, |ui| {
                for item in &self.discovered {
                    let label = format!("[{}] {} (S{})", item.mod_id, item.title, item.base_mission);
                    if ui.selectable_label(false, label).clicked() {
                        pending_load = Some(item.path.clone());
                    }
                }
            });
        if let Some(p) = pending_load {
            self.load_mission_from_path(&p);
        }

        ui.add_space(4.0);
        let current_stage_label = self
            .available_stages
            .iter()
            .find(|(id, _)| *id == self.mission.base_mission)
            .map(|(id, name)| format!("{id} - {name}"))
            .unwrap_or_else(|| format!("Stage {}", self.mission.base_mission));
        let mut new_stage: Option<u8> = None;
        ui.horizontal(|ui| {
            ui.label("Stage");
            egui::ComboBox::from_id_salt("base_stage_combo")
                .width((ui.available_width() - 4.0).max(120.0))
                .selected_text(current_stage_label)
                .show_ui(ui, |ui| {
                    for &(id, name) in &self.available_stages {
                        let sel = self.mission.base_mission == id;
                        if ui.selectable_label(sel, format!("{id} - {name}")).clicked() && !sel {
                            new_stage = Some(id);
                        }
                    }
                });
        });
        if let Some(id) = new_stage {
            self.mission.base_mission = id;
            self.load_stage_by_id(id, false);
        }

        ui.separator();

        egui::ScrollArea::vertical().show(ui, |ui| {
            ui.label(RichText::new("CORE").small().color(Color32::GRAY));
            let ps_sub = self
                .mission
                .player_spawn
                .as_ref()
                .map(|p| format!("{},{},{}", p.x, p.y, p.z))
                .unwrap_or_default();
            if ui
                .selectable_label(
                    self.selected == Selected::Player,
                    format!("Player Spawn  {ps_sub}"),
                )
                .clicked()
            {
                self.selected = Selected::Player;
            }
            if let Some(gb) = &self.mission.objective.goal_box {
                if ui
                    .selectable_label(
                        self.selected == Selected::Goal,
                        format!("Goal Box  {}..{}", gb.min[0], gb.max[0]),
                    )
                    .clicked()
                {
                    self.selected = Selected::Goal;
                }
            }

            ui.separator();
            ui.horizontal(|ui| {
                ui.label(
                    RichText::new(format!("CUSTOM ({})", self.mission.spawns.len()))
                        .small()
                        .color(Color32::GRAY),
                );
                if ui.small_button("+ Add").clicked() {
                    let ps = self.mission.player_spawn.clone().unwrap_or_default();
                    let tmpl = self.stage.as_ref().and_then(|s| s.vanilla_spawns.first());
                    self.mission.spawns.push(CustomSpawn {
                        x: ps.x,
                        y: ps.y,
                        z: ps.z + 400,
                        yaw: 0,
                        target: true,
                        always_active: true,
                        slot: None,
                        template_slot: tmpl.map(|t| t.slot as i32),
                        def: tmpl.map(|t| t.def).or(Some(1)),
                        hp: tmpl.map(|t| t.hp).or(Some(1600)),
                        bounty: tmpl.map(|t| t.bounty).or(Some(1600)),
                    });
                    self.selected = Selected::Custom(self.mission.spawns.len() - 1);
                }
                if ui.small_button("Clone").clicked() {
                    match self.selected {
                        Selected::Custom(i) => {
                            if let Some(mut copy) = self.mission.spawns.get(i).cloned() {
                                copy.x += 120;
                                self.mission.spawns.push(copy);
                                self.selected = Selected::Custom(self.mission.spawns.len() - 1);
                            }
                        }
                        Selected::Vanilla(slot) => {
                            let found = self
                                .stage
                                .as_ref()
                                .and_then(|s| s.vanilla_spawns.iter().find(|v| v.slot == slot).cloned());
                            if let Some(vs) = found {
                                self.clone_vanilla_to_custom(&vs);
                            }
                        }
                        _ => {}
                    }
                }
                if ui.small_button("Del").clicked() {
                    if let Selected::Custom(i) = self.selected {
                        if i < self.mission.spawns.len() {
                            self.mission.spawns.remove(i);
                            self.selected = if self.mission.spawns.is_empty() {
                                Selected::Player
                            } else {
                                Selected::Custom(i.saturating_sub(1))
                            };
                        }
                    }
                }
            });
            if self.mission.spawns.is_empty() {
                ui.label(
                    RichText::new("No custom spawns. Use Place Enemy or + Add.")
                        .small()
                        .color(Color32::GRAY),
                );
            } else {
                for i in 0..self.mission.spawns.len() {
                    let sp = &self.mission.spawns[i];
                    let tag = if let Some(t) = sp.template_slot {
                        format!("tmpl:{t}")
                    } else if let Some(s) = sp.slot {
                        format!("slot:{s}")
                    } else {
                        "auto".to_string()
                    };
                    let lbl = format!(
                        "#{} {} def={} HP={}",
                        i + 1,
                        tag,
                        sp.def.unwrap_or(-1),
                        sp.hp.unwrap_or(-1)
                    );
                    if ui
                        .selectable_label(self.selected == Selected::Custom(i), lbl)
                        .clicked()
                    {
                        self.selected = Selected::Custom(i);
                    }
                }
            }

            ui.separator();
            let v_spawns: Vec<VanillaSpawn> = self
                .stage
                .as_ref()
                .map(|s| s.vanilla_spawns.clone())
                .unwrap_or_default();
            ui.label(
                RichText::new(format!("VANILLA ({})", v_spawns.len()))
                    .small()
                    .color(Color32::GRAY),
            );
            for vs in &v_spawns {
                let ov_disabled = self
                    .get_override(vs.slot)
                    .and_then(|o| o.disabled)
                    .unwrap_or(false);
                let has_ov = self.get_override(vs.slot).is_some();
                let is_dim = self.mission.clear_vanilla_spawns || ov_disabled;
                ui.horizontal(|ui| {
                    let mut text = RichText::new(format!("S{} d={} HP={}", vs.slot, vs.def, vs.hp))
                        .monospace()
                        .small();
                    if is_dim {
                        text = text.color(Color32::from_gray(110));
                    } else if has_ov {
                        text = text.color(Color32::from_rgb(130, 180, 255));
                    }
                    if ui
                        .selectable_label(self.selected == Selected::Vanilla(vs.slot), text)
                        .clicked()
                    {
                        self.selected = Selected::Vanilla(vs.slot);
                    }
                    if ui.small_button("Clone").clicked() {
                        self.clone_vanilla_to_custom(vs);
                    }
                    if ui.small_button(if ov_disabled { "On" } else { "Off" }).clicked() {
                        let ov = self.ensure_override(vs.slot);
                        ov.disabled = if ov_disabled { None } else { Some(true) };
                        self.cleanup_empty_overrides();
                    }
                });
            }
        });
    }

    fn draw_right_panel(&mut self, ui: &mut egui::Ui) {
        ui.horizontal(|ui| {
            for (t, label) in [
                (InspectorTab::Entity, "Entity"),
                (InspectorTab::Mission, "Mission"),
                (InspectorTab::Briefing, "Briefing"),
                (InspectorTab::Save, "Save"),
            ] {
                if ui.selectable_label(self.tab == t, label).clicked() {
                    self.tab = t;
                }
            }
        });
        ui.separator();

        egui::ScrollArea::vertical().show(ui, |ui| match self.tab {
            InspectorTab::Entity => self.draw_entity_tab(ui),
            InspectorTab::Mission => self.draw_mission_tab(ui),
            InspectorTab::Briefing => self.draw_briefing_tab(ui),
            InspectorTab::Save => self.draw_save_tab(ui),
        });
    }

    fn draw_entity_tab(&mut self, ui: &mut egui::Ui) {
        match self.selected {
            Selected::Player => {
                ui.label(RichText::new("Player Spawn (slot 0)").strong());
                let ps = self.mission.player_spawn.get_or_insert_with(SpawnPose::default);
                ui.horizontal(|ui| {
                    ui.label("X");
                    ui.add(egui::DragValue::new(&mut ps.x).speed(10));
                    ui.label("Y (-up)");
                    ui.add(egui::DragValue::new(&mut ps.y).speed(10));
                    ui.label("Z");
                    ui.add(egui::DragValue::new(&mut ps.z).speed(10));
                });
                ui.horizontal(|ui| {
                    ui.label("Yaw (0-4095)");
                    ui.add(egui::DragValue::new(&mut ps.yaw).range(0..=4095));
                    ps.yaw &= 0xFFF;
                });
                let mut deg = yaw_to_deg(ps.yaw);
                if ui.add(egui::Slider::new(&mut deg, 0..=359).text("deg")).changed() {
                    ps.yaw = deg_to_yaw(deg);
                }
                ui.label(
                    RichText::new("AC1 coords: -Y is up. Forward is (-sin(yaw), cos(yaw)) in (X, Z).")
                        .small()
                        .color(Color32::GRAY),
                );
            }
            Selected::Custom(i) => {
                let tmpl_choices: Vec<(usize, i32, i32)> = self
                    .stage
                    .as_ref()
                    .map(|s| {
                        s.vanilla_spawns
                            .iter()
                            .map(|v| (v.slot, v.def, v.hp))
                            .collect()
                    })
                    .unwrap_or_default();
                let Some(sp) = self.mission.spawns.get_mut(i) else {
                    ui.label("No custom spawn selected.");
                    return;
                };
                ui.label(RichText::new(format!("Custom Spawn #{}", i + 1)).strong());
                ui.horizontal(|ui| {
                    ui.label("X");
                    ui.add(egui::DragValue::new(&mut sp.x).speed(10));
                    ui.label("Y (-up)");
                    ui.add(egui::DragValue::new(&mut sp.y).speed(10));
                    ui.label("Z");
                    ui.add(egui::DragValue::new(&mut sp.z).speed(10));
                });
                ui.horizontal(|ui| {
                    ui.label("Yaw (0-4095)");
                    ui.add(egui::DragValue::new(&mut sp.yaw).range(0..=4095));
                    sp.yaw &= 0xFFF;
                });
                let mut deg = yaw_to_deg(sp.yaw);
                if ui.add(egui::Slider::new(&mut deg, 0..=359).text("deg")).changed() {
                    sp.yaw = deg_to_yaw(deg);
                }

                ui.add_space(4.0);
                let tmpl_txt = sp
                    .template_slot
                    .map(|t| format!("Slot {t}"))
                    .unwrap_or_else(|| "None".to_string());
                ui.horizontal(|ui| {
                    ui.label("Template Slot");
                    egui::ComboBox::from_id_salt("sp_tmpl_slot")
                        .selected_text(tmpl_txt)
                        .show_ui(ui, |ui| {
                            if ui.selectable_label(sp.template_slot.is_none(), "None").clicked() {
                                sp.template_slot = None;
                            }
                            for (slot, def, hp) in &tmpl_choices {
                                let label = format!("Slot {slot} (def={def}, HP={hp})");
                                if ui
                                    .selectable_label(sp.template_slot == Some(*slot as i32), label)
                                    .clicked()
                                {
                                    sp.template_slot = Some(*slot as i32);
                                }
                            }
                        });
                });

                let mut def = sp.def.unwrap_or(-1);
                let mut forced_slot = sp.slot.unwrap_or(-1);
                let mut hp = sp.hp.unwrap_or(-1);
                let mut bounty = sp.bounty.unwrap_or(-1);
                egui::Grid::new("custom_spawn_grid").num_columns(2).show(ui, |ui| {
                    ui.label("Actor Def (-1 keep)");
                    if ui.add(egui::DragValue::new(&mut def).range(-1..=255)).changed() {
                        sp.def = if def >= 0 { Some(def) } else { None };
                    }
                    ui.end_row();
                    ui.label("Forced Slot (-1 auto)");
                    if ui.add(egui::DragValue::new(&mut forced_slot).range(-1..=255)).changed() {
                        sp.slot = if forced_slot >= 4 { Some(forced_slot) } else { None };
                    }
                    ui.end_row();
                    ui.label("HP (-1 keep)");
                    if ui.add(egui::DragValue::new(&mut hp).range(-1..=65535)).changed() {
                        sp.hp = if hp > 0 { Some(hp) } else { None };
                    }
                    ui.end_row();
                    ui.label("Bounty (-1 keep)");
                    if ui.add(egui::DragValue::new(&mut bounty).range(-1..=1_000_000)).changed() {
                        sp.bounty = if bounty >= 0 { Some(bounty) } else { None };
                    }
                    ui.end_row();
                });
                ui.checkbox(&mut sp.target, "Objective Target");
                ui.checkbox(&mut sp.always_active, "Always Active");
            }
            Selected::Vanilla(slot) => {
                let vs = self
                    .stage
                    .as_ref()
                    .and_then(|s| s.vanilla_spawns.iter().find(|v| v.slot == slot).cloned());
                let Some(vs) = vs else {
                    ui.label("Vanilla slot not found on this stage.");
                    return;
                };
                ui.horizontal(|ui| {
                    ui.label(RichText::new(format!("Vanilla Slot {slot}")).strong());
                    if ui.small_button("Reset Override").clicked() {
                        self.mission.overrides.retain(|o| o.slot != slot as i32);
                    }
                });
                ui.label(
                    RichText::new(format!(
                        "Base: def={}, HP={}, pos=({}, {}, {}), yaw={}",
                        vs.def, vs.hp, vs.x, vs.y, vs.z, vs.yaw
                    ))
                    .small()
                    .color(Color32::GRAY),
                );
                if ui.button("Clone to Custom Spawn").clicked() {
                    self.clone_vanilla_to_custom(&vs);
                    return;
                }
                ui.separator();

                let cur = self.get_override(slot).cloned();
                let mut disabled = cur.as_ref().and_then(|o| o.disabled).unwrap_or(false);
                let mut hp_on = cur.as_ref().and_then(|o| o.hp).is_some();
                let mut hp_val = cur.as_ref().and_then(|o| o.hp).unwrap_or(vs.hp);
                let mut scale_on = cur.as_ref().and_then(|o| o.hp_scale).is_some();
                let mut scale_val = cur.as_ref().and_then(|o| o.hp_scale).unwrap_or(1.0);
                let mut bounty_on = cur.as_ref().and_then(|o| o.bounty).is_some();
                let mut bounty_val = cur.as_ref().and_then(|o| o.bounty).unwrap_or(vs.bounty);
                let mut pos_on = cur
                    .as_ref()
                    .map(|o| o.x.is_some() || o.y.is_some() || o.z.is_some())
                    .unwrap_or(false);
                let mut px = cur.as_ref().and_then(|o| o.x).unwrap_or(vs.x);
                let mut py = cur.as_ref().and_then(|o| o.y).unwrap_or(vs.y);
                let mut pz = cur.as_ref().and_then(|o| o.z).unwrap_or(vs.z);
                let mut yaw_on = cur.as_ref().and_then(|o| o.yaw).is_some();
                let mut yaw_val = cur.as_ref().and_then(|o| o.yaw).unwrap_or(vs.yaw);
                let mut target_state: i32 = match cur.as_ref().and_then(|o| o.target) {
                    None => -1,
                    Some(true) => 1,
                    Some(false) => 0,
                };

                let mut changed = false;
                changed |= ui.checkbox(&mut disabled, "Disabled").changed();
                ui.horizontal(|ui| {
                    changed |= ui.checkbox(&mut hp_on, "HP").changed();
                    if hp_on {
                        changed |= ui.add(egui::DragValue::new(&mut hp_val).range(1..=65535)).changed();
                    }
                });
                ui.horizontal(|ui| {
                    changed |= ui.checkbox(&mut scale_on, "HP Scale").changed();
                    if scale_on {
                        changed |= ui
                            .add(egui::DragValue::new(&mut scale_val).speed(0.1).range(0.1..=20.0))
                            .changed();
                    }
                });
                ui.horizontal(|ui| {
                    changed |= ui.checkbox(&mut bounty_on, "Bounty").changed();
                    if bounty_on {
                        changed |= ui
                            .add(egui::DragValue::new(&mut bounty_val).range(0..=1_000_000))
                            .changed();
                    }
                });
                changed |= ui.checkbox(&mut pos_on, "Override Position").changed();
                if pos_on {
                    ui.horizontal(|ui| {
                        changed |= ui.add(egui::DragValue::new(&mut px).prefix("X ")).changed();
                        changed |= ui.add(egui::DragValue::new(&mut py).prefix("Y ")).changed();
                        changed |= ui.add(egui::DragValue::new(&mut pz).prefix("Z ")).changed();
                    });
                }
                ui.horizontal(|ui| {
                    changed |= ui.checkbox(&mut yaw_on, "Yaw").changed();
                    if yaw_on {
                        changed |= ui.add(egui::DragValue::new(&mut yaw_val).range(0..=4095)).changed();
                    }
                });
                ui.horizontal(|ui| {
                    ui.label("Target");
                    let t_label = match target_state {
                        1 => "Mark target",
                        0 => "Not target",
                        _ => "Default",
                    };
                    egui::ComboBox::from_id_salt("ov_target_combo")
                        .selected_text(t_label)
                        .show_ui(ui, |ui| {
                            changed |= ui.selectable_value(&mut target_state, -1, "Default").changed();
                            changed |= ui.selectable_value(&mut target_state, 1, "Mark target").changed();
                            changed |= ui.selectable_value(&mut target_state, 0, "Not target").changed();
                        });
                });

                if changed {
                    let ov = self.ensure_override(slot);
                    ov.disabled = if disabled { Some(true) } else { None };
                    ov.hp = if hp_on { Some(hp_val) } else { None };
                    ov.hp_scale = if scale_on { Some(scale_val) } else { None };
                    ov.bounty = if bounty_on { Some(bounty_val) } else { None };
                    if pos_on {
                        ov.x = Some(px);
                        ov.y = Some(py);
                        ov.z = Some(pz);
                    } else {
                        ov.x = None;
                        ov.y = None;
                        ov.z = None;
                    }
                    ov.yaw = if yaw_on { Some(yaw_val & 0xFFF) } else { None };
                    ov.target = match target_state {
                        1 => Some(true),
                        0 => Some(false),
                        _ => None,
                    };
                    self.cleanup_empty_overrides();
                }

                if self.mission.clear_vanilla_spawns {
                    ui.label(
                        RichText::new("clear_vanilla_spawns is enabled in Mission tab.")
                            .small()
                            .color(Color32::from_rgb(230, 175, 70)),
                    );
                }
            }
            Selected::Goal => {
                let mut remove = false;
                ui.horizontal(|ui| {
                    ui.label(RichText::new("Goal Box (AC1 coords)").strong());
                    if ui.small_button("Remove").clicked() {
                        remove = true;
                    }
                });
                if remove {
                    self.mission.objective.goal_box = None;
                    self.selected = Selected::Player;
                    return;
                }
                if let Some(gb) = &mut self.mission.objective.goal_box {
                    ui.label("Min");
                    ui.horizontal(|ui| {
                        ui.add(egui::DragValue::new(&mut gb.min[0]).prefix("X ").speed(10));
                        ui.add(egui::DragValue::new(&mut gb.min[1]).prefix("Y ").speed(10));
                        ui.add(egui::DragValue::new(&mut gb.min[2]).prefix("Z ").speed(10));
                    });
                    ui.label("Max");
                    ui.horizontal(|ui| {
                        ui.add(egui::DragValue::new(&mut gb.max[0]).prefix("X ").speed(10));
                        ui.add(egui::DragValue::new(&mut gb.max[1]).prefix("Y ").speed(10));
                        ui.add(egui::DragValue::new(&mut gb.max[2]).prefix("Z ").speed(10));
                    });
                } else {
                    ui.label("No goal box. Use Set Goal Box [4] and drag on stage.");
                }
            }
        }
    }

    fn draw_mission_tab(&mut self, ui: &mut egui::Ui) {
        let m = &mut self.mission;
        egui::Grid::new("mission_meta_grid").num_columns(2).show(ui, |ui| {
            ui.label("Mission ID");
            ui.text_edit_singleline(&mut m.id);
            ui.end_row();
            let tlen = m.title.len();
            let tlbl = RichText::new(format!("Title ({tlen}/27)")).color(if tlen > 27 {
                Color32::from_rgb(230, 175, 70)
            } else {
                ui.visuals().text_color()
            });
            ui.label(tlbl);
            ui.text_edit_singleline(&mut m.title);
            ui.end_row();
            ui.label("Client");
            ui.text_edit_singleline(&mut m.client);
            ui.end_row();
            ui.label("Advance (C)");
            ui.add(egui::DragValue::new(&mut m.advance).speed(500));
            ui.end_row();
            ui.label("Reward (C)");
            ui.add(egui::DragValue::new(&mut m.reward).speed(500));
            ui.end_row();
            ui.label("Rank Points");
            ui.add(egui::DragValue::new(&mut m.rank_points));
            ui.end_row();
            ui.label("Music (-1 def)");
            let mut music = m.music.unwrap_or(-1);
            if ui.add(egui::DragValue::new(&mut music).range(-1..=99)).changed() {
                m.music = if music >= 0 { Some(music) } else { None };
            }
            ui.end_row();
        });
        ui.checkbox(&mut m.repeatable, "Repeatable");
        ui.checkbox(&mut m.clear_vanilla_spawns, "Clear Vanilla Spawns");
        ui.checkbox(&mut m.skip_intro_carrier, "Skip Intro Carrier");

        ui.separator();
        ui.label(RichText::new("Unlock").strong());
        egui::ComboBox::from_id_salt("unlock_type_combo")
            .selected_text(&m.unlock.unlock_type)
            .show_ui(ui, |ui| {
                for u in [
                    "always",
                    "after_mission",
                    "after_custom_mission",
                    "final_complete",
                    "sorties",
                ] {
                    if ui
                        .selectable_label(m.unlock.unlock_type == u, u)
                        .clicked()
                    {
                        m.unlock.unlock_type = u.to_string();
                        m.unlock.mission = None;
                        m.unlock.mission_key = None;
                        m.unlock.sorties = None;
                    }
                }
            });
        match m.unlock.unlock_type.as_str() {
            "after_mission" => {
                let mut v = m.unlock.mission.unwrap_or(0);
                ui.horizontal(|ui| {
                    ui.label("Vanilla ID");
                    ui.add(egui::DragValue::new(&mut v).range(0..=99));
                });
                m.unlock.mission = Some(v);
            }
            "after_custom_mission" => {
                let k = m.unlock.mission_key.get_or_insert_with(String::new);
                ui.horizontal(|ui| {
                    ui.label("Mission Key");
                    ui.text_edit_singleline(k);
                });
            }
            "sorties" => {
                let mut s = m.unlock.sorties.unwrap_or(1);
                ui.horizontal(|ui| {
                    ui.label("Sorties");
                    ui.add(egui::DragValue::new(&mut s).range(1..=999));
                });
                m.unlock.sorties = Some(s);
            }
            _ => {}
        }

        ui.separator();
        ui.label(RichText::new("Objective").strong());
        egui::ComboBox::from_id_salt("obj_type_combo")
            .selected_text(&m.objective.obj_type)
            .show_ui(ui, |ui| {
                for o in [
                    "vanilla",
                    "eliminate_targets",
                    "eliminate_all",
                    "survive",
                    "reach_goal",
                ] {
                    if ui.selectable_label(m.objective.obj_type == o, o).clicked() {
                        m.objective.obj_type = o.to_string();
                    }
                }
            });
        let mut tlimit = m.objective.time_limit_sec.unwrap_or(0);
        ui.horizontal(|ui| {
            ui.label("Time Limit (s)");
            if ui.add(egui::DragValue::new(&mut tlimit).range(0..=3600)).changed() {
                m.objective.time_limit_sec = if tlimit > 0 { Some(tlimit) } else { None };
            }
        });
        let mut req_t = m.objective.require_targets_cleared.unwrap_or(false);
        if ui
            .checkbox(&mut req_t, "Require Targets Cleared (reach_goal)")
            .changed()
        {
            m.objective.require_targets_cleared = if req_t { Some(true) } else { None };
        }

        ui.separator();
        ui.label(RichText::new("Rewards (Optional)").strong());
        let mut rpart = m.reward_part.clone().unwrap_or_default();
        ui.horizontal(|ui| {
            ui.label("Reward Part");
            if ui.text_edit_singleline(&mut rpart).changed() {
                m.reward_part = if rpart.trim().is_empty() {
                    None
                } else {
                    Some(rpart.trim().to_string())
                };
            }
        });
        let mut mail_id = m.reward_mail.as_ref().map(|r| r.id.clone()).unwrap_or_default();
        let mut mail_subj = m
            .reward_mail
            .as_ref()
            .map(|r| r.subject.clone())
            .unwrap_or_default();
        let mut mail_body = m
            .reward_mail
            .as_ref()
            .map(|r| r.body.clone())
            .unwrap_or_default();
        let mut mail_changed = false;
        ui.horizontal(|ui| {
            ui.label("Mail ID");
            mail_changed |= ui.text_edit_singleline(&mut mail_id).changed();
        });
        ui.horizontal(|ui| {
            ui.label("Mail Subject");
            mail_changed |= ui.text_edit_singleline(&mut mail_subj).changed();
        });
        ui.label("Mail Body");
        mail_changed |= ui
            .add(egui::TextEdit::multiline(&mut mail_body).desired_rows(3))
            .changed();
        if mail_changed {
            if mail_id.trim().is_empty() {
                m.reward_mail = None;
            } else {
                let subj = if mail_subj.is_empty() {
                    m.title.clone()
                } else {
                    mail_subj
                };
                m.reward_mail = Some(RewardMail {
                    id: mail_id.trim().to_string(),
                    header: subj.clone(),
                    subject: subj,
                    body: mail_body,
                });
            }
        }
    }

    fn draw_briefing_tab(&mut self, ui: &mut egui::Ui) {
        ui.horizontal(|ui| {
            ui.label(RichText::new(format!("Briefing Pages ({})", self.mission.briefing.len())).strong());
            if ui.small_button("+ Page").clicked() && self.mission.briefing.len() < 8 {
                self.mission.briefing.push(String::new());
            }
        });
        let mut op: Option<(usize, &str)> = None;
        let count = self.mission.briefing.len();
        for i in 0..count {
            let blen = self.mission.briefing[i].len();
            ui.group(|ui| {
                ui.horizontal(|ui| {
                    let bcol = if blen > 254 {
                        Color32::from_rgb(230, 95, 95)
                    } else {
                        Color32::GRAY
                    };
                    ui.label(RichText::new(format!("Page {} ({blen}/254 bytes)", i + 1)).color(bcol));
                    if ui.add_enabled(i > 0, egui::Button::new("Up").small()).clicked() {
                        op = Some((i, "up"));
                    }
                    if ui
                        .add_enabled(i + 1 < count, egui::Button::new("Dn").small())
                        .clicked()
                    {
                        op = Some((i, "dn"));
                    }
                    if ui.small_button("Del").clicked() {
                        op = Some((i, "del"));
                    }
                });
                ui.add(
                    egui::TextEdit::multiline(&mut self.mission.briefing[i])
                        .desired_rows(4)
                        .desired_width(f32::INFINITY)
                        .font(egui::TextStyle::Monospace),
                );
            });
        }
        if let Some((i, action)) = op {
            match action {
                "up" if i > 0 => self.mission.briefing.swap(i - 1, i),
                "dn" if i + 1 < self.mission.briefing.len() => self.mission.briefing.swap(i, i + 1),
                "del" => {
                    self.mission.briefing.remove(i);
                }
                _ => {}
            }
        }
        ui.label(
            RichText::new("Each AC1 briefing page fits 254 bytes after formatting.")
                .small()
                .color(Color32::GRAY),
        );
    }

    fn draw_save_tab(&mut self, ui: &mut egui::Ui) {
        ui.label(RichText::new("Mod Output").strong());
        ui.label(
            RichText::new(format!("Mods dir: {}", self.mods_dir.display()))
                .small()
                .color(Color32::GRAY),
        );
        egui::Grid::new("save_meta_grid").num_columns(2).show(ui, |ui| {
            ui.label("Mod ID");
            ui.text_edit_singleline(&mut self.mod_meta.mod_id);
            ui.end_row();
            ui.label("Mod Name");
            ui.text_edit_singleline(&mut self.mod_meta.mod_name);
            ui.end_row();
            ui.label("Author");
            ui.text_edit_singleline(&mut self.mod_meta.mod_author);
            ui.end_row();
        });
        ui.label("Description");
        ui.add(
            egui::TextEdit::multiline(&mut self.mod_meta.mod_description)
                .desired_rows(2)
                .desired_width(f32::INFINITY),
        );
        ui.checkbox(&mut self.mod_meta.overwrite_manifest, "Overwrite existing mod.json");

        ui.add_space(6.0);
        if ui
            .add_sized([ui.available_width(), 28.0], egui::Button::new("Save Mod to Disk"))
            .clicked()
        {
            match save_mission_to_mod(&self.mods_dir, &self.mod_meta, &self.mission) {
                Ok((mpath, _)) => {
                    self.refresh_discovered();
                    self.set_status(format!("Saved: {}", mpath.display()));
                }
                Err(e) => self.set_error(e),
            }
        }
        if ui
            .add_sized([ui.available_width(), 24.0], egui::Button::new("Save JSON As..."))
            .clicked()
        {
            let default_name = format!("{}.json", self.mission.id);
            if let Some(path) = rfd::FileDialog::new()
                .set_title("Save Mission JSON")
                .set_file_name(&default_name)
                .add_filter("JSON", &["json"])
                .save_file()
            {
                match serde_json::to_string_pretty(&self.mission) {
                    Ok(json) => match std::fs::write(&path, format!("{json}\n")) {
                        Ok(()) => self.set_status(format!("Saved JSON: {}", path.display())),
                        Err(e) => self.set_error(format!("Write failed: {e}")),
                    },
                    Err(e) => self.set_error(format!("Serialize failed: {e}")),
                }
            }
        }

        ui.separator();
        ui.label(RichText::new("TrenchBroom Export").strong());
        ui.horizontal(|ui| {
            ui.label("Coord Scale");
            ui.add(egui::DragValue::new(&mut self.export_scale).speed(0.5).range(0.5..=64.0));
        });
        ui.checkbox(&mut self.export_include_preview, "Include ac1_stage_preview");
        ui.checkbox(&mut self.export_save_to_mod, "Also save to mod maps/");

        if ui
            .add_sized([ui.available_width(), 26.0], egui::Button::new("Export TrenchBroom .map"))
            .clicked()
        {
            let map_text = export_mission_to_tb_map(
                &self.mission,
                self.export_scale,
                self.export_include_preview,
            );
            let mut saved_msg = None;
            if self.export_save_to_mod {
                let mod_id = self.mod_meta.mod_id.trim();
                let mid = self.mission.id.trim();
                if let (Ok(()), Ok(())) = (validate_safe_id(mod_id), validate_safe_id(mid)) {
                    let maps_dir = self.mods_dir.join(mod_id).join("maps");
                    let out = maps_dir.join(format!("{mid}.map"));
                    if std::fs::create_dir_all(&maps_dir).is_ok()
                        && std::fs::write(&out, &map_text).is_ok()
                    {
                        saved_msg = Some(out.display().to_string());
                    }
                }
            }
            if let Some(p) = saved_msg {
                self.set_status(format!("Exported: {p}"));
            } else {
                let default_name = format!("{}.map", self.mission.id);
                if let Some(path) = rfd::FileDialog::new()
                    .set_title("Export TrenchBroom .map")
                    .set_file_name(&default_name)
                    .add_filter("TrenchBroom Map", &["map"])
                    .save_file()
                {
                    match std::fs::write(&path, &map_text) {
                        Ok(()) => self.set_status(format!("Exported: {}", path.display())),
                        Err(e) => self.set_error(format!("Write failed: {e}")),
                    }
                }
            }
        }
    }

    fn draw_viewport(&mut self, ui: &mut egui::Ui) {
        let avail = ui.available_size();
        let (rect, response) = ui.allocate_exact_size(avail, egui::Sense::click_and_drag());
        if rect.width() < 2.0 || rect.height() < 2.0 {
            return;
        }

        let vp = camera_vp(&self.cam, rect.width(), rect.height());
        let max_y = self.max_viewer_y();

        // Handle scroll zoom
        if response.hovered() {
            let scroll_y = ui.input(|i| i.raw_scroll_delta.y);
            if scroll_y.abs() > 0.1 {
                let f = if scroll_y > 0.0 { 0.89 } else { 1.12 };
                if self.cam.top_down {
                    self.cam.ortho_scale = (self.cam.ortho_scale * f).clamp(400.0, 100_000.0);
                } else {
                    self.cam.dist = (self.cam.dist * f).clamp(200.0, 120_000.0);
                }
            }
        }

        // Pointer interactions
        let pointer_pos = response.interact_pointer_pos().or_else(|| response.hover_pos());
        let shift = ui.input(|i| i.modifiers.shift);
        let primary_down = ui.input(|i| i.pointer.primary_down());
        let primary_pressed = response.clicked_by(egui::PointerButton::Primary)
            || (response.drag_started_by(egui::PointerButton::Primary));
        let sec_started = response.drag_started_by(egui::PointerButton::Secondary);
        let mid_started = response.drag_started_by(egui::PointerButton::Middle);

        if let Some(pos) = pointer_pos {
            let ray = screen_to_ray(vp, pos, rect);

            if sec_started || mid_started {
                if mid_started || shift || self.cam.top_down {
                    self.drag = Some(DragMode::Pan {
                        start_pos: pos,
                        start_target: self.cam.target,
                    });
                } else {
                    self.drag = Some(DragMode::Orbit {
                        start_pos: pos,
                        start_yaw: self.cam.yaw,
                        start_pitch: self.cam.pitch,
                    });
                }
            } else if primary_pressed {
                match self.tool {
                    Tool::PlaceEnemy | Tool::SetPlayer => {
                        let fallback_y = self
                            .mission
                            .player_spawn
                            .as_ref()
                            .map(|p| p.y)
                            .unwrap_or(0);
                        let hit = ray.and_then(|(o, d)| {
                            self.stage
                                .as_ref()
                                .and_then(|st| raycast_stage(o, d, &st.triangles_viewer, max_y))
                                .or_else(|| ray_plane_ac1_y(o, d, fallback_y))
                        });
                        if let Some(h) = hit {
                            if self.tool == Tool::SetPlayer {
                                let yaw = self.mission.player_spawn.as_ref().map(|p| p.yaw).unwrap_or(0);
                                self.mission.player_spawn = Some(SpawnPose {
                                    x: h[0],
                                    y: h[1],
                                    z: h[2],
                                    yaw,
                                });
                                self.selected = Selected::Player;
                            } else {
                                let tmpl = self.stage.as_ref().and_then(|s| s.vanilla_spawns.first());
                                self.mission.spawns.push(CustomSpawn {
                                    x: h[0],
                                    y: h[1],
                                    z: h[2],
                                    yaw: 0,
                                    target: true,
                                    always_active: true,
                                    slot: None,
                                    template_slot: tmpl.map(|t| t.slot as i32),
                                    def: tmpl.map(|t| t.def).or(Some(1)),
                                    hp: tmpl.map(|t| t.hp).or(Some(1600)),
                                    bounty: tmpl.map(|t| t.bounty).or(Some(1600)),
                                });
                                self.selected = Selected::Custom(self.mission.spawns.len() - 1);
                            }
                        }
                    }
                    Tool::SetGoal => {
                        let fallback_y = self
                            .mission
                            .player_spawn
                            .as_ref()
                            .map(|p| p.y)
                            .unwrap_or(0);
                        if let Some(h) = ray.and_then(|(o, d)| {
                            self.stage
                                .as_ref()
                                .and_then(|st| raycast_stage(o, d, &st.triangles_viewer, max_y))
                                .or_else(|| ray_plane_ac1_y(o, d, fallback_y))
                        }) {
                            self.drag = Some(DragMode::GoalDrag {
                                start_ac1: h,
                                cur_ac1: h,
                            });
                        }
                    }
                    Tool::Select => {
                        let markers = self.marker_screen_list(vp, rect);
                        let mut best: Option<(Selected, f32, i32)> = None;
                        for (sel, sp, _z, _x, y, _zz, _yaw) in markers {
                            let d = sp.distance(pos);
                            if d < 14.0 && best.map_or(true, |b| d < b.1) {
                                best = Some((sel, d, y));
                            }
                        }
                        if let Some((sel, _, start_y)) = best {
                            self.selected = sel;
                            if matches!(sel, Selected::Player | Selected::Custom(_)) {
                                self.drag = Some(DragMode::MoveEntity {
                                    target: sel,
                                    start_pos: pos,
                                    start_y,
                                });
                            }
                        } else if self.cam.top_down {
                            self.drag = Some(DragMode::Pan {
                                start_pos: pos,
                                start_target: self.cam.target,
                            });
                        } else {
                            self.drag = Some(DragMode::Orbit {
                                start_pos: pos,
                                start_yaw: self.cam.yaw,
                                start_pitch: self.cam.pitch,
                            });
                        }
                    }
                }
            }

            if let Some(drag) = self.drag.clone() {
                match drag {
                    DragMode::Orbit {
                        start_pos,
                        start_yaw,
                        start_pitch,
                    } => {
                        self.cam.yaw = start_yaw - (pos.x - start_pos.x) * 0.008;
                        self.cam.pitch =
                            (start_pitch + (pos.y - start_pos.y) * 0.008).clamp(-1.5, 1.5);
                    }
                    DragMode::Pan {
                        start_pos,
                        start_target,
                    } => {
                        let dx = pos.x - start_pos.x;
                        let dy = pos.y - start_pos.y;
                        if self.cam.top_down {
                            let scale = self.cam.ortho_scale / rect.height().max(1.0);
                            self.cam.target = [
                                start_target[0] - dx * scale,
                                start_target[1],
                                start_target[2] - dy * scale,
                            ];
                        } else {
                            let scale = self.cam.dist * 0.0014;
                            let rx = self.cam.yaw.cos();
                            let rz = -self.cam.yaw.sin();
                            let fx = -self.cam.yaw.sin();
                            let fz = -self.cam.yaw.cos();
                            self.cam.target = [
                                start_target[0] - dx * scale * rx + dy * scale * fx,
                                start_target[1],
                                start_target[2] - dx * scale * rz + dy * scale * fz,
                            ];
                        }
                    }
                    DragMode::MoveEntity {
                        target,
                        start_pos,
                        start_y,
                    } => {
                        if shift {
                            let ny = start_y + ((pos.y - start_pos.y) * 8.0).round() as i32;
                            match target {
                                Selected::Player => {
                                    if let Some(ps) = &mut self.mission.player_spawn {
                                        ps.y = ny;
                                    }
                                }
                                Selected::Custom(i) => {
                                    if let Some(sp) = self.mission.spawns.get_mut(i) {
                                        sp.y = ny;
                                    }
                                }
                                _ => {}
                            }
                        } else if let Some((o, d)) = ray {
                            let cur_y = match target {
                                Selected::Player => {
                                    self.mission.player_spawn.as_ref().map(|p| p.y).unwrap_or(start_y)
                                }
                                Selected::Custom(i) => {
                                    self.mission.spawns.get(i).map(|s| s.y).unwrap_or(start_y)
                                }
                                _ => start_y,
                            };
                            if let Some(h) = ray_plane_ac1_y(o, d, cur_y) {
                                match target {
                                    Selected::Player => {
                                        if let Some(ps) = &mut self.mission.player_spawn {
                                            ps.x = h[0];
                                            ps.z = h[2];
                                        }
                                    }
                                    Selected::Custom(i) => {
                                        if let Some(sp) = self.mission.spawns.get_mut(i) {
                                            sp.x = h[0];
                                            sp.z = h[2];
                                        }
                                    }
                                    _ => {}
                                }
                            }
                        }
                    }
                    DragMode::GoalDrag { start_ac1, .. } => {
                        if let Some(h) = ray.and_then(|(o, d)| {
                            self.stage
                                .as_ref()
                                .and_then(|st| raycast_stage(o, d, &st.triangles_viewer, max_y))
                                .or_else(|| ray_plane_ac1_y(o, d, start_ac1[1]))
                        }) {
                            self.drag = Some(DragMode::GoalDrag {
                                start_ac1,
                                cur_ac1: h,
                            });
                        }
                    }
                }
            } else if self.tool != Tool::Select {
                self.hover_ac1 = ray.and_then(|(o, d)| {
                    self.stage
                        .as_ref()
                        .and_then(|st| raycast_stage(o, d, &st.triangles_viewer, max_y))
                });
            }
        }

        if response.drag_stopped() || (!primary_down && !ui.input(|i| i.pointer.secondary_down() || i.pointer.middle_down())) {
            if let Some(DragMode::GoalDrag { start_ac1, cur_ac1 }) = self.drag.take() {
                self.mission.objective.goal_box = Some(GoalBox {
                    min: [
                        start_ac1[0].min(cur_ac1[0]) - 64,
                        start_ac1[1].min(cur_ac1[1]) - 400,
                        start_ac1[2].min(cur_ac1[2]) - 64,
                    ],
                    max: [
                        start_ac1[0].max(cur_ac1[0]) + 64,
                        start_ac1[1].max(cur_ac1[1]) + 40,
                        start_ac1[2].max(cur_ac1[2]) + 64,
                    ],
                });
                self.selected = Selected::Goal;
            } else {
                self.drag = None;
            }
        }

        // Solid backdrop behind GL draw
        let painter = ui.painter_at(rect);
        painter.rect_filled(rect, 0.0, Color32::from_rgb(17, 19, 24));

        // 3D GL stage callback
        if let Some(stage_arc) = self.stage.clone() {
            let renderer_arc = Arc::clone(&self.gl_renderer);
            let rev = self.stage_revision;
            let wire = self.wireframe;
            let callback = egui::PaintCallback {
                rect,
                callback: Arc::new(egui_glow::CallbackFn::new(move |_info, painter| {
                    let gl = painter.gl();
                    if let Ok(mut guard) = renderer_arc.lock() {
                        if let Some(r) = guard.as_mut() {
                            if r.uploaded_revision != rev {
                                r.upload_stage(gl, &stage_arc, rev);
                            }
                            r.paint(gl, &vp, max_y, wire);
                        }
                    }
                })),
            };
            painter.add(callback);
        }

        // Origin axes
        if let Some(o0) = project_to_screen(vp, [0.0, 0.0, 0.0], rect) {
            let p0 = Pos2::new(o0[0], o0[1]);
            for (tip, col, lbl) in [
                ([400.0, 0.0, 0.0], Color32::from_rgb(224, 93, 93), "+X"),
                ([0.0, 400.0, 0.0], Color32::from_rgb(56, 193, 114), "-Y(up)"),
                ([0.0, 0.0, 400.0], Color32::from_rgb(76, 141, 255), "+Z"),
            ] {
                if let Some(tp) = project_to_screen(vp, tip, rect) {
                    let p1 = Pos2::new(tp[0], tp[1]);
                    painter.line_segment([p0, p1], Stroke::new(1.2_f32, col));
                    painter.text(p1 + Vec2::new(2.0, 0.0), egui::Align2::LEFT_CENTER, lbl, egui::FontId::monospace(10.0), col);
                }
            }
        }

        // Goal box wireframe
        if let Some(gb) = &self.mission.objective.goal_box {
            self.draw_goal_box(&painter, vp, rect, gb, self.selected == Selected::Goal);
        }
        if let Some(DragMode::GoalDrag { start_ac1, cur_ac1 }) = &self.drag {
            let preview = GoalBox {
                min: [
                    start_ac1[0].min(cur_ac1[0]),
                    start_ac1[1].min(cur_ac1[1]) - 400,
                    start_ac1[2].min(cur_ac1[2]),
                ],
                max: [
                    start_ac1[0].max(cur_ac1[0]),
                    start_ac1[1].max(cur_ac1[1]) + 40,
                    start_ac1[2].max(cur_ac1[2]),
                ],
            };
            self.draw_goal_box(&painter, vp, rect, &preview, true);
        }

        // Entity markers sorted far-to-near
        let mut markers = self.marker_screen_list(vp, rect);
        markers.sort_by(|a, b| b.2.partial_cmp(&a.2).unwrap_or(std::cmp::Ordering::Equal));
        for (sel, sp, _z, x, y, z, yaw) in markers {
            let is_sel = self.selected == sel;
            let (fx, fz) = ac1_forward_xz(yaw);
            let tip_v = ac1_to_viewer(
                x + (fx * 320.0).round() as i32,
                y,
                z + (fz * 320.0).round() as i32,
            );
            let tip_pos = project_to_screen(vp, tip_v, rect).map(|p| Pos2::new(p[0], p[1]));

            match sel {
                Selected::Player => {
                    let col = Color32::from_rgb(56, 193, 114);
                    if let Some(tp) = tip_pos {
                        Self::draw_arrow(&painter, sp, tp, col, if is_sel { 2.5 } else { 1.8 });
                    }
                    let r = if is_sel { 8.5 } else { 7.0 };
                    let pts = vec![
                        sp + Vec2::new(0.0, -r),
                        sp + Vec2::new(r, 0.0),
                        sp + Vec2::new(0.0, r),
                        sp + Vec2::new(-r, 0.0),
                    ];
                    let stroke = Stroke::new(if is_sel { 2.2_f32 } else { 1.4_f32 }, if is_sel { Color32::WHITE } else { Color32::from_rgb(12, 36, 22) });
                    painter.add(egui::Shape::convex_polygon(pts, col, stroke));
                    painter.text(sp + Vec2::new(10.0, 0.0), egui::Align2::LEFT_CENTER, "P", egui::FontId::monospace(11.0), Color32::from_rgb(168, 245, 199));
                }
                Selected::Custom(i) => {
                    let is_target = self.mission.spawns.get(i).map(|s| s.target).unwrap_or(true);
                    let col = Color32::from_rgb(217, 78, 78);
                    if let Some(tp) = tip_pos {
                        Self::draw_arrow(&painter, sp, tp, col, if is_sel { 2.5 } else { 1.5 });
                    }
                    let r = if is_sel { 8.0 } else { 6.5 };
                    let stroke_col = if is_sel {
                        Color32::WHITE
                    } else if is_target {
                        Color32::from_rgb(255, 210, 122)
                    } else {
                        Color32::from_rgb(35, 12, 12)
                    };
                    painter.circle(sp, r, col, Stroke::new(if is_sel { 2.4_f32 } else { 1.8_f32 }, stroke_col));
                    painter.text(
                        sp + Vec2::new(9.0, 0.0),
                        egui::Align2::LEFT_CENTER,
                        format!("{}", i + 1),
                        egui::FontId::monospace(10.5),
                        Color32::WHITE,
                    );
                }
                Selected::Vanilla(slot) => {
                    let ov = self.get_override(slot);
                    let disabled = self.mission.clear_vanilla_spawns
                        || ov.and_then(|o| o.disabled).unwrap_or(false);
                    let col = if disabled {
                        Color32::from_rgba_unmultiplied(110, 118, 130, 120)
                    } else {
                        Color32::from_rgb(226, 164, 59)
                    };
                    let arrow_col = if ov.is_some() {
                        Color32::from_rgb(76, 141, 255)
                    } else {
                        col
                    };
                    if let Some(tp) = tip_pos {
                        Self::draw_arrow(&painter, sp, tp, arrow_col, 1.2);
                    }
                    let r = if is_sel { 6.5 } else { 5.0 };
                    let srect = Rect::from_center_size(sp, Vec2::splat(r * 2.0));
                    let stroke_col = if is_sel {
                        Color32::WHITE
                    } else if ov.is_some() {
                        Color32::from_rgb(76, 141, 255)
                    } else {
                        Color32::from_rgb(34, 26, 10)
                    };
                    painter.rect(srect, 1.0, col, Stroke::new(if is_sel { 2.2_f32 } else { 1.3_f32 }, stroke_col));
                    painter.text(
                        sp + Vec2::new(7.0, 0.0),
                        egui::Align2::LEFT_CENTER,
                        format!("S{slot}"),
                        egui::FontId::monospace(10.0),
                        if disabled { Color32::from_gray(150) } else { Color32::from_rgb(245, 207, 132) },
                    );
                }
                Selected::Goal => {}
            }
        }

        // Hover ring for placement tools
        if self.tool != Tool::Select {
            if let Some(h) = self.hover_ac1 {
                if let Some(hp) = project_to_screen(vp, ac1_to_viewer(h[0], h[1], h[2]), rect) {
                    let c = match self.tool {
                        Tool::SetPlayer => Color32::from_rgb(56, 193, 114),
                        Tool::SetGoal => Color32::from_rgb(58, 196, 216),
                        _ => Color32::from_rgb(255, 138, 138),
                    };
                    painter.circle_stroke(Pos2::new(hp[0], hp[1]), 8.0, Stroke::new(1.5_f32, c));
                }
            }
        }
    }

    fn draw_arrow(painter: &egui::Painter, p0: Pos2, p1: Pos2, col: Color32, width: f32) {
        painter.line_segment([p0, p1], Stroke::new(width, col));
        let d = p1 - p0;
        let len = d.length();
        if len < 4.0 {
            return;
        }
        let dir = d / len;
        let perp = Vec2::new(-dir.y, dir.x);
        let head = 6.0;
        let pts = vec![p1, p1 - dir * head + perp * 3.5, p1 - dir * head - perp * 3.5];
        painter.add(egui::Shape::convex_polygon(pts, col, Stroke::NONE));
    }

    fn draw_goal_box(
        &self,
        painter: &egui::Painter,
        vp: [f32; 16],
        rect: Rect,
        gb: &GoalBox,
        selected: bool,
    ) {
        let mn = gb.min;
        let mx = gb.max;
        let corners = [
            ac1_to_viewer(mn[0], mn[1], mn[2]),
            ac1_to_viewer(mx[0], mn[1], mn[2]),
            ac1_to_viewer(mx[0], mn[1], mx[2]),
            ac1_to_viewer(mn[0], mn[1], mx[2]),
            ac1_to_viewer(mn[0], mx[1], mn[2]),
            ac1_to_viewer(mx[0], mx[1], mn[2]),
            ac1_to_viewer(mx[0], mx[1], mx[2]),
            ac1_to_viewer(mn[0], mx[1], mx[2]),
        ]
        .map(|c| project_to_screen(vp, c, rect).map(|p| Pos2::new(p[0], p[1])));
        let edges = [
            (0, 1), (1, 2), (2, 3), (3, 0),
            (4, 5), (5, 6), (6, 7), (7, 4),
            (0, 4), (1, 5), (2, 6), (3, 7),
        ];
        let col = if selected {
            Color32::from_rgb(140, 242, 255)
        } else {
            Color32::from_rgb(58, 196, 216)
        };
        let stroke = Stroke::new(if selected { 2.2_f32 } else { 1.4_f32 }, col);
        for (a, b) in edges {
            if let (Some(pa), Some(pb)) = (corners[a], corners[b]) {
                painter.line_segment([pa, pb], stroke);
            }
        }
        if let Some(cp) = project_to_screen(
            vp,
            ac1_to_viewer(
                (mn[0] + mx[0]) / 2,
                (mn[1] + mx[1]) / 2,
                (mn[2] + mx[2]) / 2,
            ),
            rect,
        ) {
            painter.text(
                Pos2::new(cp[0] + 6.0, cp[1] - 4.0),
                egui::Align2::LEFT_CENTER,
                "GOAL",
                egui::FontId::monospace(11.0),
                col,
            );
        }
    }
}

impl eframe::App for EditorApp {
    fn update(&mut self, ctx: &egui::Context, _frame: &mut eframe::Frame) {
        if !ctx.wants_keyboard_input() {
            ctx.input(|i| {
                if i.key_pressed(egui::Key::Num1) {
                    self.tool = Tool::Select;
                } else if i.key_pressed(egui::Key::Num2) {
                    self.tool = Tool::PlaceEnemy;
                } else if i.key_pressed(egui::Key::Num3) {
                    self.tool = Tool::SetPlayer;
                } else if i.key_pressed(egui::Key::Num4) {
                    self.tool = Tool::SetGoal;
                } else if i.key_pressed(egui::Key::R) {
                    self.reset_camera();
                } else if i.key_pressed(egui::Key::F) {
                    self.focus_selected();
                }
            });
        }

        egui::TopBottomPanel::top("top_bar").show(ctx, |ui| self.draw_top_bar(ui));
        egui::TopBottomPanel::bottom("status_bar").show(ctx, |ui| {
            ui.horizontal(|ui| {
                if let Some(st) = &self.stage {
                    ui.monospace(format!(
                        "Stage {}: {} | {} faces ({} tris)",
                        st.id,
                        st.name,
                        st.face_count,
                        st.triangles_viewer.len()
                    ));
                } else {
                    ui.monospace("No stage loaded");
                }
                ui.separator();
                if let Some(h) = self.hover_ac1 {
                    ui.monospace(format!("Cursor AC1: ({}, {}, {})", h[0], h[1], h[2]));
                    ui.separator();
                }
                let col = if self.status_is_error {
                    Color32::from_rgb(235, 100, 100)
                } else {
                    Color32::from_gray(180)
                };
                ui.label(RichText::new(&self.status).monospace().small().color(col));
            });
        });
        egui::SidePanel::left("left_panel")
            .default_width(250.0)
            .resizable(true)
            .show(ctx, |ui| self.draw_left_panel(ui));
        egui::SidePanel::right("right_panel")
            .default_width(305.0)
            .resizable(true)
            .show(ctx, |ui| self.draw_right_panel(ui));
        egui::CentralPanel::default()
            .frame(egui::Frame::none())
            .show(ctx, |ui| self.draw_viewport(ui));
    }

    fn on_exit(&mut self, gl: Option<&glow::Context>) {
        if let Some(gl) = gl {
            if let Ok(mut guard) = self.gl_renderer.lock() {
                if let Some(r) = guard.take() {
                    r.destroy(gl);
                }
            }
        }
    }
}

fn parse_cli_args() -> (PathBuf, PathBuf, Vec<PathBuf>) {
    let mut assets = None;
    let mut mods = None;
    let mut args = std::env::args().skip(1);
    while let Some(arg) = args.next() {
        match arg.as_str() {
            "--assets" => assets = args.next().map(PathBuf::from),
            "--mods-dir" => mods = args.next().map(PathBuf::from),
            "--help" | "-h" => {
                println!("Usage: ac1-mission-editor [--assets <dir>] [--mods-dir <dir>]");
                std::process::exit(0);
            }
            _ => {}
        }
    }

    let assets_dir = assets.unwrap_or_else(|| {
        let p = PathBuf::from("assets/ac1");
        if p.is_dir() {
            p
        } else {
            PathBuf::from("../assets/ac1")
        }
    });
    let mods_dir = mods.unwrap_or_else(|| {
        if Path::new("examples/mods").is_dir() {
            PathBuf::from("examples/mods")
        } else if Path::new("mods").is_dir() {
            PathBuf::from("mods")
        } else {
            PathBuf::from("examples/mods")
        }
    });
    let mut extra = Vec::new();
    if Path::new("examples/mods").is_dir() {
        extra.push(PathBuf::from("examples/mods"));
    }
    (assets_dir, mods_dir, extra)
}

fn main() -> eframe::Result<()> {
    let (assets_dir, mods_dir, extra_roots) = parse_cli_args();
    let options = eframe::NativeOptions {
        viewport: egui::ViewportBuilder::default()
            .with_title("AC1 Mission Remix Editor")
            .with_inner_size([1280.0, 800.0])
            .with_min_inner_size([960.0, 600.0]),
        depth_buffer: 24,
        ..Default::default()
    };
    eframe::run_native(
        "AC1 Mission Remix Editor",
        options,
        Box::new(move |cc| {
            let mut visuals = egui::Visuals::dark();
            visuals.window_fill = Color32::from_rgb(24, 27, 32);
            visuals.panel_fill = Color32::from_rgb(24, 27, 32);
            cc.egui_ctx.set_visuals(visuals);
            Ok(Box::new(EditorApp::new(cc, assets_dir, mods_dir, extra_roots)))
        }),
    )
}
