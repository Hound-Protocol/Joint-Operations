// SPDX-License-Identifier: GPL-3.0-only WITH LicenseRef-JO-Steamworks-MGSV-exception
// Copyright (C) 2026 Hound Protocol and contributors
//! The JO_Workbench window. Everything here is drawn by the app itself: its own title bar, fonts, colours and
//! icon, so it looks the same on Windows and Linux whatever the system theme, accent colour or installed fonts.
//! Colours and type follow the Joint Operations website.

use crate::core::*;
use crate::sound::{self, Snd};
use eframe::egui::{
    self, text::LayoutJob, Align, Align2, Color32, CornerRadius, FontData, FontDefinitions, FontFamily, FontId, Layout, Margin, Pos2, Rect,
    Response, Sense, Shape, Stroke, StrokeKind, TextFormat, Ui, Vec2,
};
use std::path::PathBuf;
use std::sync::{mpsc, Arc};

// ---- palette (website: --bg, --bg-2, --fg, --fg-2, --dim, --gd, --amb, --ok, --bad) ----
pub(crate) const BG: Color32 = Color32::from_rgb(0x0c, 0x0f, 0x10);
pub(crate) const BG2: Color32 = Color32::from_rgb(0x12, 0x17, 0x1a);
pub(crate) const PANEL: Color32 = Color32::from_rgb(0x16, 0x1d, 0x20);
pub(crate) const PANEL_HI: Color32 = Color32::from_rgb(0x1c, 0x25, 0x29);
pub(crate) const LINE: Color32 = Color32::from_rgb(0x26, 0x31, 0x36);
pub(crate) const GD: Color32 = Color32::from_rgb(0x4d, 0x5a, 0x60);
pub(crate) const FG: Color32 = Color32::from_rgb(0xe9, 0xed, 0xee);
pub(crate) const FG2: Color32 = Color32::from_rgb(0xc9, 0xd0, 0xd2);
pub(crate) const DIM: Color32 = Color32::from_rgb(0x8b, 0x95, 0x99);
pub(crate) const AMB: Color32 = Color32::from_rgb(0xc9, 0xa2, 0x4a);
pub(crate) const AMB_HI: Color32 = Color32::from_rgb(0xdd, 0xb6, 0x5c);
pub(crate) const OK: Color32 = Color32::from_rgb(0x7f, 0xbf, 0x8a);
pub(crate) const WARN: Color32 = Color32::from_rgb(0xd4, 0xae, 0x52);
pub(crate) const BAD: Color32 = Color32::from_rgb(0xd7, 0x7a, 0x6e);

const W: f32 = 780.0;
const H: f32 = 930.0;
const BAR: f32 = 46.0;

pub fn run() -> eframe::Result {
    let icon = eframe::icon_data::from_png_bytes(include_bytes!("../assets/icon.png")).unwrap_or_default();
    let opts = eframe::NativeOptions {
        viewport: egui::ViewportBuilder::default()
            .with_inner_size([W, H])
            .with_resizable(false)
            .with_decorations(false)
            .with_title("JO_Workbench")
            .with_app_id("jo-workbench")
            .with_icon(Arc::new(icon)),
        ..Default::default()
    };
    eframe::run_native("JO_Workbench", opts, Box::new(|cc| Ok(Box::new(App::new(cc)))))
}

pub(crate) fn mono(size: f32) -> FontId {
    FontId::new(size, FontFamily::Monospace)
}
pub(crate) fn mono_b(size: f32) -> FontId {
    FontId::new(size, FontFamily::Name("mono-b".into()))
}
pub(crate) fn head(size: f32) -> FontId {
    FontId::new(size, FontFamily::Name("head".into()))
}
pub(crate) fn body(size: f32) -> FontId {
    FontId::new(size, FontFamily::Proportional)
}

/// Text with letter spacing, for the small capital labels.
pub(crate) fn spaced(text: &str, font: FontId, color: Color32, spacing: f32) -> LayoutJob {
    let mut j = LayoutJob::default();
    j.append(text, 0.0, TextFormat { font_id: font, color, extra_letter_spacing: spacing, ..Default::default() });
    j
}

pub(crate) fn setup(ctx: &egui::Context) {
    let mut fonts = FontDefinitions::default(); // egui's own fonts stay as fallback for rare symbols
    let add = |f: &mut FontDefinitions, name: &str, bytes: &'static [u8]| {
        f.font_data.insert(name.into(), Arc::new(FontData::from_static(bytes)));
    };
    add(&mut fonts, "barlow", include_bytes!("../assets/fonts/BarlowSemiCondensed-Regular.ttf"));
    add(&mut fonts, "barlow-m", include_bytes!("../assets/fonts/BarlowSemiCondensed-Medium.ttf"));
    add(&mut fonts, "jbm", include_bytes!("../assets/fonts/JetBrainsMono-Regular.ttf"));
    add(&mut fonts, "jbm-b", include_bytes!("../assets/fonts/JetBrainsMono-Bold.ttf"));
    fonts.families.get_mut(&FontFamily::Proportional).unwrap().insert(0, "barlow".into());
    fonts.families.get_mut(&FontFamily::Monospace).unwrap().insert(0, "jbm".into());
    let fallback = fonts.families[&FontFamily::Proportional].clone();
    let mut h = vec!["barlow-m".to_string()];
    h.extend(fallback.iter().cloned());
    fonts.families.insert(FontFamily::Name("head".into()), h);
    let mut mb = vec!["jbm-b".to_string()];
    mb.extend(fonts.families[&FontFamily::Monospace].iter().cloned());
    fonts.families.insert(FontFamily::Name("mono-b".into()), mb);
    ctx.set_fonts(fonts);

    // One fixed dark look; never follow the system's light/dark setting.
    ctx.set_theme(egui::ThemePreference::Dark);
    let mut v = egui::Visuals::dark();
    v.panel_fill = BG;
    v.window_fill = PANEL;
    v.window_stroke = Stroke::new(1.0_f32, LINE);
    v.window_corner_radius = CornerRadius::same(6);
    v.window_shadow = egui::Shadow { offset: [0, 8], blur: 28, spread: 0, color: Color32::from_black_alpha(160) };
    v.popup_shadow = egui::Shadow::NONE;
    v.extreme_bg_color = BG2;
    v.faint_bg_color = PANEL;
    v.override_text_color = Some(FG2);
    v.hyperlink_color = AMB;
    v.selection.bg_fill = AMB.linear_multiply(0.35);
    v.selection.stroke = Stroke::new(1.0_f32, AMB);
    v.text_cursor.stroke = Stroke::new(2.0_f32, AMB);
    for (w, fill, stroke) in [
        (&mut v.widgets.noninteractive, PANEL, LINE),
        (&mut v.widgets.inactive, PANEL_HI, LINE),
        (&mut v.widgets.hovered, PANEL_HI, GD),
        (&mut v.widgets.active, PANEL_HI, AMB),
        (&mut v.widgets.open, PANEL_HI, AMB),
    ] {
        w.bg_fill = fill;
        w.weak_bg_fill = fill;
        w.bg_stroke = Stroke::new(1.0_f32, stroke);
        w.corner_radius = CornerRadius::same(3);
        w.fg_stroke = Stroke::new(1.0_f32, FG2);
        w.expansion = 0.0;
    }
    v.widgets.noninteractive.fg_stroke = Stroke::new(1.0_f32, FG2);
    ctx.set_visuals_of(egui::Theme::Dark, v);
    ctx.style_mut_of(egui::Theme::Dark, |s| {
        s.interaction.selectable_labels = false;
        s.spacing.item_spacing = Vec2::new(8.0, 8.0);
        s.spacing.button_padding = Vec2::new(12.0, 6.0);
        s.spacing.interact_size.y = 30.0;
        s.text_styles.insert(egui::TextStyle::Body, body(15.0));
        s.text_styles.insert(egui::TextStyle::Button, mono_b(12.0));
        s.text_styles.insert(egui::TextStyle::Monospace, mono(12.0));
        s.text_styles.insert(egui::TextStyle::Small, mono(10.0));
    });
}

// ---------------------------------------------------------------------------------------------------------

#[derive(PartialEq)]
enum Kind {
    Primary,
    Secondary,
    Danger,
}

/// A flat, self-drawn button, so it never picks up system styling.
fn button(ui: &mut Ui, label: &str, kind: Kind, enabled: bool, size: Vec2) -> Response {
    let (rect, resp) = ui.allocate_exact_size(size, if enabled { Sense::click() } else { Sense::hover() });
    let hot = enabled && resp.hovered();
    let down = enabled && resp.is_pointer_button_down_on();
    let (fill, stroke, text) = match (&kind, enabled) {
        (_, false) => (PANEL, LINE, GD),
        (Kind::Primary, _) => (if down { AMB } else if hot { AMB_HI } else { AMB }, AMB, BG),
        (Kind::Secondary, _) => (if hot { PANEL_HI } else { PANEL }, if hot { AMB } else { GD }, FG),
        (Kind::Danger, _) => (if hot { BAD.linear_multiply(0.15) } else { Color32::TRANSPARENT }, if hot { BAD } else { LINE }, BAD),
    };
    let p = ui.painter();
    p.rect(rect, CornerRadius::same(3), fill, Stroke::new(1.0_f32, stroke), StrokeKind::Inside);
    let g = ui.fonts(|f| f.layout_job(spaced(label, mono_b(12.0), text, 1.2)));
    p.galley(rect.center() - g.size() / 2.0, g, text);
    if resp.clicked() {
        sound::play(Snd::Click);
    }
    if enabled {
        resp.on_hover_cursor(egui::CursorIcon::PointingHand)
    } else {
        resp
    }
}

