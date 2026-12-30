use std::path::{Path, PathBuf};
use std::sync::{Arc, Mutex};
use std::thread;

use eframe::egui;

use crate::disc::{extract_chd_to_cue_bin, inspect_chd, ChdExtractResult, ChdSummary};
use crate::extract::{
    default_out_dir, find_disc_in_dir, inspect_disc, run_extract, DiscSummary, ExtractOptions,
    ExtractResult,
};
use crate::mods::ModManager;
use crate::undub::{inspect_voice_disc, run_install_undub, UndubOptions, UndubResult, VoiceDiscProbe};

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
enum Mode {
    InstallAssets,
    InstallUndub,
    ExtractChd,
    Mods,
}

#[derive(Debug, Clone)]
enum ProbeResult {
    Assets(DiscSummary),
    VoiceDisc(VoiceDiscProbe),
    Chd(ChdSummary),
}

#[derive(Debug, Clone)]
enum JobOutcome {
    Assets(ExtractResult),
    Undub(UndubResult),
    Chd(ChdExtractResult),
}

struct WorkerState {
    running: bool,
    fraction: f32,
    message: String,
    result: Option<Result<JobOutcome, String>>,
    was_verify_only: bool,
}

impl Default for WorkerState {
    fn default() -> Self {
        Self {
            running: false,
            fraction: 0.0,
            message: String::new(),
            result: None,
            was_verify_only: false,
        }
    }
}

#[derive(Debug, Clone, Copy, PartialEq, Eq, Default)]
pub enum SettingsPreset {
    #[default]
    Keep,
    Modern,
    Original,
}

impl SettingsPreset {
    pub fn summary(self) -> &'static str {
        match self {
            SettingsPreset::Modern => {
                "HD auto scale, 16:9, 60 FPS, PGXP, mipmaps + 16x AF, unlocked draw distance, 360 analog, instant loads, Gaussian SPU, autosave."
            }
            SettingsPreset::Original => {
                "1x 4:3, original FPS + PS1 slowdown, PGXP off, default draw distance, 8-way analog, PS1 CD loads, Gaussian SPU."
            }
            SettingsPreset::Keep => "Leaves your existing settings.ini unchanged.",
        }
    }
}

pub fn resolve_initial_preset(first_run: bool, requested: SettingsPreset) -> SettingsPreset {
    if first_run && requested == SettingsPreset::Keep {
        SettingsPreset::Modern
    } else {
        requested
    }
}

#[derive(Debug, Clone, Default)]
pub struct GuiConfig {
    pub default_out_dir: Option<PathBuf>,
    pub first_run: bool,
    pub embedded: bool,
    pub initial_preset: SettingsPreset,
    pub initial_portable: bool,
    pub game_id: Option<String>,
    pub exe_dir: Option<PathBuf>,
    pub data_dir: Option<PathBuf>,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq, Default)]
pub enum GuiLaunchMode {
    #[default]
    None,
    ExtractedDir,
    DirectDisc,
}

#[derive(Debug, Clone, Default)]
pub struct GuiExit {
    pub mode: GuiLaunchMode,
    pub path: Option<PathBuf>,
    pub preset: SettingsPreset,
    pub portable: bool,
    pub apply_options: bool,
}

struct InstallerApp {
    config: GuiConfig,
    exit_state: Arc<Mutex<GuiExit>>,
    mode: Mode,
    image_path: String,
    patch_path: String,
    out_dir: String,
    out_dir_edited: bool,
    preset: SettingsPreset,
    portable: bool,
    options_ready_to_apply: bool,
    detected: Option<Result<ProbeResult, String>>,
    worker: Arc<Mutex<WorkerState>>,
    mod_mgr: ModManager,
    mod_feedback: Option<(bool, String)>,
    #[cfg(test)]
    last_browse_rects: Vec<egui::Rect>,
    #[cfg(test)]
    last_primary_rect: Option<egui::Rect>,
}

impl InstallerApp {
    fn new(config: GuiConfig, exit_state: Arc<Mutex<GuiExit>>) -> Self {
        let initial_out = config
            .default_out_dir
            .as_ref()
            .cloned()
            .unwrap_or_else(|| default_out_dir("ac1"));
        let game_id = config
            .game_id
            .clone()
            .unwrap_or_else(|| "ac1".to_string());
        let fallback_exe = std::env::current_exe()
            .ok()
            .and_then(|p| p.parent().map(Path::to_path_buf));
        let exe_dir = config.exe_dir.clone().or(fallback_exe);
        let data_dir = config.data_dir.clone().or_else(|| {
            initial_out
                .parent()
                .and_then(|p| p.parent())
                .filter(|p| !p.as_os_str().is_empty())
                .map(Path::to_path_buf)
        });
        let mod_mgr = ModManager::load(
            &game_id,
            env!("CARGO_PKG_VERSION"),
            exe_dir.as_deref(),
            data_dir.as_deref(),
        );
        let preset = resolve_initial_preset(config.first_run, config.initial_preset);
        let portable = config.initial_portable;
        if let Ok(mut ex) = exit_state.lock() {
            ex.preset = preset;
            ex.portable = portable;
            ex.apply_options = false;
        }
        let mut app = Self {
            config,
            exit_state,
            mode: Mode::InstallAssets,
            image_path: String::new(),
            patch_path: String::new(),
            out_dir: initial_out.display().to_string(),
            out_dir_edited: false,
            preset,
            portable,
            options_ready_to_apply: false,
            detected: None,
            worker: Arc::new(Mutex::new(WorkerState::default())),
            mod_mgr,
            mod_feedback: None,
            #[cfg(test)]
            last_browse_rects: Vec::new(),
            #[cfg(test)]
            last_primary_rect: None,
        };
        let scan_dir = app
            .config
            .default_out_dir
            .as_ref()
            .and_then(|d| {
                let p = d.parent()?;
                if p.file_name().and_then(|s| s.to_str()) == Some("assets") {
                    p.parent().map(Path::to_path_buf)
                } else {
                    None
                }
            })
            .or_else(|| {
                std::env::current_exe()
                    .ok()
                    .and_then(|p| p.parent().map(Path::to_path_buf))
            });
        if let Some(exe_dir) = scan_dir {
            if let Some((path, summary)) = find_disc_in_dir(&exe_dir) {
                app.image_path = path.display().to_string();
                app.out_dir = app
                    .default_assets_dir_for(&summary.game)
                    .display()
                    .to_string();
                app.detected = Some(Ok(ProbeResult::Assets(summary)));
            }
        }
        app
    }

