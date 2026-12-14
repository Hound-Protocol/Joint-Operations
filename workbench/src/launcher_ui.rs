// SPDX-License-Identifier: GPL-3.0-only WITH LicenseRef-JO-Steamworks-MGSV-exception
// Copyright (C) 2026 Hound Protocol and contributors
//! The launcher window: the site's own look (same fonts, same amber HUD colours as the Workbench), a console with one line per step,
//! a pass or fail mark per step, and a Done button that is shown for success and for failure.
use crate::core::*;
use crate::launcher::*;
use crate::ui::*;
use eframe::egui::{self, Align, Color32, CornerRadius, Layout, Margin, RichText, Stroke, Vec2};
use std::path::PathBuf;
use std::sync::{Arc, Mutex};

#[derive(Default)]
struct Shared {
    report: Report,
    finished: bool,
    need_browse: bool,
    running: bool,
    game_dir: Option<PathBuf>,
}

enum Phase {
    Confirm(JoinRequest),
    ConfirmRemove,
    Working,
}

struct App {
    shared: Arc<Mutex<Shared>>,
    phase: Phase,
    join: Option<JoinRequest>,
    manual: String,
    exit_code: Arc<Mutex<i32>>,
    copied: bool,
    removing: bool,
}

pub fn run_remove() -> i32 {
    run(None, true)
}

pub fn run(link: Option<Result<JoinRequest, String>>, remove_mode: bool) -> i32 {
    let code = Arc::new(Mutex::new(0));
    let c2 = code.clone();
    let opts = eframe::NativeOptions {
        viewport: egui::ViewportBuilder::default().with_inner_size([620.0, 560.0]).with_resizable(false).with_title("Joint Operations Launcher").with_app_id("jo-launcher"),
        ..Default::default()
    };
    let r = eframe::run_native(
        "Joint Operations Launcher",
        opts,
        Box::new(move |cc| {
            setup(&cc.egui_ctx);
            Ok(Box::new(App::new(link, c2, remove_mode)))
        }),
    );
    if r.is_err() {
        eprintln!("The launcher could not open its window.");
        return 1;
    }
    let v = *code.lock().unwrap();
    v
}

impl App {
    fn new(link: Option<Result<JoinRequest, String>>, code: Arc<Mutex<i32>>, remove_mode: bool) -> Self {
        let shared = Arc::new(Mutex::new(Shared::default()));
        let mut app = App { shared, phase: Phase::Working, join: None, manual: String::new(), exit_code: code, copied: false, removing: remove_mode };
        if remove_mode {
            app.phase = Phase::ConfirmRemove;
            return app;
        }
        match link {
            Some(Ok(req)) => app.phase = Phase::Confirm(req),
            Some(Err(e)) => {
                let mut s = app.shared.lock().unwrap();
                s.report.set("Read the join link", Mark::Fail(e), "");
                s.finished = true;
            }
            None => app.start(None),
        }
        app
    }

    fn start_remove(&mut self) {
        self.shared.lock().unwrap().running = true;
        let sh = self.shared.clone();
        std::thread::spawn(move || {
            let mut rep = Report::default();
            let mut tick = |_n: usize| {};
            if let Some(g) = locate_game(&mut rep, None, &mut tick) {
                rep.line("Removing the loader...");
                run_remove_steps(&mut rep, &g);
            }
            let mut s = sh.lock().unwrap();
            s.need_browse = !rep.steps.iter().any(|x| x.name == STEP_FIND && x.mark == Mark::Pass);
            s.report = rep;
            s.finished = !s.need_browse;
            s.running = false;
        });
    }

    fn start(&mut self, browse: Option<PathBuf>) {
        {
            let mut s = self.shared.lock().unwrap();
            s.running = true;
            s.need_browse = false;
        }
        let sh = self.shared.clone();
        let join = self.join.clone();
        std::thread::spawn(move || work(sh, browse, join));
    }
}