fn section(ui: &mut Ui, title: &str) {
    ui.add_space(4.0);
    ui.horizontal(|ui| {
        let (r, _) = ui.allocate_exact_size(Vec2::new(14.0, 12.0), Sense::hover());
        ui.painter().line_segment([Pos2::new(r.left(), r.center().y), Pos2::new(r.right() - 2.0, r.center().y)], Stroke::new(2.0_f32, AMB));
        ui.label(spaced(title, mono(10.5), DIM, 2.0));
        let (line, _) = ui.allocate_exact_size(Vec2::new((ui.available_width() - 10.0).max(0.0), 12.0), Sense::hover());
        ui.painter().line_segment([Pos2::new(line.left() + 6.0, line.center().y), Pos2::new(line.right(), line.center().y)], Stroke::new(1.0_f32, LINE));
    });
}

/// A status tile: small caption, large value, one line of detail and a coloured edge.
fn tile(ui: &mut Ui, w: f32, cap: &str, value: &str, detail: &str, c: Color32) {
    let (rect, _) = ui.allocate_exact_size(Vec2::new(w, 78.0), Sense::hover());
    let p = ui.painter_at(rect);
    p.rect(rect, CornerRadius::same(4), PANEL, Stroke::new(1.0_f32, LINE), StrokeKind::Inside);
    p.rect_filled(Rect::from_min_size(rect.min, Vec2::new(3.0, rect.height())), CornerRadius { nw: 4, sw: 4, ne: 0, se: 0 }, c);
    let x = rect.left() + 14.0;
    let g = ui.fonts(|f| f.layout_job(spaced(cap, mono(9.5), DIM, 1.8)));
    p.galley(Pos2::new(x, rect.top() + 11.0), g, DIM);
    p.text(Pos2::new(x, rect.top() + 27.0), Align2::LEFT_TOP, value, head(20.0), c);
    let mut job = egui::text::LayoutJob::simple_singleline(detail.to_string(), body(13.0), DIM);
    job.wrap = egui::text::TextWrapping { max_width: rect.right() - 10.0 - x, max_rows: 1, break_anywhere: true, overflow_character: Some('…') };
    let g = ui.fonts(|f| f.layout_job(job));
    p.galley(Pos2::new(x, rect.top() + 55.0), g, DIM);
}

/// The link light: a ring with a radar sweep and a pulse while searching, a solid lamp once settled.
fn link_light(p: &egui::Painter, c: Pos2, r: f32, col: Color32, live: bool, t: f64) {
    p.circle_filled(c, r + 6.0, col.linear_multiply(if live { 0.06 } else { 0.16 }));
    p.circle_stroke(c, r, Stroke::new(2.0_f32, col));
    if live {
        let ph = (t % 2.0) / 2.0;
        p.circle_stroke(c, r * ph as f32, Stroke::new(1.2_f32, col.linear_multiply(1.0 - ph as f32)));
        let a = (ph * std::f64::consts::TAU) as f32;
        for k in 0..10 {
            let b = a - k as f32 * 0.07;
            p.line_segment([c, c + Vec2::new(b.cos(), b.sin()) * r], Stroke::new(2.0_f32, col.linear_multiply(0.9 - k as f32 * 0.085)));
        }
    } else {
        p.circle_filled(c, r - 6.0, col);
    }
}

/// The download bar in the update banner: done of total, speed and time left
fn progress_bar(ui: &mut Ui, pr: Option<&Progress>, started: Option<std::time::Instant>) {
    use std::sync::atomic::Ordering::Relaxed;
    let (done, total) = pr.map(|p| (p.done.load(Relaxed) as f32, p.total.load(Relaxed) as f32)).unwrap_or((0.0, 0.0));
    let secs = started.map(|t| t.elapsed().as_secs_f32()).unwrap_or(0.0).max(0.1);
    let speed = done / secs;
    let mb = |b: f32| b / 1048576.0;
    let text = if total > 0.0 {
        let left = if speed > 0.0 { ((total - done) / speed).max(0.0) } else { 0.0 };
        format!("{:.1} of {:.1} MB · {:.1} MB/s · {:.0} s left", mb(done), mb(total), mb(speed), left)
    } else if done > 0.0 {
        format!("{:.1} MB · {:.1} MB/s", mb(done), mb(speed))
    } else {
        "connecting…".to_string()
    };
    let (rect, _) = ui.allocate_exact_size(Vec2::new(300.0, 22.0), Sense::hover());
    let p = ui.painter_at(rect);
    p.rect_filled(rect, CornerRadius::same(3), PANEL);
    let f = if total > 0.0 { (done / total).clamp(0.0, 1.0) } else { 0.0 };
    p.rect_filled(Rect::from_min_size(rect.min, Vec2::new(rect.width() * f, rect.height())), CornerRadius::same(3), AMB.linear_multiply(0.55));
    p.text(rect.center(), Align2::CENTER_CENTER, text, mono(10.5), FG);
}

fn draw_check(p: &egui::Painter, c: Pos2, s: f32, col: Color32) {
    p.add(Shape::line(vec![c + Vec2::new(-0.45 * s, 0.0), c + Vec2::new(-0.12 * s, 0.32 * s), c + Vec2::new(0.5 * s, -0.35 * s)], Stroke::new(2.2_f32, col)));
}


// ---------------------------------------------------------------------------------------------------------

struct App {
    game: Option<GameInstall>,
    status: Option<Status>,
    manual: String,
    tester: String,
    partner: String,
    own_id: Option<String>,
    own_name: String,
    friends: Vec<(String, String)>,
    game_up: bool,
    game_up_since: Option<std::time::SystemTime>,
    game_polled: std::time::Instant,
    display_warn: bool,
    icon_tex: Option<egui::TextureHandle>,
    exe_sha: Option<String>,
    sha_rx: Option<mpsc::Receiver<(String, Option<String>)>>,
    exe_ver: Option<String>,
    /// the loader in use (a newer one after UPDATE LOADER), shown in the title bar
    loader_now: String,
    /// when the loader-only check last ran (again every 10 minutes while the Workbench is open)
    loader_checked: std::time::Instant,
    show_guide: bool,
    report_ready: Option<(PathBuf, String)>,
    // the update download: its progress, when it started, and where it came from
    update_progress: Option<std::sync::Arc<Progress>>,
    update_started: Option<std::time::Instant>,
    // loader-only updates (from 6-0B): a newer loader release, its download
    newer_loader: Option<(String, String)>,
    newer_loader_rx: Option<mpsc::Receiver<Option<(String, String)>>>,
    loader_rx: Option<mpsc::Receiver<Result<(Vec<u8>, Vec<u8>), String>>>,
    log: Vec<(Color32, String)>,
    log_open: bool,
    include_dumps: bool,
    delete_logs: bool,
    confirm_remove: bool,
    confirm_report: bool,
    launched: bool,
    fitted: bool,
    newer: Option<Release>,
    newer_rx: Option<mpsc::Receiver<Option<Release>>>,
    update_rx: Option<mpsc::Receiver<Result<Vec<u8>, String>>>,
    last_report: Option<PathBuf>,
    /// What the report will say about the last game (link, loss, crashes, minutes)
    check: Option<String>,
    link: Option<LinkStatus>,
    link_child: Option<std::process::Child>,
    link_polled: std::time::Instant,
}

impl App {
    fn new(cc: &eframe::CreationContext) -> Self {
        setup(&cc.egui_ctx);
        let mut a = App {
            game: None,
            status: None,
            manual: String::new(),
            tester: load_tester(),
            partner: load_partner(),
            own_id: own_steam_id(&steam_roots()),
            own_name: own_account(&steam_roots()).map(|a| a.1).unwrap_or_default(),
            friends: own_steam_id(&steam_roots()).map(|id| steam_friends(&steam_roots(), &id)).unwrap_or_default(),
            game_up: false,
            game_up_since: None,
            game_polled: std::time::Instant::now(),
            display_warn: false,
            icon_tex: None,
            exe_sha: None,
            sha_rx: None,
            exe_ver: None,
            loader_now: LOADER_VERSION.to_string(),
            loader_checked: std::time::Instant::now(),
            show_guide: false,
            report_ready: None,
            update_progress: None,
            update_started: None,
            newer_loader: None,
            newer_loader_rx: None,
            loader_rx: None,
            log: Vec::new(),
            log_open: false,
            include_dumps: false,
            delete_logs: false,
            confirm_remove: false,
            confirm_report: false,
            launched: false,
            fitted: false,
            newer: None,
            newer_rx: None,
            update_rx: None,
            last_report: None,
            check: None,
            link: None,
            link_child: None,
            link_polled: std::time::Instant::now(),
        };
        sound::set_on(load_sound_on());
        cleanup_after_update();
        if running_from_zip() {
            a.say(BAD, "You are running the Workbench from inside the zip. Extract it (right-click > Extract All) or download the single JO_Workbench.exe, then run it from there: otherwise settings and updates are lost.");
        }
        #[cfg(not(windows))]
        if !in_app_menu() {
            a.say(DIM, "Tip: ADD TO APP MENU (below the Proton panel) puts the Workbench in your app menu with its icon.");
        }
        a.say(DIM, format!("JO_Workbench v{} · {PROBE} · loader {LOADER_VERSION}", env!("CARGO_PKG_VERSION")));
        if let Ok(from) = std::env::var("JO_UPDATED_FROM") {
            a.say(OK, format!("Updated from {from} to {PROBE}."));
        }
        let (tx, rx) = mpsc::channel();
        let ctx = cc.egui_ctx.clone();
        std::thread::spawn(move || {
            let _ = tx.send(newer_build());
            ctx.request_repaint();
        });
        a.newer_rx = Some(rx);
        a.set_game(find_game());
        if let Some(g) = &a.game {
            let installed = installed_loader_version(g);
            let (tx, rx) = mpsc::channel();
            let ctx = cc.egui_ctx.clone();
            std::thread::spawn(move || {
                let _ = tx.send(newer_loader(installed.as_deref()));
                ctx.request_repaint();
            });
            a.newer_loader_rx = Some(rx);
        }
        match &a.game {
            Some(g) => a.say(OK, format!("Found MGSV in {}", g.dir.display())),
            None => a.say(WARN, "MGSV was not found in your Steam libraries. Paste the game folder (the one with mgsvtpp.exe) and press USE."),
        }
        // An older Joint Operations loader in the game folder is brought up to this kit's version by itself
        if let Some(g) = a.game.clone() {
            let st = status(&g);
            let behind = matches!(st.loader, LoaderState::OlderJo(_)) || (matches!(st.loader, LoaderState::Current) && matches!(st.xinput, LoaderState::NotInstalled | LoaderState::OlderJo(_)));
            if behind && !game_running() {
                match install(&g) {
                    Ok(_) => a.say(OK, format!("Updated the loader in the game folder to {LOADER_VERSION}.")),
                    Err(e) => a.say(BAD, format!("Could not update the loader: {e}")),
                }
                a.refresh();
            }
        }
        a
    }