    fn default_assets_dir_for(&self, game: &str) -> PathBuf {
        if let Some(ref base) = self.config.default_out_dir {
            if game == "ac1" {
                return base.clone();
            }
            if let Some(parent) = base.parent() {
                if !parent.as_os_str().is_empty() {
                    return parent.join(game);
                }
            }
        }
        default_out_dir(game)
    }

    fn set_mode(&mut self, mode: Mode) {
        if self.mode == mode {
            return;
        }
        self.mode = mode;
        self.detected = None;
        if let Ok(mut st) = self.worker.lock() {
            if !st.running {
                st.result = None;
            }
        }
        if !self.out_dir_edited {
            self.out_dir = match mode {
                Mode::InstallAssets => self.default_assets_dir_for("ac1").display().to_string(),
                Mode::InstallUndub => self
                    .default_assets_dir_for("ac1")
                    .join("locale")
                    .join("jp")
                    .display()
                    .to_string(),
                Mode::ExtractChd => String::new(),
                Mode::Mods => return,
            };
        }
        let trimmed = self.image_path.trim().to_string();
        if !trimmed.is_empty() {
            let p = PathBuf::from(trimmed);
            if p.is_file() {
                self.set_image_path(p);
            }
        }
    }

    fn set_image_path(&mut self, path: PathBuf) {
        self.image_path = path.display().to_string();
        let probe = match self.mode {
            Mode::InstallAssets => {
                let res = inspect_disc(&path).map(ProbeResult::Assets);
                if let Ok(ProbeResult::Assets(ref summary)) = res {
                    if !self.out_dir_edited {
                        self.out_dir = self
                            .default_assets_dir_for(&summary.game)
                            .display()
                            .to_string();
                    }
                }
                res
            }
            Mode::InstallUndub => {
                let res = inspect_voice_disc(&path).map(ProbeResult::VoiceDisc);
                if let Ok(ProbeResult::VoiceDisc(ref v)) = res {
                    if !self.out_dir_edited {
                        self.out_dir = self
                            .default_assets_dir_for("ac1")
                            .join("locale")
                            .join(&v.detected_locale)
                            .display()
                            .to_string();
                    }
                }
                res
            }
            Mode::ExtractChd => {
                let is_chd = path
                    .extension()
                    .and_then(|s| s.to_str())
                    .map(|s| s.eq_ignore_ascii_case("chd"))
                    .unwrap_or(false);
                if !is_chd {
                    Err("Select a .chd disc image.".to_string())
                } else {
                    let res = inspect_chd(&path).map(ProbeResult::Chd);
                    if res.is_ok() && !self.out_dir_edited {
                        let parent = path
                            .parent()
                            .filter(|p| !p.as_os_str().is_empty())
                            .unwrap_or_else(|| std::path::Path::new("."));
                        self.out_dir = parent.display().to_string();
                    }
                    res
                }
            }
            Mode::Mods => return,
        };
        self.detected = Some(probe);
        if let Ok(mut st) = self.worker.lock() {
            if !st.running {
                st.result = None;
            }
        }
    }

    fn start_job(&mut self, ctx: &egui::Context, verify_only: bool) {
        if self.mode == Mode::Mods {
            return;
        }
        let input = PathBuf::from(self.image_path.trim());
        if input.as_os_str().is_empty() {
            return;
        }
        let out_dir = if (self.mode == Mode::InstallAssets && verify_only)
            || self.out_dir.trim().is_empty()
        {
            None
        } else {
            Some(PathBuf::from(self.out_dir.trim()))
        };
        let mode = self.mode;
        let patch_opt = {
            let trimmed = self.patch_path.trim();
            if trimmed.is_empty() {
                None
            } else {
                Some(PathBuf::from(trimmed))
            }
        };
        let default_undub_dir = self.default_assets_dir_for("ac1").join("locale").join("jp");
        {
            let mut st = self.worker.lock().unwrap();
            if st.running {
                return;
            }
            st.running = true;
            st.fraction = 0.0;
            st.message = match (mode, verify_only) {
                (Mode::ExtractChd, _) => "Starting CHD extraction...".to_string(),
                (Mode::InstallUndub, _) => "Starting locale pack install...".to_string(),
                (Mode::InstallAssets, true) => "Starting verification...".to_string(),
                (Mode::InstallAssets, false) => "Starting extraction...".to_string(),
                (Mode::Mods, _) => unreachable!(),
            };
            st.result = None;
            st.was_verify_only = verify_only;
        }

        let worker = Arc::clone(&self.worker);
        let exit_state = Arc::clone(&self.exit_state);
        let repaint_ctx = ctx.clone();
        thread::spawn(move || {
            let res: Result<JobOutcome, String> = match mode {
                Mode::InstallAssets => {
                    let opts = ExtractOptions {
                        input,
                        out_dir,
                        forced_game: None,
                        verify_only,
                        write_manifest: None,
                    };
                    run_extract(&opts, &mut |ev| {
                        if let Ok(mut st) = worker.lock() {
                            st.fraction = ev.fraction;
                            st.message = ev.message;
                        }
                        repaint_ctx.request_repaint();
                    })
                    .map(JobOutcome::Assets)
                }
                Mode::InstallUndub => {
                    let opts = UndubOptions {
                        disc_path: input,
                        patch_path: patch_opt,
                        base_disc_path: None,
                        out_dir: out_dir.unwrap_or(default_undub_dir),
                    };
                    run_install_undub(&opts, &mut |ev| {
                        if let Ok(mut st) = worker.lock() {
                            st.fraction = ev.fraction;
                            st.message = ev.message;
                        }
                        repaint_ctx.request_repaint();
                    })
                    .map(JobOutcome::Undub)
                }
                Mode::ExtractChd => {
                    extract_chd_to_cue_bin(&input, out_dir.as_deref(), &mut |fraction, message| {
                        if let Ok(mut st) = worker.lock() {
                            st.fraction = fraction;
                            st.message = message;
                        }
                        repaint_ctx.request_repaint();
                    })
                    .map(JobOutcome::Chd)
                }
                Mode::Mods => return,
            };
            if let Ok(mut st) = worker.lock() {
                st.running = false;
                if res.is_ok() {
                    st.fraction = 1.0;
                    if mode == Mode::InstallAssets && !verify_only {
                        if let Ok(mut ex) = exit_state.lock() {
                            ex.apply_options = true;
                        }
                    }
                }
                st.result = Some(res);
            }
            repaint_ctx.request_repaint();
        });
    }