fn work(sh: Arc<Mutex<Shared>>, browse: Option<PathBuf>, join: Option<JoinRequest>) {
    let mut rep = sh.lock().unwrap().report.clone();
    let mut tick = |_n: usize| {};
    let game = locate_game(&mut rep, browse.as_deref(), &mut tick);
    let mut finished = true;
    let mut need_browse = false;
    if let Some(g) = game {
        run_install(&mut rep, &g);
        if !rep.failed() {
            check_update(&mut rep, &g);
            match register_link() {
                Ok(m) => rep.set(STEP_LINK, Mark::Pass, m),
                Err(e) => rep.set(STEP_LINK, Mark::Warn(e), ""),
            }
            if let Some(req) = &join {
                match join_session(&mut rep, &g, req) {
                    Ok(()) => {}
                    Err(e) => rep.set("Join the session", Mark::Fail(e), ""),
                }
            }
        }
        sh.lock().unwrap().game_dir = Some(g.dir.clone());
    } else {
        need_browse = true;
    }
    let mut s = sh.lock().unwrap();
    s.report = rep;
    s.finished = finished;
    s.need_browse = need_browse;
    s.running = false;
    finished = false;
    let _ = finished;
}

fn run_remove_steps(rep: &mut Report, g: &GameInstall) {
    if game_running() {
        rep.set(STEP_REMOVE, Mark::Fail("the game is running. Close it and try again".into()), "");
        return;
    }
    match remove(g, false) {
        Ok(lines) => {
            lines.iter().for_each(|l| rep.line(l.clone()));
            let st = status(g);
            if matches!(st.loader, LoaderState::NotInstalled) {
                rep.set(STEP_REMOVE, Mark::Pass, "loader files removed");
            } else {
                rep.set(STEP_REMOVE, Mark::Fail("a loader file is still in the game folder".into()), "");
            }
        }
        Err(e) => rep.set(STEP_REMOVE, Mark::Fail(explain_io(&e)), ""),
    }
}

fn join_session(rep: &mut Report, g: &GameInstall, req: &JoinRequest) -> Result<(), String> {
    join(rep, g, req)?;
    rep.set("Join the session", Mark::Pass, "Steam is starting the game");
    Ok(())
}