    fn say(&mut self, c: Color32, s: impl Into<String>) {
        if c == BAD {
            self.log_open = true; // errors open the activity log; it stays closed otherwise
        }
        self.log.push((c, s.into()));
    }

    fn set_game(&mut self, g: Option<GameInstall>) {
        self.game = g;
        self.exe_sha = None;
        self.exe_ver = None;
        self.refresh();
        if let Some(g) = &self.game {
            let exe = g.dir.join("mgsvtpp.exe");
            let (tx, rx) = mpsc::channel();
            std::thread::spawn(move || {
                let _ = tx.send(exe_facts(&exe).unwrap_or_else(|e| (format!("error: {e}"), None)));
            });
            self.sha_rx = Some(rx);
            self.manual = g.dir.display().to_string();
        }
        self.check_game_settings();
        self.display_warn = self.game.as_ref().and_then(last_display_mode).is_some_and(|d| d.starts_with("exclusive"));
    }

    /// The game folder's settings must match the Workbench: missing ini restored, partner written (test run 10)
    fn check_game_settings(&mut self) {
        if let Some(g) = self.game.clone() {
            match ensure_game_settings(&g, &self.partner) {
                Ok(Some(what)) => self.say(WARN, format!("Fixed the game folder: {what}.")),
                Ok(None) => {}
                Err(e) => self.say(BAD, format!("{} The in-game link test will not know your partner.", explain_io(&e))),
            }
        }
    }

    fn refresh(&mut self) {
        self.status = self.game.as_ref().map(status);
        self.loader_now = active_loader_version(self.game.as_ref());
        self.check = self.game.as_ref().and_then(last_session_check);
    }

    fn run(&mut self, r: Result<Vec<String>, String>) {
        match r {
            Ok(lines) => {
                sound::play(Snd::Done);
                lines.into_iter().for_each(|l| self.say(OK, l))
            }
            Err(e) => {
                sound::play(Snd::Failed);
                self.say(BAD, explain_io(&e))
            }
        }
        self.refresh();
    }

    /// Reads JointOps\\link-status.txt twice a second, and notices when the connection test program has ended.
    /// Watches the game starting and stopping: a session that left no new loader log ran without the loader.
    fn poll_game(&mut self) {
        if self.game_polled.elapsed().as_secs() < 2 {
            return;
        }
        self.game_polled = std::time::Instant::now();
        let up = game_running();
        if up && !self.game_up {
            self.game_up = true;
            self.game_up_since = Some(std::time::SystemTime::now());
        } else if !up && self.game_up {
            self.game_up = false;
            if let (Some(g), Some(since)) = (self.game.clone(), self.game_up_since) {
                let fresh = log_written(&g).is_some_and(|t| t + std::time::Duration::from_secs(10) >= since);
                if !fresh && matches!(self.status.as_ref().map(|s| &s.loader), Some(LoaderState::Current)) {
                    sound::play(Snd::Failed);
                    self.say(BAD, if cfg!(windows) { "MGSV ran, but the loader did not (no new log). Press INSTALL again, and check your antivirus." } else {
                        "MGSV ran, but the loader did not (no new log). Set the Proton launch option: COPY it below and paste it into Steam > MGSV > Properties > Launch Options."
                    });
                }
                self.display_warn = last_display_mode(&g).is_some_and(|d| d.starts_with("exclusive"));
                self.refresh();
                if fresh && matches!(self.status.as_ref().map(|s| &s.loader), Some(LoaderState::Current)) {
                    self.auto_report();
                }
            }
        }
    }

    fn poll_link(&mut self, ctx: &egui::Context) {
        self.poll_game();
        if self.link_polled.elapsed().as_millis() >= 500 {
            self.link_polled = std::time::Instant::now();
            let prev = self.link.as_ref().map(|l| l.state.clone());
            self.link = self.game.as_ref().and_then(link_status);
            if let Some(child) = &mut self.link_child {
                if let Ok(Some(code)) = child.try_wait() {
                    self.link_child = None;
                    let ok = code.success();
                    self.say(if ok { OK } else { BAD }, if ok { "Connection test: CONNECTED. Start the game and press F9 together.".to_string() } else {
                        format!("Connection test: no link. {}", self.link.as_ref().map(|l| l.reason.clone()).filter(|r| !r.is_empty()).unwrap_or_else(|| if cfg!(windows) { "See the light for details.".into() } else { "If the light never moved, Proton could not start the test: see JointOps/linktest-proton.log.".into() }))
                    });
                }
            }
            let now = self.link.as_ref().map(|l| l.state.clone());
            if now != prev {
                match now.as_deref() {
                    Some("connected") => sound::play(Snd::Connected),
                    Some("done-ok") if prev.as_deref() != Some("connected") => sound::play(Snd::Connected),
                    Some("done-fail") => sound::play(Snd::Failed),
                    Some("searching") if prev.as_deref() == Some("relay") => sound::play(Snd::Tick),
                    _ => {}
                }
                if let Some(l) = &self.link {
                    if l.source == "game" && l.state == "connected" {
                        self.say(OK, format!("In game: CONNECTED to {} ({} ms).", l.partner, l.rtt));
                    }
                }
            }
        }
        let live = self.link_child.is_some() || self.link.as_ref().is_some_and(|l| l.running());
        ctx.request_repaint_after(std::time::Duration::from_millis(if live { 33 } else { 500 }));
    }

    fn stop_link(&mut self) {
        if let Some(g) = &self.game {
            stop_link_test(g);
        }
        if let Some(mut c) = self.link_child.take() {
            for _ in 0..30 {
                if let Ok(Some(_)) = c.try_wait() {
                    return;
                }
                std::thread::sleep(std::time::Duration::from_millis(100));
            }
            let _ = c.kill();
        }
    }

    /// Things the tester should know, each on its own line under the link panel (not crammed into it)
    fn notes(&self) -> Vec<(Color32, String)> {
        let mut n = Vec::new();
        if let (Some(sha), Some(v)) = (&self.exe_sha, &self.exe_ver) {
            if sha != PINNED_GAME_SHA && v == "1.0.15.4" {
                n.push((BAD, "mgsvtpp.exe is 1.0.15.4 but was changed, by mods or a patch. Uninstall mods first (SnakeBite: restore original game files), then Steam > MGSV > Properties > Installed Files > Verify.".to_string()));
            }
        }
        if let Some(st) = &self.status {
            if !st.mods.is_empty() {
                n.push((WARN, format!("{} found in the game folder. Test on a clean game: uninstall the mods with SnakeBite first, and keep a copy of your mod files.", st.mods.join(" and "))));
            }
            if st.proton == Some(false) {
                n.push((WARN, "No Proton prefix for MGSV yet: start the game once from Steam.".to_string()));
            }
            if st.launch_option == Some(1) {
                n.push((WARN, "Your Steam launch option is from an older kit: COPY the new one below and paste it in Steam (it adds the controller counter).".to_string()));
            }
            if matches!(st.xinput, LoaderState::Foreign) {
                n.push((WARN, "Another mod's xinput1_3.dll is in the game folder: INSTALL backs it up, REMOVE puts it back.".to_string()));
            }
        }
        if self.display_warn {
            n.push((WARN, "Last time MGSV ran in exclusive fullscreen, where the link window may not show. Switch it to borderless (MGSV > Options > Graphics).".to_string()));
        }
        if let Some(l) = &self.link {
            if !l.partner_version.is_empty() && l.partner_version != self.loader_now {
                if parse_version(&l.partner_version) < parse_version("0.1.0") {
                    n.push((WARN, format!("Your partner's kit (loader {}) cannot measure link quality: they press UPDATE NOW.", l.partner_version)));
                } else {
                    n.push((DIM, format!("Partner on loader {}, you on {}: you link fine. Update when convenient.", l.partner_version, self.loader_now)));
                }
            }
        }
        n
    }