    fn sync_exit_options(&self) {
        if let Ok(mut ex) = self.exit_state.lock() {
            ex.preset = self.preset;
            ex.portable = self.portable;
            if self.options_ready_to_apply {
                ex.apply_options = true;
            }
        }
    }
}

fn apply_theme(ctx: &egui::Context) {
    let mut visuals = egui::Visuals::dark();
    let bg = egui::Color32::from_rgb(0x0E, 0x10, 0x13);
    let field = egui::Color32::from_rgb(0x17, 0x1A, 0x1F);
    let field_hover = egui::Color32::from_rgb(0x20, 0x24, 0x2B);
    let stroke = egui::Stroke::new(1.0_f32, egui::Color32::from_rgb(0x3A, 0x3F, 0x48));
    let text = egui::Color32::from_rgb(0xEE, 0xF1, 0xF6);
    let muted = egui::Color32::from_rgb(0x9A, 0xA2, 0xAE);
    let accent = egui::Color32::from_rgb(0xD8, 0x58, 0x00);

    visuals.window_fill = bg;
    visuals.panel_fill = bg;
    visuals.extreme_bg_color = field;
    visuals.faint_bg_color = field;
    visuals.override_text_color = Some(text);
    visuals.selection.bg_fill = accent;
    visuals.selection.stroke = egui::Stroke::new(1.0_f32, text);

    let rounding = egui::Rounding::same(2.0);
    visuals.widgets.noninteractive.bg_fill = bg;
    visuals.widgets.noninteractive.bg_stroke = stroke;
    visuals.widgets.noninteractive.fg_stroke = egui::Stroke::new(1.0_f32, muted);
    visuals.widgets.noninteractive.rounding = rounding;

    visuals.widgets.inactive.bg_fill = field;
    visuals.widgets.inactive.weak_bg_fill = field;
    visuals.widgets.inactive.bg_stroke = stroke;
    visuals.widgets.inactive.fg_stroke = egui::Stroke::new(1.0_f32, text);
    visuals.widgets.inactive.rounding = rounding;

    visuals.widgets.hovered.bg_fill = field_hover;
    visuals.widgets.hovered.weak_bg_fill = field_hover;
    visuals.widgets.hovered.bg_stroke = egui::Stroke::new(1.0_f32, egui::Color32::from_rgb(0x63, 0x6B, 0x78));
    visuals.widgets.hovered.fg_stroke = egui::Stroke::new(1.0_f32, text);
    visuals.widgets.hovered.rounding = rounding;

    visuals.widgets.active.bg_fill = accent;
    visuals.widgets.active.weak_bg_fill = accent;
    visuals.widgets.active.bg_stroke = egui::Stroke::new(1.0_f32, accent);
    visuals.widgets.active.fg_stroke = egui::Stroke::new(1.0_f32, text);
    visuals.widgets.active.rounding = rounding;

    ctx.set_visuals(visuals);
}

fn path_browse_row(
    ui: &mut egui::Ui,
    content_w: f32,
    running: bool,
    value: &mut String,
    hint: Option<&str>,
) -> (egui::Response, egui::Response) {
    let browse_w = 88.0;
    let row_h = 26.0;
    let mut browse_resp = None;
    let mut edit_resp = None;
    ui.allocate_ui_with_layout(
        egui::vec2(content_w, row_h),
        egui::Layout::right_to_left(egui::Align::Center),
        |ui| {
            ui.add_enabled_ui(!running, |ui| {
                let br = ui.add_sized(
                    egui::vec2(browse_w, row_h),
                    egui::Button::new("Browse..."),
                );
                let edit_w = ui.available_width().max(80.0);
                let mut te = egui::TextEdit::singleline(value).desired_width(f32::INFINITY);
                if let Some(h) = hint {
                    te = te.hint_text(h);
                }
                let er = ui.add_sized(egui::vec2(edit_w, row_h), te);
                browse_resp = Some(br);
                edit_resp = Some(er);
            });
        },
    );
    (edit_resp.unwrap(), browse_resp.unwrap())
}

