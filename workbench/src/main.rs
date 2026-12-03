#![cfg_attr(all(windows, not(debug_assertions)), windows_subsystem = "windows")]
//! JO_Workbench: a small window (or command line) that installs the Joint Operations test loader into MGSV,
//! removes it again, starts the game, and packs the logs into one zip for the tester to send back.

mod core;

use crate::core::*;
use eframe::egui::{self, Color32, RichText};
use std::path::PathBuf;
use std::sync::mpsc;

fn main() {
    let args: Vec<String> = std::env::args().skip(1).collect();
    if !args.is_empty() {
        #[cfg(windows)]
        unsafe {
            windows_sys::Win32::System::Console::AttachConsole(windows_sys::Win32::System::Console::ATTACH_PARENT_PROCESS);
        }
        std::process::exit(cli(&args));
    }
    let opts = eframe::NativeOptions {
        viewport: egui::ViewportBuilder::default().with_inner_size([640.0, 600.0]).with_min_inner_size([520.0, 480.0]).with_title("JO_Workbench"),
        ..Default::default()
    };
    if let Err(e) = eframe::run_native("JO_Workbench", opts, Box::new(|cc| Ok(Box::new(App::new(cc))))) {
        eprintln!("JO_Workbench could not open its window: {e}\nTry the command line: jo-workbench --help");
        std::process::exit(1);
    }
}

// ---------- command line ----------

fn cli(args: &[String]) -> i32 {
    let mut game_arg: Option<PathBuf> = None;
    let mut cmd = None;
    let (mut dumps, mut purge) = (false, false);
    let mut i = 0;
    while i < args.len() {
        match args[i].as_str() {
            "--game" => {
                i += 1;
                game_arg = args.get(i).map(PathBuf::from);
            }
            "--with-dumps" => dumps = true,
            "--delete-logs" => purge = true,
            c @ ("status" | "install" | "remove" | "report" | "launch" | "version") => cmd = Some(c.to_string()),
            _ => cmd = Some("help".into()),
        }
        i += 1;
    }
    let cmd = cmd.unwrap_or_else(|| "help".into());
    if cmd == "help" {
        println!(
            "JO_Workbench {WORKBENCH_VERSION}  (run with no arguments for the window)\n\n\
             jo-workbench status|install|remove|report|launch|version [--game <folder>] [--with-dumps] [--delete-logs]\n\n\
             status   where the game is and whether the loader is installed\n\
             install  back up any dinput8.dll and install loader {LOADER_VERSION}\n\
             remove   remove the loader and restore the backup (--delete-logs also deletes JointOps)\n\
             report   write JO-report-<time>.zip to the Desktop (--with-dumps adds crash dumps)\n\
             launch   ask Steam to start MGSV"
        );
        return 0;
    }
    if cmd == "version" {
        println!("JO_Workbench {WORKBENCH_VERSION}, loader {LOADER_VERSION} sha256 {}", loader_sha());
        return 0;
    }
    if cmd == "launch" {
        return match launch() {
            Ok(()) => 0,
            Err(e) => {
                eprintln!("{e}");
                1
            }
        };
    }
    let game = match &game_arg {
        Some(p) => match game_from_path(p) {
            Ok(g) => Some(g),
            Err(e) => {
                eprintln!("{e}");
                return 2;
            }
        },
        None => find_game(),
    };
    if cmd == "report" {
        return match make_report(game.as_ref(), dumps, &report_dir()) {
            Ok(p) => {
                println!("Report written: {}\nSend this file back to whoever gave you the Workbench.", p.display());
                0
            }
            Err(e) => {
                eprintln!("{e}");
                1
            }
        };
    }
    let Some(g) = game else {
        eprintln!("MGSV (mgsvtpp.exe) was not found in any Steam library. Use --game <folder>.");
        return 2;
    };
    let r = match cmd.as_str() {
        "install" => install(&g),
        "remove" => remove(&g, purge),
        _ => {
            print!("{}", summary(Some(&g)));
            return 0;
        }
    };
    match r {
        Ok(lines) => {
            lines.iter().for_each(|l| println!("{l}"));
            0
        }
        Err(e) => {
            eprintln!("{e}");
            1
        }
    }
}

// ---------- window ----------

const ACCENT: Color32 = Color32::from_rgb(0xE0, 0x9A, 0x2B);
const OK: Color32 = Color32::from_rgb(0x7C, 0xC4, 0x6A);
const WARN: Color32 = Color32::from_rgb(0xE8, 0xB0, 0x4A);
const BAD: Color32 = Color32::from_rgb(0xE0, 0x62, 0x55);

struct App {
    game: Option<GameInstall>,
    status: Option<Status>,
    manual: String,
    exe_sha: Option<String>,
    sha_rx: Option<mpsc::Receiver<String>>,
    log: Vec<(Color32, String)>,
    include_dumps: bool,
    delete_logs: bool,
    confirm_remove: bool,
    last_report: Option<PathBuf>,
}