    fn link_panel(&mut self, ui: &mut Ui, ctx: &egui::Context, full: f32) {
        self.poll_link(ctx);
        let l = self.link.clone().unwrap_or_default();
        let st = l.state.as_str();
        let (col, headline, live) = match st {
            "relay" => (AMB, "PREPARING", true),
            "searching" => (AMB, "SEARCHING…", true),
            "failed" => (WARN, "NO LINK YET", true),
            "connected" if l.quality_received > 0 => (OK, "LINK · TESTING", true),
            "connected" => (OK, "CONNECTED", false),
            "done-ok" => (OK, "LINK CONFIRMED", false),
            "done-fail" => (BAD, "FAILED", false),
            "stale" => (GD, "INTERRUPTED", false),
            _ if self.link_child.is_some() => (AMB, "STARTING", true),
            _ => (GD, "NOT TESTED", false),
        };
        let detail = match st {
            "connected" | "done-ok" if l.quality_received > 0 => format!("ping {} ms · {:.1}% lost · jitter {:.0} ms · {}", l.ping, l.loss.max(0.0), l.jitter, if l.relayed { format!("relayed ({})", l.pop) } else { "direct".into() }),
            "connected" | "done-ok" => format!("ping {} ms · {}", if l.ping > 0 { l.ping } else { l.rtt }, if l.relayed { format!("relayed by Steam ({})", l.pop) } else { "direct".into() }),
            "failed" | "done-fail" if !l.reason.is_empty() => l.reason.clone(),
            "done-fail" if l.source == "workbench" => format!("no answer from {} within a minute: both press TEST CONNECTION within a few seconds of each other", l.partner),
            "done-fail" => format!("no answer from {}: is your partner in the game, with your ID set?", l.partner),
            "relay" => "starting Steam's relays".into(),
            "searching" | "failed" => format!("partner {} · attempt {}", l.partner, l.attempt),
            "stale" => "the test stopped without a result (game closed?)".into(),
            _ => "Test before you play: both press TEST CONNECTION. In the game the test starts by itself and shows here too.".into(),
        };
        let from = match l.source.as_str() {
            "game" => "IN GAME",
            "workbench" => "BEFORE THE GAME",
            _ => "LINK",
        };
        section(ui, "LINK  ·  CONNECTION TEST");
        // the detail wraps in the space left of the buttons, and the panel grows to fit it
        let text_w = full - 88.0 - 200.0 - 14.0;
        let detail_g = ui.fonts(|f| f.layout(detail.clone(), body(13.0), FG2, text_w));
        let has_result = matches!(st, "done-ok" | "done-fail" | "connected");
        let height = (53.0 + detail_g.size().y + 10.0).max(if has_result { 104.0 } else { 76.0 });
        let (rect, _) = ui.allocate_exact_size(Vec2::new(full, height), Sense::hover());
        let p = ui.painter_at(rect);
        p.rect(rect, CornerRadius::same(4), PANEL, Stroke::new(1.0_f32, LINE), StrokeKind::Inside);
        p.rect_filled(Rect::from_min_size(rect.min, Vec2::new(3.0, rect.height())), CornerRadius { nw: 4, sw: 4, ne: 0, se: 0 }, col);
        let t = ui.input(|i| i.time);
        link_light(&p, Pos2::new(rect.left() + 46.0, rect.center().y), 22.0, col, live, t);
        let x = rect.left() + 88.0;
        let g = ui.fonts(|f| f.layout_job(spaced(from, mono(9.5), DIM, 1.8)));
        p.galley(Pos2::new(x, rect.top() + 10.0), g, DIM);
        p.text(Pos2::new(x, rect.top() + 25.0), Align2::LEFT_TOP, headline, head(22.0), col);
        p.galley(Pos2::new(x, rect.top() + 53.0), detail_g, FG2);
        if !l.me.is_empty() && l.me != "unknown" {
            p.text(Pos2::new(rect.right() - 200.0, rect.top() + 10.0), Align2::LEFT_TOP, format!("you {} → {}", l.me, l.partner), mono(10.5), DIM);
        }
        // the button sits inside the panel, on the right
        let br = Rect::from_min_size(Pos2::new(rect.right() - 200.0, rect.top() + 32.0), Vec2::new(186.0, 32.0));
        let running = self.link_child.is_some();
        let can = self.game.is_some() && clean_steam_id(&self.partner).is_some();
        let label = if running { "STOP" } else { "TEST CONNECTION" };
        let resp = ui.put(br, |ui: &mut Ui| button(ui, label, if running { Kind::Secondary } else { Kind::Primary }, running || can, br.size()));
        if has_result {
            let cr = Rect::from_min_size(Pos2::new(rect.right() - 200.0, rect.top() + 70.0), Vec2::new(186.0, 24.0));
            if ui.put(cr, |ui: &mut Ui| button(ui, "COPY RESULT", Kind::Secondary, true, cr.size())).clicked() {
                ctx.copy_text(link_result_line(&l, &self.loader_now));
                sound::play(Snd::Copy);
                self.say(OK, "Link result copied: paste it in Discord.");
            }
        }
        ui.advance_cursor_after_rect(rect);   // ui.put moved the cursor to below the button, inside the card
        if resp.clicked() {
            if running {
                self.stop_link();
                self.say(DIM, "Connection test stopped.");
            } else if let Some(g) = self.game.clone() {
                match start_link_test(&g, &self.partner) {
                    Ok(c) => {
                        self.link_child = Some(c);
                        self.link = None;
                        self.say(OK, format!("Connection test started with {}: your partner presses TEST CONNECTION too. Up to a minute.", mask_steam_id(&clean_steam_id(&self.partner).unwrap_or_default())));
                    }
                    Err(e) => self.say(BAD, e),
                }
            }
        }
    }

    fn launch_now(&mut self) {
        self.check_game_settings();
        if self.link_child.is_some() {
            self.stop_link(); // so Steam does not see MGSV twice
            self.say(DIM, "Stopped the connection test before starting the game.");
        }
        match launch() {
            Ok(()) => {
                self.launched = true;
                self.say(OK, "Asked Steam to start MGSV. In free roam press F11 and follow the panel at the top of the screen. Quit fully when done: the report is made by itself.");
            }
            Err(e) => self.say(BAD, e),
        }
    }

    /// When the game closes after a session with the loader: make the report straight away and offer the summary
    fn auto_report(&mut self) {
        self.refresh();
        match make_report(self.game.as_ref(), self.include_dumps, &report_dir(), &self.tester) {
            Ok(p) => {
                sound::play(Snd::Done);
                let who = { let c = clean_name(&self.tester); if c.is_empty() { "anonymous".to_string() } else { c } };
                let summary = format!("{PROBE} · {who} · {}", self.check.clone().unwrap_or_else(|| "no game log".into()));
                self.say(OK, format!("Report made by itself: {}", p.display()));
                self.last_report = Some(p.clone());
                self.report_ready = Some((p, summary));
            }
            Err(e) => self.say(BAD, format!("Could not make the report: {e}. Press MAKE REPORT.")),
        }
    }

    fn make_report_now(&mut self) {
        match make_report(self.game.as_ref(), self.include_dumps, &report_dir(), &self.tester) {
            Ok(p) => {
                sound::play(Snd::Done);
                self.say(OK, format!("Report written: {}", p.display()));
                if let Some(c) = &self.check {
                    self.say(if c.starts_with("link confirmed") && c.contains("ended cleanly") { OK } else { WARN }, format!("Last game: {c}"));
                }
                self.say(OK, "Post this zip in #probe-reports on Discord.");
                self.last_report = Some(p);
            }
            Err(e) => self.say(BAD, e),
        }
        self.refresh();
    }