impl InstallerApp {
    fn render_ui(&mut self, ctx: &egui::Context) {
        #[cfg(test)]
        {
            self.last_browse_rects.clear();
            self.last_primary_rect = None;
        }
        let dropped: Option<PathBuf> = ctx.input(|i| {
            i.raw
                .dropped_files
                .iter()
                .find_map(|f| f.path.clone())
        });
        if let Some(path) = dropped {
            let running = self.worker.lock().map(|s| s.running).unwrap_or(false);
            if !running {
                self.set_image_path(path);
            }
        }

        let (running, fraction, message, result, was_verify_only) = {
            let st = self.worker.lock().unwrap();
            (
                st.running,
                st.fraction,
                st.message.clone(),
                st.result.clone(),
                st.was_verify_only,
            )
        };

        if !running
            && !was_verify_only
            && matches!(result, Some(Ok(JobOutcome::Assets(_))))
        {
            self.options_ready_to_apply = true;
            self.sync_exit_options();
        }

        let accent = egui::Color32::from_rgb(0xD8, 0x58, 0x00);
        let accent_hover = egui::Color32::from_rgb(0xEB, 0x6A, 0x14);
        let err_col = egui::Color32::from_rgb(0xE0, 0x5A, 0x5A);
        let ok_col = egui::Color32::from_rgb(0x5B, 0xC0, 0x7A);
        let muted = egui::Color32::from_rgb(0x9A, 0xA2, 0xAE);
        let text_col = egui::Color32::from_rgb(0xEE, 0xF1, 0xF6);

        egui::CentralPanel::default()
            .frame(
                egui::Frame::none()
                    .fill(egui::Color32::from_rgb(0x0E, 0x10, 0x13))
                    .inner_margin(egui::Margin::same(20.0)),
            )
            .show(ctx, |ui| {
                let content_w = ui.available_width();
                let heading = if self.config.first_run {
                    "Armored Core — First-Time Setup"
                } else {
                    "Armored Core Disc Installer"
                };
                ui.heading(
                    egui::RichText::new(heading)
                        .size(20.0)
                        .color(text_col),
                );
                ui.add_space(8.0);
                ui.horizontal(|ui| {
                    let assets_btn = egui::Button::new(
                        egui::RichText::new("Install Game Assets").color(text_col),
                    )
                    .fill(if self.mode == Mode::InstallAssets {
                        accent
                    } else {
                        egui::Color32::from_rgb(0x17, 0x1A, 0x1F)
                    })
                    .stroke(egui::Stroke::new(
                        1.0_f32,
                        if self.mode == Mode::InstallAssets {
                            accent_hover
                        } else {
                            egui::Color32::from_rgb(0x3A, 0x3F, 0x48)
                        },
                    ));
                    let undub_btn = egui::Button::new(
                        egui::RichText::new("Locale Pack").color(text_col),
                    )
                    .fill(if self.mode == Mode::InstallUndub {
                        accent
                    } else {
                        egui::Color32::from_rgb(0x17, 0x1A, 0x1F)
                    })
                    .stroke(egui::Stroke::new(
                        1.0_f32,
                        if self.mode == Mode::InstallUndub {
                            accent_hover
                        } else {
                            egui::Color32::from_rgb(0x3A, 0x3F, 0x48)
                        },
                    ));
                    let chd_btn = egui::Button::new(
                        egui::RichText::new("Extract CHD to CUE/BIN").color(text_col),
                    )
                    .fill(if self.mode == Mode::ExtractChd {
                        accent
                    } else {
                        egui::Color32::from_rgb(0x17, 0x1A, 0x1F)
                    })
                    .stroke(egui::Stroke::new(
                        1.0_f32,
                        if self.mode == Mode::ExtractChd {
                            accent_hover
                        } else {
                            egui::Color32::from_rgb(0x3A, 0x3F, 0x48)
                        },
                    ));
                    let mods_btn = egui::Button::new(
                        egui::RichText::new("Mods").color(text_col),
                    )
                    .fill(if self.mode == Mode::Mods {
                        accent
                    } else {
                        egui::Color32::from_rgb(0x17, 0x1A, 0x1F)
                    })
                    .stroke(egui::Stroke::new(
                        1.0_f32,
                        if self.mode == Mode::Mods {
                            accent_hover
                        } else {
                            egui::Color32::from_rgb(0x3A, 0x3F, 0x48)
                        },
                    ));
                    if ui.add_enabled(!running, assets_btn).clicked() {
                        self.set_mode(Mode::InstallAssets);
                    }
                    if ui.add_enabled(!running, undub_btn).clicked() {
                        self.set_mode(Mode::InstallUndub);
                    }
                    if ui.add_enabled(!running, chd_btn).clicked() {
                        self.set_mode(Mode::ExtractChd);
                    }
                    if ui.add_enabled(!running, mods_btn).clicked() {
                        self.set_mode(Mode::Mods);
                    }
                });
                ui.add_space(8.0);
                if self.mode == Mode::Mods {
                    ui.label(
                        egui::RichText::new(
                            "Enable mods and set load order. Later mods override earlier ones.",
                        )
                        .color(muted),
                    );
                    ui.add_space(4.0);
                    ui.label(
                        egui::RichText::new(format!(
                            "Folder: {}",
                            self.mod_mgr.display_mods_dir().display()
                        ))
                        .size(12.0)
                        .color(muted),
                    );
                    ui.add_space(10.0);
                    ui.horizontal(|ui| {
                        if ui.button("Rescan").clicked() {
                            self.mod_mgr.reload();
                            self.mod_feedback = Some((true, format!("Found {} mod(s).", self.mod_mgr.mods.len())));
                        }
                        let save_btn = egui::Button::new(
                            egui::RichText::new("Save Load Order").color(text_col),
                        )
                        .fill(if self.mod_mgr.dirty {
                            accent
                        } else {
                            egui::Color32::from_rgb(0x28, 0x2C, 0x33)
                        })
                        .stroke(egui::Stroke::new(
                            1.0_f32,
                            if self.mod_mgr.dirty {
                                accent_hover
                            } else {
                                egui::Color32::from_rgb(0x3A, 0x3F, 0x48)
                            },
                        ));
                        if ui.add_enabled(self.mod_mgr.dirty, save_btn).clicked() {
                            match self.mod_mgr.save_order() {
                                Ok(()) => {
                                    self.mod_feedback = Some((true, "Saved load_order.json.".to_string()));
                                }
                                Err(e) => {
                                    self.mod_feedback = Some((false, e));
                                }
                            }
                        }
                        if ui
                            .add_enabled(
                                self.mod_mgr.mods.iter().any(|m| m.enabled),
                                egui::Button::new("Disable All"),
                            )
                            .clicked()
                        {
                            self.mod_mgr.disable_all();
                            self.mod_feedback = None;
                        }
                    });
                    if let Some((ok, ref msg)) = self.mod_feedback {
                        ui.add_space(4.0);
                        ui.label(
                            egui::RichText::new(msg)
                                .size(12.5)
                                .color(if ok { ok_col } else { err_col }),
                        );
                    }
                    ui.add_space(8.0);
                    let list_h = (ui.available_height() - 62.0).max(120.0);
                    egui::ScrollArea::vertical()
                        .max_height(list_h)
                        .show(ui, |ui| {
                            if self.mod_mgr.mods.is_empty() {
                                ui.add_space(12.0);
                                ui.label(
                                    egui::RichText::new(
                                        "No mods found for this game. Place mod folders containing mod.json into the mods/ directory above.",
                                    )
                                    .color(muted),
                                );
                            } else {
                                let count = self.mod_mgr.mods.len();
                                let mut pending_toggle: Option<(usize, bool)> = None;
                                let mut pending_move: Option<(usize, isize)> = None;
                                for (idx, m) in self.mod_mgr.mods.iter().enumerate() {
                                    egui::Frame::none()
                                        .fill(egui::Color32::from_rgb(0x17, 0x1A, 0x1F))
                                        .stroke(egui::Stroke::new(
                                            1.0_f32,
                                            egui::Color32::from_rgb(0x2D, 0x32, 0x3A),
                                        ))
                                        .inner_margin(egui::Margin::symmetric(10.0, 6.0))
                                        .show(ui, |ui| {
                                            ui.horizontal(|ui| {
                                                let mut en = m.enabled;
                                                if ui.checkbox(&mut en, "").changed() {
                                                    pending_toggle = Some((idx, en));
                                                }
                                                let title = if m.version.is_empty() {
                                                    m.name.clone()
                                                } else {
                                                    format!("{}  v{}", m.name, m.version)
                                                };
                                                ui.label(egui::RichText::new(title).color(text_col));
                                                ui.label(
                                                    egui::RichText::new(m.scope.label())
                                                        .size(11.5)
                                                        .color(muted),
                                                );
                                                ui.with_layout(
                                                    egui::Layout::right_to_left(egui::Align::Center),
                                                    |ui| {
                                                        if ui
                                                            .add_enabled(
                                                                idx + 1 < count,
                                                                egui::Button::new("Down").min_size(egui::vec2(48.0, 22.0)),
                                                            )
                                                            .clicked()
                                                        {
                                                            pending_move = Some((idx, 1));
                                                        }
                                                        if ui
                                                            .add_enabled(
                                                                idx > 0,
                                                                egui::Button::new("Up").min_size(egui::vec2(38.0, 22.0)),
                                                            )
                                                            .clicked()
                                                        {
                                                            pending_move = Some((idx, -1));
                                                        }
                                                    },
                                                );
                                            });
                                            if !m.author.is_empty() || !m.description.is_empty() {
                                                let sub = if !m.author.is_empty() && !m.description.is_empty() {
                                                    format!("by {} — {}", m.author, m.description)
                                                } else if !m.author.is_empty() {
                                                    format!("by {}", m.author)
                                                } else {
                                                    m.description.clone()
                                                };
                                                ui.label(egui::RichText::new(sub).size(12.0).color(muted));
                                            }
                                            if let Some(detail) = m.status.detail() {
                                                ui.label(egui::RichText::new(detail).size(12.0).color(err_col));
                                            }
                                        });
                                    ui.add_space(4.0);
                                }
                                if let Some((idx, en)) = pending_toggle {
                                    self.mod_mgr.set_enabled(idx, en);
                                    self.mod_feedback = None;
                                }
                                if let Some((idx, delta)) = pending_move {
                                    self.mod_mgr.move_mod(idx, delta);
                                    self.mod_feedback = None;
                                }
                            }
                        });
                    if self.mod_mgr.has_gameplay_mods() {
                        ui.add_space(4.0);
                        ui.label(
                            egui::RichText::new(
                                "Gameplay mods must match in Link VS.",
                            )
                            .size(12.0)
                            .color(muted),
                        );
                    }
                    ui.with_layout(egui::Layout::bottom_up(egui::Align::LEFT), |ui| {
                        ui.allocate_ui_with_layout(
                            egui::vec2(content_w, 30.0),
                            egui::Layout::right_to_left(egui::Align::Center),
                            |ui| {
                                if ui
                                    .add(egui::Button::new("Close").min_size(egui::vec2(76.0, 30.0)))
                                    .clicked()
                                {
                                    ctx.send_viewport_cmd(egui::ViewportCommand::Close);
                                }
                            },
                        );
                    });
                    return;
                }
                let subtitle = match self.mode {
                    Mode::InstallAssets if self.config.first_run => {
                        "No extracted assets found. Pick a USA PlayStation disc image (.chd, .cue, or .bin) to extract into assets/ac1/ or read directly."
                    }
                    Mode::InstallAssets => {
                        "Extract and verify a USA PlayStation disc image (.chd, .cue, or .bin)."
                    }
                    Mode::InstallUndub => {
                        "Install Japanese dub/subtitles (Japan disc or USA disc + .xdelta patch) or a PT-BR fan translation disc. Requires an extracted base USA disc (Install Game Assets tab)."
                    }
                    Mode::ExtractChd => {
                        "Convert a PlayStation CD-ROM .chd image into .cue and .bin files."
                    }
                    Mode::Mods => "",
                };
                ui.label(egui::RichText::new(subtitle).color(muted));
                ui.add_space(14.0);

                // Disc image input row
                let input_label = match self.mode {
                    Mode::InstallAssets => "Disc image",
                    Mode::InstallUndub => "Japan / PT-BR disc image, or USA disc (with .xdelta patch)",
                    Mode::ExtractChd => "CHD image",
                    Mode::Mods => "",
                };
                let hint = match self.mode {
                    Mode::InstallAssets | Mode::InstallUndub => "Select or drop a .chd, .cue, or .bin file",
                    Mode::ExtractChd => "Select or drop a .chd file",
                    Mode::Mods => "",
                };
                ui.label(egui::RichText::new(input_label).color(text_col));
                ui.add_space(4.0);
                let (resp, browse_resp) =
                    path_browse_row(ui, content_w, running, &mut self.image_path, Some(hint));
                #[cfg(test)]
                self.last_browse_rects.push(browse_resp.rect);
                if resp.lost_focus() && !self.image_path.trim().is_empty() {
                    let p = PathBuf::from(self.image_path.trim());
                    if p.is_file() {
                        self.set_image_path(p);
                    }
                }
                if browse_resp.clicked() {
                    let dialog = match self.mode {
                        Mode::InstallAssets | Mode::InstallUndub => rfd::FileDialog::new()
                            .add_filter("PlayStation Disc Image", &["chd", "cue", "bin", "img", "iso"]),
                        Mode::ExtractChd => rfd::FileDialog::new()
                            .add_filter("CHD Disc Image", &["chd"]),
                        Mode::Mods => unreachable!(),
                    };
                    if let Some(path) = dialog.pick_file() {
                        self.set_image_path(path);
                    }
                }

                if let Some(ref probe) = self.detected {
                    ui.add_space(4.0);
                    match probe {
                        Ok(ProbeResult::Assets(summary)) => {
                            let size_mb = summary.total_bytes as f64 / (1024.0 * 1024.0);
                            ui.label(
                                egui::RichText::new(format!(
                                    "Detected: {} — {} ({} files, {:.1} MB)",
                                    summary.game_title, summary.boot_name, summary.file_count, size_mb
                                ))
                                .size(12.5)
                                .color(muted),
                            );
                        }
                        Ok(ProbeResult::VoiceDisc(v)) => {
                            let detail = if v.is_ptbr {
                                "Detected: Armored Core (PT-BR) — subtitles, font, menus, and briefings".to_string()
                            } else if v.is_japan && v.has_fdat && v.has_rtim {
                                format!(
                                    "Detected: Armored Core (Japan) — {} ({} voice XA, {} STR, COM voices + JP subs)",
                                    v.boot_name, v.xa_count, v.str_count
                                )
                            } else if v.is_japan {
                                format!(
                                    "Detected: Japan disc — {} ({} voice XA, {} STR)",
                                    v.boot_name, v.xa_count, v.str_count
                                )
                            } else {
                                format!(
                                    "Detected: {} ({} voice XA, {} STR — add .xdelta patch or use pre-patched disc)",
                                    if v.boot_name.is_empty() { "disc" } else { &v.boot_name },
                                    v.xa_count,
                                    v.str_count
                                )
                            };
                            ui.label(
                                egui::RichText::new(detail)
                                    .size(12.5)
                                    .color(muted),
                            );
                        }
                        Ok(ProbeResult::Chd(summary)) => {
                            let size_mb = summary.total_bytes as f64 / (1024.0 * 1024.0);
                            let mut types: Vec<&str> = Vec::new();
                            for t in &summary.tracks {
                                if !types.contains(&t.track_type.as_str()) {
                                    types.push(t.track_type.as_str());
                                }
                            }
                            ui.label(
                                egui::RichText::new(format!(
                                    "Detected: {} track(s) ({}), {} frames, {:.1} MB",
                                    summary.tracks.len(),
                                    types.join(", "),
                                    summary.total_frames,
                                    size_mb
                                ))
                                .size(12.5)
                                .color(muted),
                            );
                        }
                        Err(err) => {
                            ui.label(
                                egui::RichText::new(err.lines().next().unwrap_or(err.as_str()))
                                    .size(12.5)
                                    .color(err_col),
                            );
                        }
                    }
                }

                if self.mode == Mode::InstallUndub {
                    ui.add_space(12.0);
                    ui.label(egui::RichText::new("Patch file (.xdelta)").color(text_col));
                    ui.add_space(4.0);
                    let (_resp, browse_resp) = path_browse_row(
                        ui,
                        content_w,
                        running,
                        &mut self.patch_path,
                        Some("Optional .xdelta patch (leave blank for Japan, PT-BR, or pre-patched disc)"),
                    );
                    #[cfg(test)]
                    self.last_browse_rects.push(browse_resp.rect);
                    if browse_resp.clicked() {
                        if let Some(path) = rfd::FileDialog::new()
                            .add_filter("VCDIFF / xdelta Patch", &["xdelta", "vcdiff"])
                            .pick_file()
                        {
                            self.patch_path = path.display().to_string();
                        }
                    }
                }

                ui.add_space(12.0);

                // Output folder row
                ui.label(egui::RichText::new("Output folder").color(text_col));
                ui.add_space(4.0);
                let (resp, browse_resp) =
                    path_browse_row(ui, content_w, running, &mut self.out_dir, None);
                #[cfg(test)]
                self.last_browse_rects.push(browse_resp.rect);
                if resp.changed() {
                    self.out_dir_edited = true;
                }
                if browse_resp.clicked() {
                    if let Some(folder) = rfd::FileDialog::new().pick_folder() {
                        self.out_dir = folder.display().to_string();
                        self.out_dir_edited = true;
                    }
                }

                if self.mode == Mode::InstallAssets {
                    ui.add_space(12.0);
                    ui.label(egui::RichText::new("Settings preset").color(text_col));
                    ui.add_space(4.0);
                    ui.horizontal(|ui| {
                        let choices: &[(SettingsPreset, &str)] = if self.config.first_run {
                            &[
                                (SettingsPreset::Modern, "Modern"),
                                (SettingsPreset::Original, "Original"),
                            ]
                        } else {
                            &[
                                (SettingsPreset::Keep, "Keep Current"),
                                (SettingsPreset::Modern, "Modern"),
                                (SettingsPreset::Original, "Original"),
                            ]
                        };
                        for &(val, label) in choices {
                            let selected = self.preset == val;
                            let btn = egui::Button::new(
                                egui::RichText::new(label).color(text_col),
                            )
                            .fill(if selected {
                                accent
                            } else {
                                egui::Color32::from_rgb(0x17, 0x1A, 0x1F)
                            })
                            .stroke(egui::Stroke::new(
                                1.0_f32,
                                if selected {
                                    accent_hover
                                } else {
                                    egui::Color32::from_rgb(0x3A, 0x3F, 0x48)
                                },
                            ));
                            if ui.add_enabled(!running, btn).clicked() {
                                self.preset = val;
                                self.sync_exit_options();
                            }
                        }
                    });
                    ui.add_space(4.0);
                    ui.label(
                        egui::RichText::new(self.preset.summary())
                            .size(12.5)
                            .color(muted),
                    );
                    ui.add_space(8.0);
                    let cb = ui.add_enabled(
                        !running,
                        egui::Checkbox::new(
                            &mut self.portable,
                            "Portable install (store saves and settings.ini next to the binary)",
                        ),
                    );
                    if cb.changed() {
                        self.sync_exit_options();
                    }
                }

                if running {
                    ui.add_space(16.0);
                    ui.add(
                        egui::ProgressBar::new(fraction.clamp(0.0, 1.0))
                            .show_percentage()
                            .desired_height(18.0)
                            .fill(accent),
                    );
                    ui.add_space(4.0);
                    ui.label(egui::RichText::new(&message).size(12.5).color(muted));
                }

                if let Some(res) = result {
                    ui.add_space(14.0);
                    ui.separator();
                    ui.add_space(8.0);
                    match res {
                        Ok(JobOutcome::Assets(ok)) => {
                            let msg = if was_verify_only {
                                format!(
                                    "Verified {} ({}, {} files).",
                                    ok.summary.game_title, ok.summary.boot_name, ok.summary.file_count
                                )
                            } else {
                                let out_s = ok
                                    .out_dir
                                    .as_ref()
                                    .map(|p| p.display().to_string())
                                    .unwrap_or_default();
                                if ok.fdat_count > 0 {
                                    format!(
                                        "Extracted {} files ({} FDAT entries) to {}.",
                                        ok.summary.file_count, ok.fdat_count, out_s
                                    )
                                } else {
                                    format!("Extracted {} files to {}.", ok.summary.file_count, out_s)
                                }
                            };
                            ui.label(egui::RichText::new(msg).color(ok_col));
                        }
                        Ok(JobOutcome::Undub(ok)) => {
                            let msg = if ok.locale_code == "pt-br" {
                                format!(
                                    "Installed PT-BR subtitles, font, menus, briefings, and strings to {}.",
                                    ok.out_dir.display()
                                )
                            } else if ok.menus_installed {
                                format!(
                                    "Installed {} voice XA, {} FMV STR, spliced COM voice FDAT.T, JP subtitles/font, and JP menus to {}.",
                                    ok.xa_count,
                                    ok.str_count,
                                    ok.out_dir.display()
                                )
                            } else if ok.jp_subs_installed {
                                format!(
                                    "Installed {} voice XA, {} ending STR, spliced COM voice FDAT.T, and JP subtitles/font to {}.",
                                    ok.xa_count,
                                    ok.str_count,
                                    ok.out_dir.display()
                                )
                            } else if ok.fdat_installed {
                                format!(
                                    "Installed {} voice XA, {} ending STR, and COM voice FDAT.T to {}.",
                                    ok.xa_count,
                                    ok.str_count,
                                    ok.out_dir.display()
                                )
                            } else {
                                format!(
                                    "Installed {} voice XA and {} ending STR files to {}.",
                                    ok.xa_count,
                                    ok.str_count,
                                    ok.out_dir.display()
                                )
                            };
                            ui.label(egui::RichText::new(msg).color(ok_col));
                        }
                        Ok(JobOutcome::Chd(ok)) => {
                            let size_mb = ok.total_bytes as f64 / (1024.0 * 1024.0);
                            let msg = format!(
                                "Extracted {} track(s) ({:.1} MB) to {}.",
                                ok.track_count,
                                size_mb,
                                ok.cue_path.display()
                            );
                            ui.label(egui::RichText::new(msg).color(ok_col));
                        }
                        Err(err) => {
                            ui.label(egui::RichText::new(err).color(err_col));
                        }
                    }
                }

                ui.with_layout(egui::Layout::bottom_up(egui::Align::LEFT), |ui| {
                    ui.allocate_ui_with_layout(
                        egui::vec2(content_w, 30.0),
                        egui::Layout::right_to_left(egui::Align::Center),
                        |ui| {
                            let launch_dir: Option<PathBuf> = if self.config.embedded && !running && !was_verify_only {
                                match self.worker.lock().unwrap().result {
                                    Some(Ok(JobOutcome::Assets(ref ok))) if ok.summary.game == "ac1" => {
                                        ok.out_dir.clone()
                                    }
                                    _ => None,
                                }
                            } else {
                                None
                            };
                            let has_ok = !running && matches!(self.worker.lock().unwrap().result, Some(Ok(_)));
                            let can_run = !running && !self.image_path.trim().is_empty();

                            if let Some(dir) = launch_dir {
                                let launch_btn = egui::Button::new(
                                    egui::RichText::new("Launch Game").color(text_col),
                                )
                                .fill(accent)
                                .stroke(egui::Stroke::new(1.0_f32, accent_hover))
                                .min_size(egui::vec2(116.0, 30.0));
                                let lr = ui.add(launch_btn);
                                #[cfg(test)]
                                {
                                    self.last_primary_rect = Some(lr.rect);
                                }
                                if lr.clicked() {
                                    if let Ok(mut ex) = self.exit_state.lock() {
                                        ex.mode = GuiLaunchMode::ExtractedDir;
                                        ex.path = Some(dir);
                                        ex.preset = self.preset;
                                        ex.portable = self.portable;
                                        ex.apply_options = true;
                                    }
                                    ctx.send_viewport_cmd(egui::ViewportCommand::Close);
                                }
                                if ui
                                    .add(egui::Button::new("Close").min_size(egui::vec2(76.0, 30.0)))
                                    .clicked()
                                {
                                    ctx.send_viewport_cmd(egui::ViewportCommand::Close);
                                }
                                return;
                            }

                            let can_use_directly = self.config.embedded
                                && self.mode == Mode::InstallAssets
                                && can_run
                                && matches!(
                                    self.detected,
                                    Some(Ok(ProbeResult::Assets(ref s))) if s.game == "ac1"
                                );

                            let primary_label = match self.mode {
                                Mode::InstallAssets => "Extract",
                                Mode::InstallUndub => "Install Locale Pack",
                                Mode::ExtractChd => "Extract CUE/BIN",
                                Mode::Mods => "Close",
                            };
                            let extract_btn = egui::Button::new(
                                egui::RichText::new(primary_label).color(text_col),
                            )
                            .fill(if can_run { accent } else { egui::Color32::from_rgb(0x28, 0x2C, 0x33) })
                            .stroke(egui::Stroke::new(
                                1.0_f32,
                                if can_run { accent_hover } else { egui::Color32::from_rgb(0x3A, 0x3F, 0x48) },
                            ))
                            .min_size(egui::vec2(116.0, 30.0));

                            let pr = ui.add_enabled(can_run, extract_btn);
                            #[cfg(test)]
                            {
                                self.last_primary_rect = Some(pr.rect);
                            }
                            if pr.clicked() {
                                self.start_job(ctx, false);
                            }
                            if can_use_directly {
                                if ui
                                    .add(egui::Button::new("Use Directly").min_size(egui::vec2(104.0, 30.0)))
                                    .clicked()
                                {
                                    if let Ok(mut ex) = self.exit_state.lock() {
                                        ex.mode = GuiLaunchMode::DirectDisc;
                                        ex.path = Some(PathBuf::from(self.image_path.trim()));
                                        ex.preset = self.preset;
                                        ex.portable = self.portable;
                                        ex.apply_options = true;
                                    }
                                    ctx.send_viewport_cmd(egui::ViewportCommand::Close);
                                }
                            }
                            if self.mode == Mode::InstallAssets {
                                if ui
                                    .add_enabled(
                                        can_run,
                                        egui::Button::new("Verify Only").min_size(egui::vec2(96.0, 30.0)),
                                    )
                                    .clicked()
                                {
                                    self.start_job(ctx, true);
                                }
                            }
                            if has_ok {
                                if ui
                                    .add(egui::Button::new("Close").min_size(egui::vec2(76.0, 30.0)))
                                    .clicked()
                                {
                                    ctx.send_viewport_cmd(egui::ViewportCommand::Close);
                                }
                            }
                        },
                    );
                });
            });
    }
}

