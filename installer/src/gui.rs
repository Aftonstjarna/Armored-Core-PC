use std::path::PathBuf;
use std::sync::{Arc, Mutex};
use std::thread;

use eframe::egui;

use crate::extract::{default_out_dir, inspect_disc, run_extract, DiscSummary, ExtractOptions, ExtractResult};

struct WorkerState {
    running: bool,
    fraction: f32,
    message: String,
    result: Option<Result<ExtractResult, String>>,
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

struct InstallerApp {
    image_path: String,
    out_dir: String,
    out_dir_edited: bool,
    detected: Option<Result<DiscSummary, String>>,
    worker: Arc<Mutex<WorkerState>>,
}

impl Default for InstallerApp {
    fn default() -> Self {
        Self {
            image_path: String::new(),
            out_dir: default_out_dir("ac1").display().to_string(),
            out_dir_edited: false,
            detected: None,
            worker: Arc::new(Mutex::new(WorkerState::default())),
        }
    }
}

impl InstallerApp {
    fn set_image_path(&mut self, path: PathBuf) {
        self.image_path = path.display().to_string();
        let probe = inspect_disc(&path);
        if let Ok(ref summary) = probe {
            if !self.out_dir_edited {
                self.out_dir = default_out_dir(&summary.game).display().to_string();
            }
        }
        self.detected = Some(probe);
        if let Ok(mut st) = self.worker.lock() {
            if !st.running {
                st.result = None;
            }
        }
    }