    fn title_bar(&mut self, ctx: &egui::Context) {
        egui::TopBottomPanel::top("bar").exact_height(BAR).frame(egui::Frame::new().fill(BG2)).show(ctx, |ui| {
            let rect = ui.max_rect();
            let drag = ui.interact(rect, ui.id().with("drag"), Sense::click_and_drag());
            if drag.drag_started() {
                ctx.send_viewport_cmd(egui::ViewportCommand::StartDrag);
            }
            let p = ui.painter();
            p.line_segment([rect.left_bottom(), rect.right_bottom()], Stroke::new(1.0_f32, LINE));
            // the app icon (Probe 5-1A), the same picture as the taskbar's
            let tex = self.icon_tex.get_or_insert_with(|| {
                let img = image::load_from_memory(include_bytes!("../assets/icon-256.png")).map(|i| i.to_rgba8()).unwrap_or_default();
                let ci = egui::ColorImage::from_rgba_unmultiplied([img.width() as usize, img.height() as usize], img.as_raw());
                ctx.load_texture("app-icon", ci, egui::TextureOptions::LINEAR)
            });
            p.image(tex.id(), Rect::from_center_size(Pos2::new(rect.left() + 26.0, rect.center().y), Vec2::splat(32.0)), Rect::from_min_max(Pos2::ZERO, Pos2::new(1.0, 1.0)), Color32::WHITE);
            let g = ui.fonts(|f| f.layout_job(spaced("JO_WORKBENCH", mono_b(14.0), FG, 2.2)));
            let g2 = ui.fonts(|f| f.layout_job(spaced("MGSV: JOINT OPERATIONS · TEST KIT", mono(9.0), DIM, 1.6)));
            let title_w = g.size().x.max(g2.size().x);
            p.galley(Pos2::new(rect.left() + 50.0, rect.center().y - 15.0), g, FG);
            p.galley(Pos2::new(rect.left() + 50.0, rect.center().y + 3.0), g2, DIM);

            // build badge, after the whole title block, with room on both sides
            let x = rect.left() + 50.0 + title_w + 20.0;
            let label = format!("{}", PROBE.to_uppercase());
            let bg = ui.fonts(|f| f.layout_job(spaced(&label, mono_b(11.0), AMB, 1.5)));
            let br = Rect::from_min_size(Pos2::new(x, rect.center().y - (bg.size().y + 8.0) / 2.0), bg.size() + Vec2::new(16.0, 8.0));
            p.rect(br, CornerRadius::same(2), AMB.linear_multiply(0.08), Stroke::new(1.0_f32, AMB.linear_multiply(0.7)), StrokeKind::Inside);
            p.galley(br.min + Vec2::new(8.0, 4.0), bg, AMB);
            // the software's own versions, stacked to the right of the build it tests
            let v1 = ui.fonts(|f| f.layout_job(spaced(&format!("WORKBENCH v{}", env!("CARGO_PKG_VERSION")), mono(9.5), DIM, 1.4)));
            let v2 = ui.fonts(|f| f.layout_job(spaced(&format!("LOADER {}", self.loader_now), mono(9.5), DIM, 1.4)));
            p.galley(Pos2::new(br.right() + 14.0, rect.center().y - 13.0), v1, DIM);
            p.galley(Pos2::new(br.right() + 14.0, rect.center().y + 2.0), v2, DIM);

            // window buttons
            let bw = 46.0;
            {
                // speaker: sounds on or off
                let r = Rect::from_min_size(Pos2::new(rect.right() - bw * 3.0, rect.top()), Vec2::new(bw, BAR - 1.0));
                let resp = ui.interact(r, ui.id().with("snd"), Sense::click()).on_hover_text(if sound::is_on() { "Sounds on (click to mute)" } else { "Sounds off (click to turn on)" });
                if resp.hovered() {
                    ui.painter().rect_filled(r, CornerRadius::ZERO, PANEL_HI);
                }
                let col = if resp.hovered() { FG } else { DIM };
                let c = r.center();
                let body = [c + Vec2::new(-7.0, -2.5), c + Vec2::new(-4.0, -2.5), c + Vec2::new(0.0, -6.0), c + Vec2::new(0.0, 6.0), c + Vec2::new(-4.0, 2.5), c + Vec2::new(-7.0, 2.5)];
                ui.painter().add(egui::Shape::closed_line(body.to_vec(), Stroke::new(1.3_f32, col)));
                if sound::is_on() {
                    for (k, rad) in [(0, 4.0_f32), (1, 7.5)] {
                        let pts: Vec<Pos2> = (0..=8).map(|j| { let a = -0.75 + 1.5 * j as f32 / 8.0; c + Vec2::new(rad * a.cos(), rad * a.sin()) + Vec2::new(1.5, 0.0) }).collect();
                        ui.painter().add(egui::Shape::line(pts, Stroke::new(1.3_f32, col.linear_multiply(if k == 0 { 1.0 } else { 0.7 }))));
                    }
                } else {
                    ui.painter().line_segment([c + Vec2::new(3.0, -3.5), c + Vec2::new(9.0, 3.5)], Stroke::new(1.3_f32, col));
                    ui.painter().line_segment([c + Vec2::new(3.0, 3.5), c + Vec2::new(9.0, -3.5)], Stroke::new(1.3_f32, col));
                }
                if resp.clicked() {
                    let on = !sound::is_on();
                    sound::set_on(on);
                    save_sound_on(on);
                    sound::play(Snd::Click);
                }
            }
            for (i, close) in [(0, true), (1, false)] {
                let r = Rect::from_min_size(Pos2::new(rect.right() - bw * (i as f32 + 1.0), rect.top()), Vec2::new(bw, BAR - 1.0));
                let resp = ui.interact(r, ui.id().with(("win", i)), Sense::click());
                let col = if resp.hovered() {
                    ui.painter().rect_filled(r, CornerRadius::ZERO, if close { BAD.linear_multiply(0.85) } else { PANEL_HI });
                    FG
                } else {
                    DIM
                };
                let c = r.center();
                if close {
                    let s = 5.5;
                    ui.painter().line_segment([c + Vec2::new(-s, -s), c + Vec2::new(s, s)], Stroke::new(1.4_f32, col));
                    ui.painter().line_segment([c + Vec2::new(-s, s), c + Vec2::new(s, -s)], Stroke::new(1.4_f32, col));
                    if resp.clicked() {
                        ctx.send_viewport_cmd(egui::ViewportCommand::Close);
                    }
                } else {
                    ui.painter().line_segment([c + Vec2::new(-6.0, 0.0), c + Vec2::new(6.0, 0.0)], Stroke::new(1.4_f32, col));
                    if resp.clicked() {
                        ctx.send_viewport_cmd(egui::ViewportCommand::Minimized(true));
                    }
                }
            }
        });
    }

    fn activity(&mut self, ctx: &egui::Context) {
        let h = if self.log_open { 112.0 } else { 34.0 };
        egui::TopBottomPanel::bottom("activity")
            .exact_height(h)
            .frame(egui::Frame::new().fill(BG2).inner_margin(Margin { left: 20, right: 20, top: 8, bottom: 8 }))
            .show(ctx, |ui| {
                let top = ui.max_rect().top() - 8.0;
                ui.painter().line_segment([Pos2::new(0.0, top), Pos2::new(W, top)], Stroke::new(1.0_f32, LINE));
                let hdr = ui.horizontal(|ui| {
                    ui.label(spaced(&format!("{} ACTIVITY", if self.log_open { "▾" } else { "▸" }), mono(10.0), DIM, 2.0));
                    ui.label(spaced(&format!("{}", self.log.len()), mono(10.0), GD, 1.0));
                });
                if ui.interact(hdr.response.rect, ui.id().with("loghdr"), Sense::click()).on_hover_cursor(egui::CursorIcon::PointingHand).clicked() {
                    self.log_open = !self.log_open;
                }
                if self.log_open {
                    egui::ScrollArea::vertical().stick_to_bottom(true).auto_shrink([false, false]).show(ui, |ui| {
                        ui.spacing_mut().item_spacing.y = 3.0;
                        for (c, l) in &self.log {
                            ui.horizontal_top(|ui| {
                                let (r, _) = ui.allocate_exact_size(Vec2::new(10.0, 14.0), Sense::hover());
                                ui.painter().circle_filled(Pos2::new(r.left() + 3.0, r.center().y), 2.5, *c);
                                ui.add(egui::Label::new(egui::RichText::new(l).font(mono(11.5)).color(if *c == DIM { DIM } else { FG2 })).wrap());
                            });
                        }
                    });
                }
            });
    }
}

/// Closing the Workbench ends a running connection test, so it never stays signed in to Steam as MGSV.
impl Drop for App {
    fn drop(&mut self) {
        self.stop_link();
    }
}

impl eframe::App for App {
    fn clear_color(&self, _: &egui::Visuals) -> [f32; 4] {
        Color32::from_rgb(0x0c, 0x0f, 0x10).to_normalized_gamma_f32()
    }