impl eframe::App for InstallerApp {
    fn update(&mut self, ctx: &egui::Context, _frame: &mut eframe::Frame) {
        self.render_ui(ctx);
    }
}

pub fn run_gui_with_config(config: GuiConfig) -> Result<GuiExit, String> {
    let title = if config.first_run {
        "Armored Core — First-Time Setup"
    } else {
        "Armored Core Disc Installer"
    };
    let exit_state = Arc::new(Mutex::new(GuiExit::default()));
    let exit_clone = Arc::clone(&exit_state);
    let options = eframe::NativeOptions {
        viewport: egui::ViewportBuilder::default()
            .with_title(title)
            .with_inner_size([580.0, 495.0])
            .with_min_inner_size([480.0, 440.0]),
        centered: true,
        ..Default::default()
    };
    eframe::run_native(
        title,
        options,
        Box::new(move |cc| {
            apply_theme(&cc.egui_ctx);
            Ok(Box::new(InstallerApp::new(config, exit_clone)))
        }),
    )
    .map_err(|e| format!("Failed to launch GUI: {e}"))?;
    let out = exit_state.lock().map(|g| g.clone()).unwrap_or_default();
    Ok(out)
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn resolve_initial_preset_defaults_modern_on_first_run() {
        assert_eq!(
            resolve_initial_preset(true, SettingsPreset::Keep),
            SettingsPreset::Modern
        );
        assert_eq!(
            resolve_initial_preset(true, SettingsPreset::Original),
            SettingsPreset::Original
        );
        assert_eq!(
            resolve_initial_preset(false, SettingsPreset::Keep),
            SettingsPreset::Keep
        );
        assert_eq!(
            resolve_initial_preset(false, SettingsPreset::Modern),
            SettingsPreset::Modern
        );
    }

    #[test]
    fn preset_summaries_are_non_empty() {
        assert!(!SettingsPreset::Keep.summary().is_empty());
        assert!(!SettingsPreset::Modern.summary().is_empty());
        assert!(!SettingsPreset::Original.summary().is_empty());
    }

    fn run_layout_frames(app: &mut InstallerApp, width: f32, height: f32) {
        let ctx = egui::Context::default();
        apply_theme(&ctx);
        for _ in 0..2 {
            let mut raw = egui::RawInput::default();
            raw.screen_rect = Some(egui::Rect::from_min_size(
                egui::Pos2::ZERO,
                egui::vec2(width, height),
            ));
            let _ = ctx.run(raw, |ctx| app.render_ui(ctx));
        }
    }

    #[test]
    fn locale_pack_buttons_align_and_stay_in_bounds() {
        for &(w, h) in &[(580.0_f32, 495.0_f32), (480.0_f32, 440.0_f32)] {
            let exit = Arc::new(Mutex::new(GuiExit::default()));
            let mut app = InstallerApp::new(GuiConfig::default(), exit);
            app.mode = Mode::InstallUndub;
            app.image_path =
                "/some/very/long/path/to/Armored Core (USA) (Reprint) (Track 1).cue".to_string();
            app.patch_path =
                "/some/very/long/path/to/patches/armored_core_jp_undub_v1_0.xdelta".to_string();
            app.out_dir =
                "/some/very/long/path/to/ac1port/assets/ac1/locale/jp".to_string();
            app.out_dir_edited = true;

            run_layout_frames(&mut app, w, h);

            assert_eq!(
                app.last_browse_rects.len(),
                3,
                "Locale Pack tab must render 3 Browse... buttons at {w}x{h}"
            );
            let r0 = app.last_browse_rects[0].right();
            let r1 = app.last_browse_rects[1].right();
            let r2 = app.last_browse_rects[2].right();
            assert!(
                (r0 - r1).abs() <= 1.0 && (r0 - r2).abs() <= 1.0,
                "Browse... right edges misaligned at {w}x{h}: r0={r0}, r1={r1}, r2={r2}"
            );
            for (i, rect) in app.last_browse_rects.iter().enumerate() {
                assert!(
                    rect.right() <= w - 19.0,
                    "Browse... #{i} clipped at {w}x{h}: right={} > {}",
                    rect.right(),
                    w - 19.0
                );
            }
            let primary = app
                .last_primary_rect
                .expect("Install Locale Pack button rect missing");
            assert!(
                primary.right() <= w - 19.0,
                "Primary button right clipped at {w}x{h}: right={} > {}",
                primary.right(),
                w - 19.0
            );
            assert!(
                primary.bottom() <= h - 19.0,
                "Primary button bottom clipped at {w}x{h}: bottom={} > {}",
                primary.bottom(),
                h - 19.0
            );
            assert!(
                primary.top() >= app.last_browse_rects[2].bottom() + 4.0,
                "Primary button overlaps last Browse... row at {w}x{h}: top={} < {}",
                primary.top(),
                app.last_browse_rects[2].bottom() + 4.0
            );
            assert!(
                (primary.right() - r0).abs() <= 1.0,
                "Primary button right edge ({}) should align with Browse... ({r0}) at {w}x{h}",
                primary.right()
            );
        }
    }

    #[test]
    fn install_assets_buttons_align_and_stay_in_bounds() {
        let exit = Arc::new(Mutex::new(GuiExit::default()));
        let mut app = InstallerApp::new(GuiConfig::default(), exit);
        app.mode = Mode::InstallAssets;
        app.image_path =
            "/some/very/long/path/to/Armored Core (USA) (Reprint).chd".to_string();
        app.out_dir = "/some/very/long/path/to/ac1port/assets/ac1".to_string();
        app.out_dir_edited = true;

        run_layout_frames(&mut app, 580.0, 495.0);

        assert_eq!(app.last_browse_rects.len(), 2);
        let r0 = app.last_browse_rects[0].right();
        let r1 = app.last_browse_rects[1].right();
        assert!(
            (r0 - r1).abs() <= 1.0,
            "Install Assets Browse... right edges misaligned: r0={r0}, r1={r1}"
        );
        assert!(r0 <= 580.0 - 19.0);
        let primary = app.last_primary_rect.expect("Extract button rect missing");
        assert!(primary.right() <= 580.0 - 19.0);
        assert!(primary.bottom() <= 495.0 - 19.0);
    }
}