    fn start_job(&mut self, ctx: &egui::Context, verify_only: bool) {
        let input = PathBuf::from(self.image_path.trim());
        if input.as_os_str().is_empty() {
            return;
        }
        let out_dir = if verify_only || self.out_dir.trim().is_empty() {
            None
        } else {
            Some(PathBuf::from(self.out_dir.trim()))
        };
        let opts = ExtractOptions {
            input,
            out_dir,
            forced_game: None,
            verify_only,
            write_manifest: None,
        };
        {
            let mut st = self.worker.lock().unwrap();
            if st.running {
                return;
            }
            st.running = true;
            st.fraction = 0.0;
            st.message = if verify_only {
                "Starting verification...".to_string()
            } else {
                "Starting extraction...".to_string()
            };
            st.result = None;
            st.was_verify_only = verify_only;
        }

        let worker = Arc::clone(&self.worker);
        let repaint_ctx = ctx.clone();
        thread::spawn(move || {
            let res = run_extract(&opts, &mut |ev| {
                if let Ok(mut st) = worker.lock() {
                    st.fraction = ev.fraction;
                    st.message = ev.message;
                }
                repaint_ctx.request_repaint();
            });
            if let Ok(mut st) = worker.lock() {
                st.running = false;
                if res.is_ok() {
                    st.fraction = 1.0;
                }
                st.result = Some(res);
            }
            repaint_ctx.request_repaint();
        });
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

impl eframe::App for InstallerApp {
    fn update(&mut self, ctx: &egui::Context, _frame: &mut eframe::Frame) {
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
                ui.heading(
                    egui::RichText::new("Armored Core Disc Installer")
                        .size(20.0)
                        .color(text_col),
                );
                ui.add_space(4.0);
                ui.label(
                    egui::RichText::new(
                        "Extract and verify a USA PlayStation disc image (.chd, .cue, or .bin).",
                    )
                    .color(muted),
                );
                ui.add_space(16.0);

                // Disc image input row
                ui.label(egui::RichText::new("Disc image").color(text_col));
                ui.add_space(4.0);
                ui.horizontal(|ui| {
                    let browse_w = 88.0;
                    let edit_w = (ui.available_width() - browse_w - 8.0).max(120.0);
                    let resp = ui.add_enabled(
                        !running,
                        egui::TextEdit::singleline(&mut self.image_path)
                            .desired_width(edit_w)
                            .hint_text("Select or drop a .chd, .cue, or .bin file"),
                    );
                    if resp.lost_focus() && !self.image_path.trim().is_empty() {
                        let p = PathBuf::from(self.image_path.trim());
                        if p.is_file() {
                            self.set_image_path(p);
                        }
                    }
                    if ui
                        .add_enabled(!running, egui::Button::new("Browse...").min_size(egui::vec2(browse_w, 26.0)))
                        .clicked()
                    {
                        if let Some(path) = rfd::FileDialog::new()
                            .add_filter("PlayStation Disc Image", &["chd", "cue", "bin", "img", "iso"])
                            .pick_file()
                        {
                            self.set_image_path(path);
                        }
                    }
                });

                if let Some(ref probe) = self.detected {
                    ui.add_space(4.0);
                    match probe {
                        Ok(summary) => {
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
                        Err(err) => {
                            ui.label(
                                egui::RichText::new(err.lines().next().unwrap_or(err.as_str()))
                                    .size(12.5)
                                    .color(err_col),
                            );
                        }
                    }
                }

                ui.add_space(12.0);

                // Output folder row
                ui.label(egui::RichText::new("Output folder").color(text_col));
                ui.add_space(4.0);
                ui.horizontal(|ui| {
                    let browse_w = 88.0;
                    let edit_w = (ui.available_width() - browse_w - 8.0).max(120.0);
                    let resp = ui.add_enabled(
                        !running,
                        egui::TextEdit::singleline(&mut self.out_dir).desired_width(edit_w),
                    );
                    if resp.changed() {
                        self.out_dir_edited = true;
                    }
                    if ui
                        .add_enabled(!running, egui::Button::new("Browse...").min_size(egui::vec2(browse_w, 26.0)))
                        .clicked()
                    {
                        if let Some(folder) = rfd::FileDialog::new().pick_folder() {
                            self.out_dir = folder.display().to_string();
                            self.out_dir_edited = true;
                        }
                    }
                });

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
                        Ok(ok) => {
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
                        Err(err) => {
                            ui.label(egui::RichText::new(err).color(err_col));
                        }
                    }
                }

                ui.with_layout(egui::Layout::bottom_up(egui::Align::RIGHT), |ui| {
                    ui.horizontal(|ui| {
                        let can_run = !running && !self.image_path.trim().is_empty();
                        let extract_btn = egui::Button::new(
                            egui::RichText::new("Extract").color(text_col),
                        )
                        .fill(if can_run { accent } else { egui::Color32::from_rgb(0x28, 0x2C, 0x33) })
                        .stroke(egui::Stroke::new(
                            1.0_f32,
                            if can_run { accent_hover } else { egui::Color32::from_rgb(0x3A, 0x3F, 0x48) },
                        ))
                        .min_size(egui::vec2(96.0, 30.0));

                        if ui.add_enabled(can_run, extract_btn).clicked() {
                            self.start_job(ctx, false);
                        }
                        if ui
                            .add_enabled(
                                can_run,
                                egui::Button::new("Verify Only").min_size(egui::vec2(96.0, 30.0)),
                            )
                            .clicked()
                        {
                            self.start_job(ctx, true);
                        }
                        if !running && matches!(self.worker.lock().unwrap().result, Some(Ok(_))) {
                            if ui
                                .add(egui::Button::new("Close").min_size(egui::vec2(76.0, 30.0)))
                                .clicked()
                            {
                                ctx.send_viewport_cmd(egui::ViewportCommand::Close);
                            }
                        }
                    });
                });
            });
    }
}

pub fn run_gui() -> Result<(), String> {
    let options = eframe::NativeOptions {
        viewport: egui::ViewportBuilder::default()
            .with_title("Armored Core Disc Installer")
            .with_inner_size([560.0, 350.0])
            .with_min_inner_size([460.0, 300.0]),
        centered: true,
        ..Default::default()
    };
    eframe::run_native(
        "Armored Core Disc Installer",
        options,
        Box::new(|cc| {
            apply_theme(&cc.egui_ctx);
            Ok(Box::new(InstallerApp::default()))
        }),
    )
    .map_err(|e| format!("Failed to launch GUI: {e}"))
}
