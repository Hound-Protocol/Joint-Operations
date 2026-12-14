#![cfg_attr(all(windows, not(debug_assertions)), windows_subsystem = "windows")]
// SPDX-License-Identifier: GPL-3.0-only WITH LicenseRef-JO-Steamworks-MGSV-exception
// Copyright (C) 2026 Hound Protocol and contributors
//! JO_Workbench: a small window (or command line) that installs the Joint Operations test loader into MGSV,
//! removes it again, starts the game, and packs the logs into one zip for the tester to send back.

mod core;
mod sound;
mod ui;

use crate::core::*;
use std::path::PathBuf;

fn main() {
    let args: Vec<String> = std::env::args().skip(1).collect();
    if !args.is_empty() {
        #[cfg(windows)]
        unsafe {
            windows_sys::Win32::System::Console::AttachConsole(windows_sys::Win32::System::Console::ATTACH_PARENT_PROCESS);
        }
        std::process::exit(cli(&args));
    }
    if let Err(e) = ui::run() {
        eprintln!("JO_Workbench could not open its window: {e}\nTry the command line: jo-workbench --help");
        std::process::exit(1);
    }
}

// ---------- command line ----------

fn cli(args: &[String]) -> i32 {
    let mut game_arg: Option<PathBuf> = None;
    let mut cmd = None;
    let (mut dumps, mut purge) = (false, false);
    let mut tester = load_tester();
    let mut partner: Option<String> = None;
    let mut i = 0;
    while i < args.len() {
        match args[i].as_str() {
            "--game" => {
                i += 1;
                game_arg = args.get(i).map(PathBuf::from);
            }
            "--with-dumps" => dumps = true,
            "--tester" => {
                i += 1;
                tester = clean_name(args.get(i).map(String::as_str).unwrap_or(""));
                save_tester(&tester);
            }
            "--delete-logs" => purge = true,
            "--partner" => {
                i += 1;
                match args.get(i).and_then(|s| clean_steam_id(s)) {
                    Some(id) => {
                        save_partner(&id);
                        partner = Some(id);
                    }
                    None => {
                        eprintln!("--partner needs a 17-digit Steam ID (7656…)");
                        return 2;
                    }
                }
            }
            c @ ("status" | "install" | "remove" | "report" | "launch" | "version") => cmd = Some(c.to_string()),
            _ => cmd = Some("help".into()),
        }
        i += 1;
    }
    let cmd = cmd.unwrap_or_else(|| "help".into());
    if cmd == "help" {
        println!(
            "JO_Workbench {PROBE} (app {WORKBENCH_VERSION})  (run with no arguments for the window)\n\n\
             jo-workbench status|install|remove|report|launch|version [--game <folder>] [--tester <name>] [--partner <steam id>] [--with-dumps] [--delete-logs]\n\n\
             status   where the game is and whether the loader is installed\n\
             install  back up any dinput8.dll and install loader {LOADER_VERSION}\n\
             remove   remove the loader and restore the backup (--delete-logs also deletes JointOps)\n\
             report   write JO-Report_<build>_<tester>_<time>.zip to the Desktop (--with-dumps adds crash dumps)\n\
             launch   ask Steam to start MGSV"
        );
        return 0;
    }
    if cmd == "version" {
        println!("JO_Workbench {PROBE} (app {WORKBENCH_VERSION}), loader {LOADER_VERSION} sha256 {}", loader_sha());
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
        return match make_report(game.as_ref(), dumps, &report_dir(), &tester) {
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
    if let Some(id) = &partner {
        if let Err(e) = set_partner(&g, id) {
            eprintln!("{e}");
            return 1;
        }
        println!("Handshake partner set: {}", mask_steam_id(id));
    }
    if cmd == "status" {
        if let Some(me) = own_steam_id(&steam_roots()) {
            println!("your steam id: {me}");
        }
    }
    let r = match cmd.as_str() {
        "install" => install(&g),
        "remove" => remove(&g, purge),
        _ => {
            print!("{}", summary(Some(&g), &tester));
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

// ---------- window: see ui.rs ----------