impl eframe::App for App {
    fn update(&mut self, ctx: &egui::Context, _f: &mut eframe::Frame) {
        ctx.request_repaint_after(std::time::Duration::from_millis(150));
        let frame = egui::Frame::NONE.fill(BG).inner_margin(Margin::same(20));
        egui::CentralPanel::default().frame(frame).show(ctx, |ui| {
            ui.label(spaced("JOINT OPERATIONS", mono(11.0), AMB, 2.5));
            ui.label(RichText::new(if self.removing { "Remove the loader" } else { "One-time install" }).font(head(26.0)).color(FG));
            ui.add_space(6.0);

            if let Phase::ConfirmRemove = self.phase {
                ui.label(RichText::new("Remove the Joint Operations loader?").font(body(16.0)).color(FG));
                ui.label(RichText::new("This deletes the loader files from the game folder and puts back any file of another mod that the installer backed up. Your game and saves are not touched.").font(body(14.0)).color(DIM));
                ui.add_space(10.0);
                ui.horizontal(|ui| {
                    if ui.add(egui::Button::new(RichText::new("Remove").font(head(16.0)).color(Color32::BLACK)).fill(AMB)).clicked() {
                        self.phase = Phase::Working;
                        self.start_remove();
                    }
                    if ui.button(RichText::new("Cancel").font(head(16.0))).clicked() {
                        ctx.send_viewport_cmd(egui::ViewportCommand::Close);
                    }
                });
                return;
            }
            if let Phase::Confirm(req) = &self.phase {
                let req = req.clone();
                ui.label(RichText::new(format!("Join the session of {}?", crate::core::mask_steam_id(&req.host))).font(body(16.0)).color(FG));
                ui.label(RichText::new("The launcher will install the loader if it is missing, point the game at this host, and ask Steam to start MGSV.").font(body(14.0)).color(DIM));
                ui.add_space(10.0);
                ui.horizontal(|ui| {
                    if ui.add(egui::Button::new(RichText::new("Join").font(head(16.0)).color(Color32::BLACK)).fill(AMB)).clicked() {
                        self.join = Some(req.clone());
                        self.phase = Phase::Working;
                        self.start(None);
                    }
                    if ui.button(RichText::new("Cancel").font(head(16.0))).clicked() {
                        ctx.send_viewport_cmd(egui::ViewportCommand::Close);
                    }
                });
                return;
            }

            let (rep, finished, need_browse, running) = {
                let s = self.shared.lock().unwrap();
                (s.report.clone(), s.finished, s.need_browse, s.running)
            };

            // steps
            egui::Frame::NONE.fill(PANEL).stroke(Stroke::new(1.0, LINE)).corner_radius(CornerRadius::same(4)).inner_margin(Margin::same(10)).show(ui, |ui| {
                for name in [STEP_FIND, STEP_REMOVE, STEP_BUILD, STEP_LOADER, STEP_VERIFY, STEP_UPDATE, STEP_PROTON, STEP_LINK] {
                    let remove_step = name == STEP_REMOVE;
                    if remove_step != self.removing && (remove_step || (self.removing && name != STEP_FIND)) {
                        continue;
                    }
                    if name == STEP_PROTON && cfg!(windows) {
                        continue;
                    }
                    let (tag, col, why) = match rep.steps.iter().find(|s| s.name == name).map(|s| &s.mark) {
                        Some(Mark::Pass) => ("OK", OK, String::new()),
                        Some(Mark::Warn(w)) => ("WARN", WARN, w.clone()),
                        Some(Mark::Fail(w)) => ("FAIL", BAD, w.clone()),
                        _ => (if running { "..." } else { "-" }, DIM, String::new()),
                    };
                    ui.horizontal_wrapped(|ui| {
                        ui.label(RichText::new(format!("{tag:<4}")).font(mono_b(12.0)).color(col));
                        ui.label(RichText::new(name).font(body(15.0)).color(FG));
                        if !why.is_empty() {
                            ui.label(RichText::new(why).font(body(14.0)).color(col));
                        }
                    });
                }
            });
            ui.add_space(8.0);

            // console
            ui.label(spaced("CONSOLE", mono(10.0), DIM, 2.0));
            egui::Frame::NONE.fill(BG2).stroke(Stroke::new(1.0, LINE)).corner_radius(CornerRadius::same(4)).inner_margin(Margin::same(8)).show(ui, |ui| {
                egui::ScrollArea::vertical().max_height(150.0).stick_to_bottom(true).auto_shrink([false, false]).show(ui, |ui| {
                    for l in &rep.lines {
                        ui.label(RichText::new(l).font(mono(11.5)).color(FG2));
                    }
                });
            });

            if need_browse {
                ui.add_space(6.0);
                ui.label(RichText::new("Choose the folder that holds mgsvtpp.exe:").font(body(14.0)).color(FG));
                ui.horizontal(|ui| {
                    ui.add(egui::TextEdit::singleline(&mut self.manual).font(mono(12.0)).desired_width(380.0).hint_text("Folder with mgsvtpp.exe").margin(Margin::symmetric(10, 8)));
                    if ui.button("Use this folder").clicked() && !self.manual.trim().is_empty() {
                        let p = PathBuf::from(self.manual.trim().trim_matches('"'));
                        self.shared.lock().unwrap().report = Report::default();
                        self.start(Some(p));
                    }
                });
            }

            ui.add_space(10.0);
            ui.with_layout(Layout::right_to_left(Align::Center), |ui| {
                // Done is always offered once the run has ended, for success and for failure
                let done = ui.add_enabled(finished || need_browse, egui::Button::new(RichText::new("Done").font(head(18.0)).color(Color32::BLACK)).fill(if finished || need_browse { AMB } else { PANEL_HI }).min_size(Vec2::new(110.0, 34.0)));
                if done.clicked() {
                    *self.exit_code.lock().unwrap() = if rep.failed() { 1 } else { 0 };
                    ctx.send_viewport_cmd(egui::ViewportCommand::Close);
                }
                if ui.add_enabled(!rep.lines.is_empty(), egui::Button::new(RichText::new(if self.copied { "Copied" } else { "Copy report" }).font(head(15.0))).min_size(Vec2::new(110.0, 34.0))).clicked() {
                    if let Ok(mut cb) = arboard::Clipboard::new() {
                        let _ = cb.set_text(rep.masked_text());
                        self.copied = true;
                    }
                }
                if finished {
                    let msg = if rep.failed() { ("Something failed. Nothing is half-installed: see the console.", BAD) } else { ("Finished.", OK) };
                    ui.label(RichText::new(msg.0).font(body(14.0)).color(msg.1));
                }
            });
        });
    }
}
