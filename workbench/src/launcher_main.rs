#![cfg_attr(all(windows, not(debug_assertions)), windows_subsystem = "windows")]
// SPDX-License-Identifier: GPL-3.0-only WITH LicenseRef-JO-Steamworks-MGSV-exception
// Copyright (C) 2026 Hound Protocol and contributors
//! JO-Launcher (ADR 0037): the one-time install window, the join link handler and the game starter.
//! Same install code as the Workbench, no tester tools. Nothing is sent anywhere except the download of the manifest.
#![allow(dead_code)]

mod core;
mod launcher;
mod launcher_ui;
mod sound;
mod ui;

use crate::core::*;
use crate::launcher::*;

fn main() {
    let args: Vec<String> = std::env::args().skip(1).collect();
    #[cfg(windows)]
    if args.iter().any(|a| a.starts_with("--")) {
        unsafe {
            windows_sys::Win32::System::Console::AttachConsole(windows_sys::Win32::System::Console::ATTACH_PARENT_PROCESS);
        }
    }
    match args.first().map(String::as_str) {
        Some("--version") => {
            println!("JO-Launcher {LAUNCHER_VERSION}, loader {LOADER_VERSION}");
        }
        Some("--register") => match register_link() {
            Ok(m) => println!("{m}"),
            Err(e) => {
                eprintln!("{e}");
                std::process::exit(1);
            }
        },
        Some("--uninstall") if args.get(1).map(String::as_str) == Some("--yes") => {
            let Some(g) = find_game() else {
                eprintln!("MGSV was not found in any Steam library.");
                std::process::exit(2);
            };
            match remove(&g, false) {
                Ok(l) => l.iter().for_each(|x| println!("{x}")),
                Err(e) => {
                    eprintln!("{e}");
                    std::process::exit(1);
                }
            }
        }
        Some("--uninstall") => std::process::exit(launcher_ui::run_remove()),
        Some("--help") | Some("-h") => println!(
            "JO-Launcher {LAUNCHER_VERSION}\n\n  (no arguments)        install the loader if needed, then start the game\n  jointops://join/<id>  join a session (asks first)\n  --register            register jointops:// links\n  --uninstall           open the window that removes the loader and restores the backup\n  --uninstall --yes     the same, no window\n  --version"
        ),
        Some(a) if a.starts_with(&format!("{LINK_SCHEME}://")) => {
            let parsed = parse_join_link(a);
            std::process::exit(launcher_ui::run(Some(parsed), false));
        }
        Some(_) => {
            eprintln!("unknown argument; try --help");
            std::process::exit(2);
        }
        None => {
            // Already installed and current: no window, just start the game. Otherwise the one-time window.
            if let Some(g) = find_game() {
                let st = status(&g);
                if st.loader == LoaderState::Current && st.xinput == LoaderState::Current && link_registered() {
                    std::process::exit(if launch().is_ok() { 0 } else { 1 });
                }
            }
            std::process::exit(launcher_ui::run(None, false));
        }
    }
}