    fn update(&mut self, ctx: &egui::Context, _: &mut eframe::Frame) {
        if let Some(rx) = &self.sha_rx {
            if let Ok((s, v)) = rx.try_recv() {
                self.exe_sha = Some(s);
                self.exe_ver = v;
                self.sha_rx = None;
            } else {
                ctx.request_repaint_after(std::time::Duration::from_millis(150));
            }
        }

        // Small screens (1366x768 laptops): scale the whole window down to fit, once
        if !self.fitted {
            if let Some(m) = ctx.input(|i| i.viewport().monitor_size) {
                self.fitted = true;
                let z = ((m.y - 72.0) / H).min((m.x - 40.0) / W).min(1.0).max(0.6);
                if z < 1.0 {
                    ctx.set_zoom_factor(z);
                    ctx.send_viewport_cmd(egui::ViewportCommand::InnerSize(Vec2::new(W, H) * z));
                }
            }
        }
        if let Some(rx) = &self.newer_rx {
            if let Ok(n) = rx.try_recv() {
                if let Some(r) = &n {
                    sound::play(Snd::Notify);
                    self.log.push((WARN, format!("{} is out. This build is {PROBE} (Workbench {}): update before testing.", r.name, env!("CARGO_PKG_VERSION"))));
                }
                self.newer = n;
                self.newer_rx = None;
            }
        }

        // a loader-only update can come out while the Workbench is open (the lead started his before 0.4.1 was out)
        if self.newer_loader_rx.is_none() && self.newer_loader.is_none() && self.loader_checked.elapsed().as_secs() >= 600 {
            if let Some(g) = &self.game {
                self.loader_checked = std::time::Instant::now();
                let installed = installed_loader_version(g);
                let (tx, rx) = mpsc::channel();
                let ctx2 = ctx.clone();
                std::thread::spawn(move || {
                    let _ = tx.send(newer_loader(installed.as_deref()));
                    ctx2.request_repaint();
                });
                self.newer_loader_rx = Some(rx);
            }
        }
        if let Some(rx) = &self.newer_loader_rx {
            if let Ok(n) = rx.try_recv() {
                if let Some((_, v)) = &n {
                    self.log.push((WARN, format!("Loader {v} is out (this kit has {LOADER_VERSION}): press UPDATE LOADER.")));
                }
                self.newer_loader = n;
                self.newer_loader_rx = None;
            }
        }
        if let Some(rx) = &self.loader_rx {
            if let Ok(r) = rx.try_recv() {
                self.loader_rx = None;
                self.update_progress = None;
                let ver = self.newer_loader.as_ref().map(|x| x.1.clone()).unwrap_or_default();
                match (r, self.game.clone()) {
                    (Ok((a, b)), Some(g)) => {
                        let res = install_loader_files(&g, &ver, &a, &b);
                        if res.is_ok() {
                            self.newer_loader = None;
                        }
                        self.run(res);
                    }
                    (Err(e), _) => {
                        sound::play(Snd::Failed);
                        self.say(BAD, format!("Loader update failed: {e}"));
                    }
                    (_, None) => self.say(BAD, "No game folder: set it first."),
                }
                self.refresh();
            } else {
                ctx.request_repaint_after(std::time::Duration::from_millis(100));
            }
        }
        if self.update_rx.is_some() {
            ctx.request_repaint_after(std::time::Duration::from_millis(100));
        }
        if let Some(rx) = &self.update_rx {
            if let Ok(r) = rx.try_recv() {
                self.update_rx = None;
                if r.is_ok() {
                    let secs = self.update_started.map(|t| t.elapsed().as_secs_f32()).unwrap_or(0.0);
                    let mb = self.update_progress.as_ref().map(|p| p.done.load(std::sync::atomic::Ordering::Relaxed) as f32 / 1048576.0).unwrap_or(0.0);
                    let to = self.newer.as_ref().map(|n| n.name.clone()).unwrap_or_default();
                    self.say(OK, format!("Downloaded {mb:.1} MB in {secs:.0} s; checksum verified. {PROBE} (v{}) → {to}. Restarting…", env!("CARGO_PKG_VERSION")));
                }
                self.update_progress = None;
                let done = r.and_then(|bytes| {
                    let exe = program_file()?;
                    apply_update(&exe, &bytes)
                });
                match done {
                    Ok(exe) => {
                        sound::play(Snd::Done);
                        // start the new Workbench, then close this one; it updates the loader by itself
                        match std::process::Command::new(&exe).env("JO_UPDATED_FROM", PROBE).spawn() {
                            Ok(_) => ctx.send_viewport_cmd(egui::ViewportCommand::Close),
                            Err(e) => self.say(WARN, format!("Updated. Start the Workbench again ({e}).")),
                        }
                    }
                    Err(e) => {
                        sound::play(Snd::Failed);
                        self.say(BAD, format!("Update failed: {e}"));
                    }
                }
            }
        }
        self.title_bar(ctx);
        if let Some(Release { name, url, tag }) = self.newer.clone() {
            egui::TopBottomPanel::top("newer").exact_height(36.0).frame(egui::Frame::new().fill(AMB.linear_multiply(0.14)).inner_margin(Margin::symmetric(22, 4))).show(ctx, |ui| {
                ui.horizontal_centered(|ui| {
                    ui.label(spaced(&format!("{} IS OUT", name.to_uppercase()), mono_b(11.0), AMB, 1.6));
                    ui.label(egui::RichText::new(format!("You have {PROBE} (v{}).", env!("CARGO_PKG_VERSION"))).font(body(14.0)).color(FG2));
                    ui.with_layout(Layout::right_to_left(Align::Center), |ui| {
                        if button(ui, "GET IT", Kind::Secondary, true, Vec2::new(80.0, 26.0)).clicked() {
                            let _ = open::that(&url);
                        }
                        let busy = self.update_rx.is_some();
                        if busy {
                            progress_bar(ui, self.update_progress.as_deref(), self.update_started);
                        } else if button(ui, "UPDATE NOW", Kind::Primary, true, Vec2::new(120.0, 26.0)).clicked() {
                            if game_running() {
                                sound::play(Snd::Failed);
                                self.say(BAD, "The game is running: quit it fully, then update.");
                            } else {
                                self.stop_link();
                                let (tx, rx) = mpsc::channel();
                                let ctx2 = ctx.clone();
                                let tag = tag.clone();
                                let pr = std::sync::Arc::new(Progress::default());
                                let pr2 = pr.clone();
                                std::thread::spawn(move || {
                                    let _ = tx.send(download_update_progress(&tag, &pr2));
                                    ctx2.request_repaint();
                                });
                                self.update_rx = Some(rx);
                                self.update_progress = Some(pr);
                                self.update_started = Some(std::time::Instant::now());
                                self.say(DIM, format!("Downloading {name} from the project's GitHub releases…"));
                            }
                        }
                    });
                });
            });
        }
        if self.newer.is_none() {
            if let Some((tag, ver)) = self.newer_loader.clone() {
                egui::TopBottomPanel::top("newer-loader").exact_height(36.0).frame(egui::Frame::new().fill(AMB.linear_multiply(0.14)).inner_margin(Margin::symmetric(22, 4))).show(ctx, |ui| {
                    ui.horizontal_centered(|ui| {
                        ui.label(spaced(&format!("LOADER {ver} IS OUT"), mono_b(11.0), AMB, 1.6));
                        ui.label(egui::RichText::new(format!("You have {}. About 1 MB.", self.game.as_ref().and_then(installed_loader_version).unwrap_or_else(|| LOADER_VERSION.into()))).font(body(14.0)).color(FG2));
                        ui.with_layout(Layout::right_to_left(Align::Center), |ui| {
                            if self.loader_rx.is_some() {
                                progress_bar(ui, self.update_progress.as_deref(), self.update_started);
                            } else if button(ui, "UPDATE LOADER", Kind::Primary, self.game.is_some(), Vec2::new(140.0, 26.0)).clicked() {
                                if game_running() {
                                    sound::play(Snd::Failed);
                                    self.say(BAD, "The game is running: quit it fully, then update the loader.");
                                } else {
                                    let (tx, rx) = mpsc::channel();
                                    let ctx2 = ctx.clone();
                                    let pr = std::sync::Arc::new(Progress::default());
                                    let pr2 = pr.clone();
                                    std::thread::spawn(move || {
                                        let _ = tx.send(download_loader(&tag, &pr2));
                                        ctx2.request_repaint();
                                    });
                                    self.loader_rx = Some(rx);
                                    self.update_progress = Some(pr);
                                    self.update_started = Some(std::time::Instant::now());
                                    self.say(DIM, format!("Downloading loader {ver} from the project's GitHub releases…"));
                                }
                            }
                        });
                    });
                });
            }
        }
        self.activity(ctx);

        egui::CentralPanel::default().frame(egui::Frame::new().fill(BG).inner_margin(Margin { left: 22, right: 22, top: 16, bottom: 12 })).show(ctx, |ui| {
          // scrolls only when something (the newer-build banner, a small screen) takes the room it needs
          egui::ScrollArea::vertical().auto_shrink([false, false]).show(ui, |ui| {
            let full = ui.available_width() - 10.0;

            // ---- tester and game folder ----
            section(ui, "TESTER  ·  GAME FOLDER");
            ui.horizontal(|ui| {
                let name = ui.add_sized(
                    [170.0, 32.0],
                    egui::TextEdit::singleline(&mut self.tester).font(mono(12.0)).text_color(AMB).hint_text("Your name").char_limit(24).margin(Margin::symmetric(10, 8)),
                );
                if name.changed() {
                    let c = clean_name(&self.tester);
                    save_tester(&c);
                }
                if name.lost_focus() {
                    self.tester = clean_name(&self.tester);
                }
                let w = full - 170.0 - 2.0 * 86.0 - 24.0;
                ui.add_sized(
                    [w, 32.0],
                    egui::TextEdit::singleline(&mut self.manual).font(mono(12.0)).text_color(FG2).hint_text("Folder that holds mgsvtpp.exe").margin(Margin::symmetric(10, 8)),
                );
                if button(ui, "USE", Kind::Secondary, true, Vec2::new(86.0, 32.0)).clicked() {
                    match game_from_path(&PathBuf::from(self.manual.trim().trim_matches('"'))) {
                        Ok(g) => {
                            self.say(OK, format!("Using {}", g.dir.display()));
                            self.set_game(Some(g));
                        }
                        Err(e) => self.say(BAD, e),
                    }
                }
                if button(ui, "SEARCH", Kind::Secondary, true, Vec2::new(86.0, 32.0)).clicked() {
                    let g = find_game();
                    match &g {
                        Some(g) => self.say(OK, format!("Found MGSV in {}", g.dir.display())),
                        None => self.say(WARN, "Not found in any Steam library."),
                    }
                    self.set_game(g);
                }
            });
            ui.add_space(6.0);

            // ---- handshake partner (Probe 5) ----
            section(ui, "HANDSHAKE  ·  STEAM IDS");
            ui.horizontal(|ui| {
                ui.label(spaced("YOU", mono(10.0), DIM, 1.8));
                let mine = self.own_id.clone().unwrap_or_else(|| "not found".into());
                ui.add_sized([170.0, 30.0], egui::Label::new(egui::RichText::new(&mine).font(mono(12.5)).color(FG2)))
                    .on_hover_text(if self.own_id.is_none() { "No Steam account found on this PC: is Steam installed and signed in?".to_string() } else if self.own_name.is_empty() { "The Steam account last signed in on this PC".to_string() } else { format!("Steam account: {} (the one last signed in on this PC)", self.own_name) });
                if button(ui, "COPY", Kind::Secondary, self.own_id.is_some(), Vec2::new(70.0, 30.0)).clicked() {
                    ctx.copy_text(mine.clone());
                    sound::play(Snd::Copy);
                    self.say(OK, "Your Steam ID is copied: send it to your partner.");
                }
                ui.add_space(14.0);
                ui.label(spaced("PARTNER", mono(10.0), DIM, 1.8));
                // what is left of the row after the other parts (YOU, ID, COPY, PARTNER, FRIENDS, state), 140 to 190 px
                let pw = (full - (30.0 + 170.0 + 70.0 + 14.0 + 62.0 + 104.0 + 64.0 + 7.0 * 8.0)).clamp(140.0, 190.0);   // 64: PASTE
                let r = ui.add_sized(
                    [pw, 30.0],
                    egui::TextEdit::singleline(&mut self.partner).font(mono(12.5)).text_color(AMB).hint_text("Partner's Steam ID").char_limit(20).margin(Margin::symmetric(8, 7)),
                );
                let valid = clean_steam_id(&self.partner);
                if r.changed() {
                    if let Some(id) = &valid {
                        save_partner(id);
                        if let Some(g) = &self.game {
                            match set_partner(g, id) {
                                Ok(()) => self.say(OK, format!("Partner set: {}. The link test starts by itself in the game; they must set you too.", mask_steam_id(id))),
                                Err(e) => self.say(BAD, explain_io(&e)),
                            }
                        }
                    }
                }
                // pick from your Steam friends (read from Steam's file on this PC; only the one you pick is kept)
                let mut picked: Option<(String, String)> = None;
                egui::ComboBox::from_id_salt("friends")
                    .selected_text(egui::RichText::new("FRIENDS").font(mono_b(11.0)).color(if self.friends.is_empty() { GD } else { FG }))
                    .width(96.0)
                    .height(320.0)
                    .show_ui(ui, |ui| {
                        if self.friends.is_empty() {
                            ui.label(egui::RichText::new("No Steam friends found on this PC").font(body(13.0)).color(DIM));
                        }
                        for (name, id) in &self.friends {
                            if ui.selectable_label(clean_steam_id(&self.partner).as_deref() == Some(id.as_str()), format!("{name}  ·  {}", mask_steam_id(id))).clicked() {
                                picked = Some((name.clone(), id.clone()));
                            }
                        }
                    });
                if let Some((name, id)) = picked {
                    self.partner = id.clone();
                    save_partner(&id);
                    sound::play(Snd::Copy);
                    if let Some(g) = &self.game {
                        match set_partner(g, &id) {
                            Ok(()) => self.say(OK, format!("Partner set: {name} ({}). The link test starts by itself in the game; they must pick you too.", mask_steam_id(&id))),
                            Err(e) => self.say(BAD, explain_io(&e)),
                        }
                    }
                }
                let valid = clean_steam_id(&self.partner);
                // PASTE (0.13.2): for Steam Deck and other pads, where Ctrl+V is out of reach; keeps only the digits
                let hint = if self.partner.trim().is_empty() { "Paste your partner's Steam ID from the clipboard (optional)" } else if valid.is_some() { "Partner set" } else { "A Steam ID has 17 digits and starts with 7656" };
                if button(ui, "PASTE", if valid.is_some() { Kind::Secondary } else { Kind::Primary }, true, Vec2::new(64.0, 30.0)).on_hover_text(hint).clicked() {
                    match arboard::Clipboard::new().and_then(|mut c| c.get_text()) {
                        Ok(t) => {
                            let digits: String = t.chars().filter(|c| c.is_ascii_digit()).collect();
                            match clean_steam_id(&digits) {
                                Some(id) => {
                                    self.partner = id.clone();
                                    save_partner(&id);
                                    sound::play(Snd::Copy);
                                    match &self.game {
                                        Some(g) => match set_partner(g, &id) {
                                            Ok(()) => self.say(OK, format!("Partner set from the clipboard: {}. They must set you too.", mask_steam_id(&id))),
                                            Err(e) => self.say(BAD, explain_io(&e)),
                                        },
                                        None => self.say(OK, format!("Partner set from the clipboard: {}.", mask_steam_id(&id))),
                                    }
                                }
                                None => self.say(WARN, "The clipboard has no Steam ID (17 digits, starting with 7656). Copy your partner's ID first."),
                            }
                        }
                        Err(_) => self.say(WARN, "The clipboard is empty or could not be read. Copy your partner's ID first."),
                    }
                }
            });
            ui.add_space(8.0);
            self.link_panel(ui, ctx, full);
            let notes = self.notes();
            if !notes.is_empty() {
                ui.add_space(6.0);
                egui::Frame::new().fill(PANEL).stroke(Stroke::new(1.0_f32, LINE)).corner_radius(4).inner_margin(Margin::symmetric(14, 8)).show(ui, |ui| {
                    ui.set_width(full - 30.0);   // 14 px margins and the 1 px edge on each side
                    ui.spacing_mut().item_spacing.y = 2.0;
                    for (c, t) in notes {
                        ui.horizontal_top(|ui| {
                            let (r, _) = ui.allocate_exact_size(Vec2::new(12.0, 17.0), Sense::hover());
                            ui.painter().circle_filled(Pos2::new(r.left() + 4.0, r.center().y), 3.0, c);
                            ui.add(egui::Label::new(egui::RichText::new(t).font(body(13.0)).color(if c == DIM { FG2 } else { c })).wrap());
                        });
                    }
                });
            }
            ui.add_space(8.0);

            // ---- status ----
            section(ui, "STATUS");
            let st = self.status.clone();
            let tw = (full - 3.0 * 8.0) / 4.0;
            ui.horizontal(|ui| {
                match (&self.game, &st) {
                    (Some(g), Some(st)) => {
                        let folder = g.dir.file_name().map(|n| n.to_string_lossy().to_string()).unwrap_or_default();
                        tile(ui, tw, "GAME", "Found", &folder, OK);
                        let (v, d, c) = match &self.exe_sha {
                            None => ("Checking", "reading mgsvtpp.exe".to_string(), WARN),
                            Some(s) if s == PINNED_GAME_SHA => ("1.0.15.4", "supported build".to_string(), OK),
                            Some(_) if self.exe_ver.as_deref() == Some("1.0.15.4") => ("Modified", "1.0.15.4, changed: see the note".to_string(), BAD),
                            Some(_) => ("Unsupported", format!("{} · loader stays off", self.exe_ver.clone().unwrap_or_else(|| "unknown version".into())), BAD),
                        };
                        tile(ui, tw, "BUILD", v, &d, c);
                        let (v, d, c) = match &st.loader {
                            LoaderState::NotInstalled => ("Not installed", "press Install".to_string(), WARN),
                            LoaderState::Current if !matches!(st.xinput, LoaderState::Current) => ("Incomplete", "counter missing: press Install".to_string(), WARN),
                            LoaderState::Current => (
                                "Installed",
                                format!("{} · counter{}", g.dir.join("JointOps").join(MARKER_NAME).is_file().then(|| installed_loader_version(g)).flatten().unwrap_or_else(|| LOADER_VERSION.into()),
                                        if st.backup_present { " · your DLL backed up" } else { "" }),
                                OK,
                            ),
                            LoaderState::OlderJo(_) => ("Outdated", "press Install to update".to_string(), WARN),
                            LoaderState::Foreign => ("Other DLL", "Install backs it up".to_string(), WARN),
                        };
                        tile(ui, tw, "LOADER", v, &d, c);
                        let ended = last_session_closed(g);
                        let d = match ended {
                            Some(true) => "last session closed cleanly".to_string(),
                            Some(false) => "game running or not closed".to_string(),
                            None => "none yet".to_string(),
                        };
                        let c = if st.logs.is_empty() { GD } else if ended == Some(false) { WARN } else { OK };
                        let pl = |n: usize, w: &str| format!("{n} {w}{}", if n == 1 { "" } else { "s" });
                        let v = if st.dumps.is_empty() { pl(st.logs.len(), "log") } else { format!("{} · {}", pl(st.logs.len(), "log"), pl(st.dumps.len(), "dump")) };
                        tile(ui, tw, "LOGS", &v, &d, c);
                    }
                    _ => {
                        tile(ui, tw, "GAME", "Not found", "set the folder above", BAD);
                        for cap in ["BUILD", "LOADER", "LOGS"] {
                            tile(ui, tw, cap, "—", "", GD);
                        }
                    }
                }
            });

            // ---- Linux launch option ----
            if let Some(st) = &st {
                if let Some(set) = st.launch_option {
                    ui.add_space(4.0);
                    // one row: caption and state on the left, COPY and ADD TO APP MENU on the right, the option between
                    egui::Frame::new().fill(PANEL).stroke(Stroke::new(1.0_f32, LINE)).corner_radius(4).inner_margin(Margin::symmetric(14, 7)).show(ui, |ui| {
                        ui.set_width(full - 30.0);   // 14 px margins and the 1 px edge on each side
                        ui.horizontal(|ui| {
                            ui.label(spaced("PROTON OPTION", mono(9.5), DIM, 1.8));
                            let (t, c) = match set { 2 => ("SET", OK), 1 => ("OLDER", WARN), _ => ("MISSING", WARN) };
                            ui.label(egui::RichText::new(t).font(mono_b(10.0)).color(c));
                            ui.with_layout(Layout::right_to_left(Align::Center), |ui| {
                                #[cfg(not(windows))]
                                if !in_app_menu() && button(ui, "ADD TO APP MENU", Kind::Secondary, true, Vec2::new(150.0, 26.0)).clicked() {
                                    match add_to_app_menu() {
                                        Ok(m) => {
                                            sound::play(Snd::Done);
                                            self.say(OK, m)
                                        }
                                        Err(e) => self.say(BAD, format!("Could not add to the app menu: {e}")),
                                    }
                                }
                                if button(ui, "COPY", if set == 2 { Kind::Secondary } else { Kind::Primary }, true, Vec2::new(70.0, 26.0)).clicked() {
                                    ctx.copy_text(LAUNCH_OPTION.to_string());
                                    sound::play(Snd::Copy);
                                    self.say(OK, "Copied. Steam > MGSV > Properties > Launch Options: paste, replacing what is there.");
                                }
                                ui.add(egui::Label::new(egui::RichText::new(LAUNCH_OPTION).font(mono(10.5)).color(FG2)).truncate());
                            });
                        });
                    });
                }
            }
            ui.add_space(10.0);

            // ---- procedure ----
            section(ui, "PROCEDURE");
            let have = self.game.is_some();
            let installed = matches!(st.as_ref().map(|s| &s.loader), Some(LoaderState::Current));
            let sw = (full - 2.0 * 10.0) / 3.0;
            let steps: [(&str, &str, &str, bool, bool); 3] = [
                ("01", "INSTALL", "Puts the logger in the game folder. Any dinput8.dll you had is backed up.", installed, have),
                ("02", "LAUNCH", "Starts MGSV through Steam. The game links to your partner by itself (F9 restarts it); F10 drops an analysis marker where something looks odd. Quit fully.", self.launched, true),
                ("03", "REPORT", "Packs the logs into one zip on your Desktop, named with the build and your name. Send it back.", self.last_report.is_some(), !clean_name(&self.tester).is_empty()),
            ];
            let mut clicked = None;
            ui.horizontal(|ui| {
                ui.spacing_mut().item_spacing.x = 10.0;
                for (i, (n, t, d, done, en)) in steps.iter().enumerate() {
                    ui.allocate_ui_with_layout(Vec2::new(sw, 142.0), Layout::top_down(Align::Min), |ui| {
                        let rect = Rect::from_min_size(ui.cursor().min, Vec2::new(sw, 142.0));
                        let p = ui.painter();
                        p.rect(rect, CornerRadius::same(4), PANEL, Stroke::new(1.0_f32, if *done { OK.linear_multiply(0.5) } else { LINE }), StrokeKind::Inside);
                        p.text(rect.min + Vec2::new(14.0, 12.0), Align2::LEFT_TOP, *n, mono_b(22.0), if *done { OK } else { AMB });
                        if *done {
                            draw_check(p, Pos2::new(rect.right() - 22.0, rect.top() + 24.0), 12.0, OK);
                        }
                        let g = ui.fonts(|f| f.layout_job(spaced(t, mono_b(12.5), FG, 2.0)));
                        p.galley(rect.min + Vec2::new(54.0, 19.0), g, FG);
                        let galley = ui.fonts(|f| f.layout(d.to_string(), body(13.5), DIM, sw - 28.0));
                        p.galley(rect.min + Vec2::new(14.0, 50.0), galley, DIM);
                        ui.allocate_space(Vec2::new(sw, 142.0 - 44.0));
                        ui.horizontal(|ui| {
                            ui.add_space(12.0);
                            let label = match i {
                                2 if clean_name(&self.tester).is_empty() => "ENTER YOUR NAME",
                                0 if installed => "REINSTALL",
                                0 if matches!(st.as_ref().map(|s| &s.loader), Some(LoaderState::OlderJo(_))) => "UPDATE",
                                0 => "INSTALL",
                                1 => "LAUNCH GAME",
                                _ => "MAKE REPORT",
                            };
                            let kind = if *done && i != 2 { Kind::Secondary } else { Kind::Primary };
                            if button(ui, label, kind, *en, Vec2::new(sw - 24.0, 32.0)).clicked() {
                                clicked = Some(i);
                            }
                        });
                    });
                }
            });
            match clicked {
                Some(0) => {
                    let r = install(self.game.as_ref().unwrap());
                    self.run(r);
                }
                Some(1) if !guide_seen() => self.show_guide = true,
                Some(1) => self.launch_now(),
                Some(2) if game_running() => self.confirm_report = true,
                Some(2) => self.make_report_now(),
                _ => {}
            }

            ui.add_space(6.0);
            if let Some(c) = self.check.clone() {
                let good = c.starts_with("link confirmed") && c.contains("ended cleanly");
                ui.horizontal(|ui| {
                    ui.add_space(2.0);
                    ui.label(spaced("LAST GAME", mono_b(11.5), DIM, 2.0));
                    ui.add_space(8.0);
                    ui.label(egui::RichText::new(c).font(mono(12.5)).color(if good { OK } else { WARN }));
                });
                ui.add_space(4.0);
            }
            ui.horizontal(|ui| {
                ui.set_max_width(full);
                ui.checkbox(&mut self.include_dumps, egui::RichText::new("Include crash dumps in the report (large; contains game memory)").font(body(14.0)).color(DIM));
                ui.with_layout(Layout::right_to_left(Align::Center), |ui| {
                    if button(ui, "REMOVE FROM GAME", Kind::Danger, have, Vec2::new(160.0, 28.0)).clicked() {
                        self.confirm_remove = true;
                    }
                    if let Some(p) = self.last_report.clone() {
                        if button(ui, "OPEN REPORT FOLDER", Kind::Secondary, true, Vec2::new(170.0, 28.0)).clicked() {
                            let _ = open::that(p.parent().unwrap_or(&p));
                        }
                    }
                });
            });
          });
        });

        if self.confirm_report {
            let m = egui::Modal::new(egui::Id::new("report-running")).frame(
                egui::Frame::new().fill(PANEL).stroke(Stroke::new(1.0_f32, LINE)).corner_radius(6).inner_margin(Margin::same(20)),
            );
            let r = m.show(ctx, |ui| {
                ui.set_width(400.0);
                ui.label(spaced("MGSV IS STILL RUNNING", mono_b(13.0), WARN, 2.0));
                ui.add_space(4.0);
                ui.label(egui::RichText::new("Quit the game fully first (title screen → Exit), then make the report. A report from a running game misses how the session ends.").font(body(14.5)).color(FG2));
                ui.add_space(8.0);
                ui.horizontal(|ui| {
                    if button(ui, "I QUIT IT, CHECK AGAIN", Kind::Primary, true, Vec2::new(190.0, 30.0)).clicked() {
                        if game_running() {
                            self.say(WARN, "MGSV is still running.");
                        } else {
                            self.confirm_report = false;
                            self.make_report_now();
                        }
                    }
                    if button(ui, "REPORT ANYWAY", Kind::Secondary, true, Vec2::new(150.0, 30.0)).clicked() {
                        self.confirm_report = false;
                        self.make_report_now();
                    }
                });
            });
            if r.should_close() {
                self.confirm_report = false;
            }
        }

        if self.show_guide {
            let m = egui::Modal::new(egui::Id::new("guide")).frame(egui::Frame::new().fill(PANEL).stroke(Stroke::new(1.0_f32, LINE)).corner_radius(6).inner_margin(Margin::same(20)));
            let mut go = false;
            let r = m.show(ctx, |ui| {
                ui.set_width(520.0);
                ui.label(spaced(&format!("{} · WHAT YOU'LL DO", PROBE.to_uppercase()), mono_b(13.0), AMB, 2.0));
                ui.add_space(6.0);
                for (n, t) in guide_steps().iter().enumerate() {
                    ui.horizontal_top(|ui| {
                        ui.label(egui::RichText::new(format!("{:02}", n + 1)).font(mono_b(13.0)).color(AMB));
                        ui.add(egui::Label::new(egui::RichText::new(t).font(body(14.0)).color(FG2)).wrap());
                    });
                    ui.add_space(2.0);
                }
                ui.add_space(4.0);
                ui.label(egui::RichText::new("Keys in the game: F9 restart or cancel the link search · T chat · F10 analysis marker · F7 hide the HUD").font(mono(11.0)).color(DIM));
                ui.add_space(10.0);
                ui.horizontal(|ui| {
                    if button(ui, "GOT IT · LAUNCH", Kind::Primary, true, Vec2::new(180.0, 30.0)).clicked() {
                        go = true;
                    }
                });
            });
            if go {
                set_guide_seen();
                self.show_guide = false;
                self.launch_now();
            } else if r.should_close() {
                self.show_guide = false;
            }
        }

        if let Some((path, summary)) = self.report_ready.clone() {
            let m = egui::Modal::new(egui::Id::new("report-ready")).frame(egui::Frame::new().fill(PANEL).stroke(Stroke::new(1.0_f32, LINE)).corner_radius(6).inner_margin(Margin::same(20)));
            let mut close = false;
            let r = m.show(ctx, |ui| {
                ui.set_width(520.0);
                ui.label(spaced("REPORT READY", mono_b(13.0), OK, 2.0));
                ui.add_space(4.0);
                ui.add(egui::Label::new(egui::RichText::new(&summary).font(mono(12.0)).color(FG)).wrap());
                ui.add_space(4.0);
                ui.label(egui::RichText::new(format!("{} · on your Desktop", path.file_name().map(|n| n.to_string_lossy().to_string()).unwrap_or_default())).font(body(13.0)).color(DIM));
                ui.add_space(10.0);
                ui.horizontal(|ui| {
                    if button(ui, "COPY SUMMARY", Kind::Primary, true, Vec2::new(150.0, 30.0)).clicked() {
                        ctx.copy_text(summary.clone());
                        sound::play(Snd::Copy);
                        self.say(OK, "Summary copied: paste it in #probe-reports with the zip.");
                    }
                    if button(ui, "OPEN FOLDER", Kind::Secondary, true, Vec2::new(130.0, 30.0)).clicked() {
                        let _ = open::that(path.parent().unwrap_or(&path));
                    }
                    if button(ui, "CLOSE", Kind::Secondary, true, Vec2::new(90.0, 30.0)).clicked() {
                        close = true;
                    }
                });
            });
            if close || r.should_close() {
                self.report_ready = None;
            }
        }

        if self.confirm_remove {
            let m = egui::Modal::new(egui::Id::new("remove")).frame(
                egui::Frame::new().fill(PANEL).stroke(Stroke::new(1.0_f32, LINE)).corner_radius(6).inner_margin(Margin::same(20)),
            );
            let r = m.show(ctx, |ui| {
                ui.set_width(380.0);
                ui.label(spaced("REMOVE THE LOADER", mono_b(13.0), FG, 2.0));
                ui.add_space(4.0);
                ui.label(egui::RichText::new("Deletes the Joint Operations dinput8.dll and puts back any dinput8.dll you had before.").font(body(14.5)).color(FG2));
                ui.checkbox(&mut self.delete_logs, egui::RichText::new("Also delete the JointOps folder and its logs").font(body(14.0)).color(DIM));
                ui.add_space(8.0);
                ui.horizontal(|ui| {
                    if button(ui, "REMOVE", Kind::Danger, true, Vec2::new(120.0, 30.0)).clicked() {
                        let r = remove(self.game.as_ref().unwrap(), self.delete_logs);
                        self.run(r);
                        self.confirm_remove = false;
                    }
                    if button(ui, "CANCEL", Kind::Secondary, true, Vec2::new(120.0, 30.0)).clicked() {
                        self.confirm_remove = false;
                    }
                });
            });
            if r.should_close() {
                self.confirm_remove = false;
            }
        }

        // a 1 px frame around the borderless window, so it reads as one object on any desktop
        let screen = ctx.screen_rect();
        ctx.layer_painter(egui::LayerId::new(egui::Order::Foreground, egui::Id::new("frame"))).rect_stroke(
            screen.shrink(0.5),
            CornerRadius::ZERO,
            Stroke::new(1.0_f32, LINE),
            StrokeKind::Inside,
        );
    }
}