impl App {
    fn new(cc: &eframe::CreationContext) -> Self {
        let mut v = egui::Visuals::dark();
        v.selection.bg_fill = ACCENT.linear_multiply(0.6);
        v.hyperlink_color = ACCENT;
        v.panel_fill = Color32::from_rgb(0x16, 0x17, 0x15);
        cc.egui_ctx.set_visuals(v);
        let mut a = App {
            game: None,
            status: None,
            manual: String::new(),
            exe_sha: None,
            sha_rx: None,
            log: Vec::new(),
            include_dumps: false,
            delete_logs: false,
            confirm_remove: false,
            last_report: None,
        };
        a.set_game(find_game());
        if a.game.is_none() {
            a.say(WARN, "MGSV was not found in your Steam libraries. Paste the game folder (the one with mgsvtpp.exe) below.");
        }
        a
    }

    fn say(&mut self, c: Color32, s: impl Into<String>) {
        self.log.push((c, s.into()));
    }

    fn set_game(&mut self, g: Option<GameInstall>) {
        self.game = g;
        self.exe_sha = None;
        self.refresh();
        if let Some(g) = &self.game {
            let exe = g.dir.join("mgsvtpp.exe");
            let (tx, rx) = mpsc::channel();
            std::thread::spawn(move || {
                let _ = tx.send(sha256_file(&exe).unwrap_or_else(|e| format!("error: {e}")));
            });
            self.sha_rx = Some(rx);
            self.manual = g.dir.display().to_string();
        }
    }

    fn refresh(&mut self) {
        self.status = self.game.as_ref().map(status);
    }

    fn run(&mut self, r: Result<Vec<String>, String>) {
        match r {
            Ok(lines) => lines.into_iter().for_each(|l| self.say(OK, l)),
            Err(e) => self.say(BAD, e),
        }
        self.refresh();
    }
}

fn row(ui: &mut egui::Ui, label: &str, c: Color32, text: impl Into<String>) {
    ui.horizontal(|ui| {
        ui.add_sized([110.0, 18.0], egui::Label::new(RichText::new(label).weak()));
        ui.label(RichText::new(text.into()).color(c));
    });
}

fn big(ui: &mut egui::Ui, text: &str, enabled: bool) -> bool {
    ui.add_enabled(enabled, egui::Button::new(RichText::new(text).size(15.0).strong()).min_size(egui::vec2(140.0, 34.0))).clicked()
}

impl eframe::App for App {
    fn update(&mut self, ctx: &egui::Context, _: &mut eframe::Frame) {
        if let Some(rx) = &self.sha_rx {
            if let Ok(s) = rx.try_recv() {
                self.exe_sha = Some(s);
                self.sha_rx = None;
            } else {
                ctx.request_repaint_after(std::time::Duration::from_millis(200));
            }
        }

        egui::TopBottomPanel::top("head").show(ctx, |ui| {
            ui.add_space(8.0);
            ui.horizontal(|ui| {
                ui.label(RichText::new("JO_WORKBENCH").size(22.0).strong().color(ACCENT));
                ui.label(RichText::new(format!("v{WORKBENCH_VERSION} · loader {LOADER_VERSION}")).weak());
            });
            ui.label(RichText::new("MGSV: Joint Operations · test build. Observes the game, changes nothing in it.").weak());
            ui.add_space(6.0);
        });

        egui::TopBottomPanel::bottom("log").resizable(true).default_height(150.0).show(ctx, |ui| {
            ui.add_space(4.0);
            ui.label(RichText::new("Activity").weak());
            egui::ScrollArea::vertical().stick_to_bottom(true).auto_shrink([false, false]).show(ui, |ui| {
                for (c, l) in &self.log {
                    ui.label(RichText::new(l).color(*c).monospace().size(12.0));
                }
            });
        });

        egui::CentralPanel::default().show(ctx, |ui| {
            ui.add_space(4.0);
            ui.heading("Game");
            ui.horizontal(|ui| {
                let w = ui.available_width() - 170.0;
                ui.add_sized([w.max(120.0), 22.0], egui::TextEdit::singleline(&mut self.manual).hint_text("Folder that holds mgsvtpp.exe"));
                if ui.button("Use folder").clicked() {
                    match game_from_path(&PathBuf::from(self.manual.trim().trim_matches('"'))) {
                        Ok(g) => {
                            self.say(OK, format!("Using {}", g.dir.display()));
                            self.set_game(Some(g));
                        }
                        Err(e) => self.say(BAD, e),
                    }
                }
                if ui.button("Search").clicked() {
                    let g = find_game();
                    if g.is_none() {
                        self.say(WARN, "Not found in any Steam library.");
                    }
                    self.set_game(g);
                }
            });
            ui.add_space(6.0);

            let st = self.status.clone();
            match (&self.game, &st) {
                (Some(_), Some(st)) => {
                    row(ui, "Game", OK, "found");
                    let (c, t) = match &self.exe_sha {
                        None => (WARN, "checking…".to_string()),
                        Some(s) if s == PINNED_GAME_SHA => (OK, "1.0.15.4 (the supported build)".to_string()),
                        Some(s) => (BAD, format!("not 1.0.15.4 ({}…): the loader stays inactive", &s[..s.len().min(12)])),
                    };
                    row(ui, "Build", c, t);
                    let (c, t) = match &st.loader {
                        LoaderState::NotInstalled => (WARN, "not installed".into()),
                        LoaderState::Current => (OK, format!("installed, {LOADER_VERSION}")),
                        LoaderState::OlderJo(_) => (WARN, "older version installed: press Install to update".into()),
                        LoaderState::Foreign => (WARN, "another dinput8.dll is there (often Infinite Heaven). Install backs it up.".into()),
                    };
                    row(ui, "Loader", c, t);
                    if st.backup_present {
                        row(ui, "Backup", Color32::GRAY, format!("{BACKUP_NAME} (restored by Remove)"));
                    }
                    if let Some(p) = st.proton {
                        row(ui, "Proton", if p { OK } else { WARN }, if p { "prefix found" } else { "no prefix yet: start the game once" });
                    }
                    row(ui, "Logs", Color32::GRAY, format!("{} log file(s), {} crash dump(s)", st.logs.len(), st.dumps.len()));
                }
                _ => row(ui, "Game", BAD, "not found"),
            }

            if let Some(set) = st.as_ref().and_then(|s| s.launch_option) {
                ui.add_space(6.0);
                egui::Frame::group(ui.style()).show(ui, |ui| {
                    ui.horizontal(|ui| {
                        ui.label(RichText::new("Linux launch option").strong());
                        ui.label(if set { RichText::new("set").color(OK) } else { RichText::new("missing").color(WARN) });
                    });
                    ui.label(RichText::new("Steam > MGSV > Properties > Launch Options. Without it, Proton ignores the loader.").weak());
                    ui.horizontal(|ui| {
                        ui.label(RichText::new(LAUNCH_OPTION).monospace().size(11.0));
                        if ui.small_button("Copy").clicked() {
                            ctx.copy_text(LAUNCH_OPTION.to_string());
                            self.say(OK, "Launch option copied. Paste it in Steam, replacing what is there.");
                        }
                    });
                });
            }

            ui.add_space(12.0);
            let have = self.game.is_some();
            ui.horizontal_wrapped(|ui| {
                if big(ui, "Install", have) {
                    let r = install(self.game.as_ref().unwrap());
                    self.run(r);
                }
                if big(ui, "Launch game", true) {
                    match launch() {
                        Ok(()) => self.say(OK, "Asked Steam to start MGSV. Play, then quit the game and press Make report."),
                        Err(e) => self.say(BAD, e),
                    }
                }
                if big(ui, "Make report", true) {
                    if self.game.as_ref().and_then(last_session_closed) == Some(false) {
                        self.say(WARN, "The log has no 'game closing' line: if MGSV is still running, quit it and make the report again.");
                    }
                    match make_report(self.game.as_ref(), self.include_dumps, &report_dir()) {
                        Ok(p) => {
                            self.say(OK, format!("Report written: {}", p.display()));
                            self.say(OK, "Send this zip back to whoever gave you the Workbench.");
                            self.last_report = Some(p);
                        }
                        Err(e) => self.say(BAD, e),
                    }
                    self.refresh();
                }
                if big(ui, "Remove", have) {
                    self.confirm_remove = true;
                }
            });
            ui.add_space(4.0);
            ui.checkbox(&mut self.include_dumps, "Include crash dumps in the report (large; contains game memory)");
            if let Some(p) = self.last_report.clone() {
                if ui.link("Open the report's folder").clicked() {
                    let _ = open::that(p.parent().unwrap_or(&p));
                }
            }
        });

        if self.confirm_remove {
            egui::Window::new("Remove the loader?").collapsible(false).resizable(false).anchor(egui::Align2::CENTER_CENTER, [0.0, 0.0]).show(ctx, |ui| {
                ui.label("This deletes the Joint Operations dinput8.dll and puts back any dinput8.dll you had before.");
                ui.checkbox(&mut self.delete_logs, "Also delete the JointOps folder and its logs");
                ui.horizontal(|ui| {
                    if ui.button("Remove").clicked() {
                        let r = remove(self.game.as_ref().unwrap(), self.delete_logs);
                        self.run(r);
                        self.confirm_remove = false;
                    }
                    if ui.button("Cancel").clicked() {
                        self.confirm_remove = false;
                    }
                });
            });
        }
    }
}
