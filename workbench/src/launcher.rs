// SPDX-License-Identifier: GPL-3.0-only WITH LicenseRef-JO-Steamworks-MGSV-exception
// Copyright (C) 2026 Hound Protocol and contributors
//! JO-Launcher logic (ADR 0037). Everything here is pure or touches only the files it is given, so it is tested on the host.
//! Nothing in this file writes into a game folder by itself: `core::install` does that, and only when the window's steps reach it.
#![allow(dead_code)]

use crate::core::*;
use ed25519_dalek::{Signature, Verifier, VerifyingKey};
use std::collections::VecDeque;
use std::fs;
use std::path::{Path, PathBuf};

pub const LAUNCHER_VERSION: &str = env!("CARGO_PKG_VERSION");
pub const LINK_SCHEME: &str = "jointops";
pub const MANIFEST_URL: &str = "https://github.com/Hound-Protocol/Joint-Operations/releases/download/manifest/manifest.json";
pub const MANIFEST_SIG_URL: &str = "https://github.com/Hound-Protocol/Joint-Operations/releases/download/manifest/manifest.json.sig";
/// The public half of the manifest signing key. Empty until the lead creates the key (`jo-sign keygen`) and pastes the hex here.
/// While it is empty, update checks are skipped and the console says so: an unsigned manifest is never trusted.
pub const MANIFEST_PUBKEY_HEX: &str = "";

// ---------- steps and the console report ----------

#[derive(Debug, Clone, PartialEq)]
pub enum Mark {
    Pending,
    Pass,
    Warn(String),
    Fail(String),
}

#[derive(Debug, Clone)]
pub struct Step {
    pub name: &'static str,
    pub mark: Mark,
    pub detail: String,
}

#[derive(Debug, Default, Clone)]
pub struct Report {
    pub steps: Vec<Step>,
    pub lines: Vec<String>,
}

impl Report {
    pub fn line(&mut self, s: impl Into<String>) {
        self.lines.push(s.into());
    }
    pub fn set(&mut self, name: &'static str, mark: Mark, detail: impl Into<String>) {
        let detail = detail.into();
        let tag = match &mark {
            Mark::Pass => "OK  ".to_string(),
            Mark::Warn(_) => "WARN".to_string(),
            Mark::Fail(_) => "FAIL".to_string(),
            Mark::Pending => "....".to_string(),
        };
        let why = match &mark {
            Mark::Warn(w) | Mark::Fail(w) => format!(": {w}"),
            _ => String::new(),
        };
        self.lines.push(format!("[{tag}] {name}{why}{}", if detail.is_empty() { String::new() } else { format!(" ({detail})") }));
        if let Some(s) = self.steps.iter_mut().find(|s| s.name == name) {
            s.mark = mark;
            s.detail = detail;
        } else {
            self.steps.push(Step { name, mark, detail });
        }
    }
    pub fn failed(&self) -> bool {
        self.steps.iter().any(|s| matches!(s.mark, Mark::Fail(_)))
    }
    pub fn all_pass(&self) -> bool {
        !self.steps.is_empty() && self.steps.iter().all(|s| matches!(s.mark, Mark::Pass | Mark::Warn(_)))
    }
    /// The text a user may copy and send: Steam IDs, home folders, user names and IP addresses removed.
    pub fn masked_text(&self) -> String {
        let mut o = format!("JO-Launcher {LAUNCHER_VERSION}, loader {LOADER_VERSION}\n");
        for l in &self.lines {
            o.push_str(&mask_text(l));
            o.push('\n');
        }
        o
    }
}

/// Removes what hard rule 5 says must not leave the PC: 17-digit Steam IDs (kept as 7656...1234), home folders and user names, IPv4 addresses.
pub fn mask_text(s: &str) -> String {
    let mut out = String::with_capacity(s.len());
    let b: Vec<char> = s.chars().collect();
    let mut i = 0;
    while i < b.len() {
        // Steam ID: 17 digits starting 7656
        if b[i].is_ascii_digit() && (i == 0 || !b[i - 1].is_ascii_digit()) {
            let mut j = i;
            while j < b.len() && b[j].is_ascii_digit() {
                j += 1;
            }
            let run: String = b[i..j].iter().collect();
            if run.len() == 17 && run.starts_with("7656") {
                out.push_str(&format!("7656...{}", &run[13..]));
                i = j;
                continue;
            }
            // IPv4: a.b.c.d with 1 to 3 digits each (the game build 1.0.15.4 is kept)
            if run.len() <= 3 {
                let mut k = j;
                let mut parts = 1;
                while parts < 4 && k < b.len() && b[k] == '.' {
                    let mut m = k + 1;
                    while m < b.len() && b[m].is_ascii_digit() {
                        m += 1;
                    }
                    if m - (k + 1) == 0 || m - (k + 1) > 3 {
                        break;
                    }
                    parts += 1;
                    k = m;
                }
                let cand: String = b[i..k].iter().collect();
                if parts == 4 && !cand.starts_with("1.0.15.") {
                    out.push_str("(address removed)");
                    i = k;
                    continue;
                }
            }
            out.push_str(&run);
            i = j;
            continue;
        }
        out.push(b[i]);
        i += 1;
    }
    mask_home(&out)
}

fn mask_home(s: &str) -> String {
    let mut r = s.to_string();
    for marker in ["/home/", "/Users/", "\\Users\\", "/users/"] {
        let mut from = 0;
        while let Some(p) = r[from..].find(marker) {
            let start = from + p + marker.len();
            let end = r[start..].find(|c: char| c == '/' || c == '\\' || c.is_whitespace() || c == '"' || c == ')').map(|e| start + e).unwrap_or(r.len());
            if end > start && !r[start..].starts_with("(user)") {
                r.replace_range(start..end, "(user)");
            }
            from = start + "(user)".len().min(r.len().saturating_sub(start));
            if from >= r.len() {
                break;
            }
        }
    }
    r
}

// ---------- the join link ----------

#[derive(Debug, Clone, PartialEq)]
pub struct JoinRequest {
    /// The host's Steam ID (17 digits). Until the lobby exists the host's ID is the session. The lobby will use an opaque token instead.
    pub host: String,
    /// Loader version the host runs, when the link says so (digits and dots only).
    pub loader: Option<String>,
}

/// Strict parser: `jointops://join/<17 digit steam id>` with an optional `?v=<digits and dots>`. Nothing else is accepted:
/// no paths, no extra query keys, no encoded characters, no whitespace. The caller still asks the user before doing anything.
pub fn parse_join_link(link: &str) -> Result<JoinRequest, String> {
    let rest = link.strip_prefix(&format!("{LINK_SCHEME}://")).ok_or("not a jointops:// link")?;
    let rest = rest.strip_suffix('/').unwrap_or(rest);
    let (path, query) = match rest.split_once('?') {
        Some((p, q)) => (p, Some(q)),
        None => (rest, None),
    };
    let id = path.strip_prefix("join/").ok_or("only jointops://join/<id> is understood")?;
    if id.len() != 17 || !id.chars().all(|c| c.is_ascii_digit()) || !id.starts_with("765611") {
        return Err("the session id is not a Steam ID".into());
    }
    let mut loader = None;
    if let Some(q) = query {
        let v = q.strip_prefix("v=").ok_or("unknown option in the link")?;
        if v.is_empty() || v.len() > 16 || !v.chars().all(|c| c.is_ascii_digit() || c == '.') || v.starts_with('.') || v.ends_with('.') || v.contains("..") {
            return Err("the loader version in the link is not valid".into());
        }
        loader = Some(v.to_string());
    }
    Ok(JoinRequest { host: id.to_string(), loader })
}

// ---------- signed manifest ----------

#[derive(Debug, Clone, PartialEq)]
pub struct Manifest {
    pub channel: String,
    pub loader: String,
    pub min_launcher: String,
    /// (file name, sha256 hex, download url)
    pub files: Vec<(String, String, String)>,
}

fn hex_decode(s: &str) -> Option<Vec<u8>> {
    let s = s.trim();
    if s.len() % 2 != 0 {
        return None;
    }
    (0..s.len()).step_by(2).map(|i| u8::from_str_radix(&s[i..i + 2], 16).ok()).collect()
}

/// Verifies the signature over the exact manifest bytes, then parses. Returns an error for anything unsigned, wrongly signed or malformed.
pub fn verify_manifest(body: &[u8], sig_hex: &str, pubkey_hex: &str) -> Result<Manifest, String> {
    if pubkey_hex.is_empty() {
        return Err("no signing key is built into this launcher yet: updates are skipped".into());
    }
    let pk: [u8; 32] = hex_decode(pubkey_hex).and_then(|v| v.try_into().ok()).ok_or("the built-in signing key is not valid")?;
    let sig: [u8; 64] = hex_decode(sig_hex).and_then(|v| v.try_into().ok()).ok_or("the signature file is not valid")?;
    let key = VerifyingKey::from_bytes(&pk).map_err(|_| "the built-in signing key is not valid".to_string())?;
    key.verify(body, &Signature::from_bytes(&sig)).map_err(|_| "the manifest signature does not match: not trusted".to_string())?;
    let v: serde_json::Value = serde_json::from_slice(body).map_err(|e| format!("the manifest is not valid JSON: {e}"))?;
    if v["v"].as_u64() != Some(1) {
        return Err("the manifest format is newer than this launcher".into());
    }
    let s = |k: &str| v[k].as_str().map(String::from).ok_or(format!("the manifest has no '{k}'"));
    let mut files = Vec::new();
    for f in v["files"].as_array().ok_or("the manifest has no file list")? {
        let (n, h, u) = (f["name"].as_str().unwrap_or(""), f["sha256"].as_str().unwrap_or(""), f["url"].as_str().unwrap_or(""));
        let name_ok = !n.is_empty() && n.chars().all(|c| c.is_ascii_alphanumeric() || c == '.' || c == '_' || c == '-');
        let url_ok = u.starts_with(RELEASE_DOWNLOADS);   // our own releases only
        if !name_ok || h.len() != 64 || !h.chars().all(|c| c.is_ascii_hexdigit()) || !url_ok {
            return Err(format!("the manifest lists a file that is not allowed: {}", mask_text(n)));
        }
        files.push((n.to_string(), h.to_ascii_lowercase(), u.to_string()));
    }
    Ok(Manifest { channel: s("channel")?, loader: s("loader")?, min_launcher: s("min_launcher")?, files })
}

/// The two loader files a manifest must carry, as (sha256, url). Anything else in the manifest is ignored.
pub fn loader_entries(m: &Manifest) -> Result<[(String, String); 2], String> {
    let get = |n: &str| m.files.iter().find(|f| f.0 == n).map(|f| (f.1.clone(), f.2.clone())).ok_or(format!("the manifest has no {n}"));
    Ok([get("dinput8.dll")?, get(XINPUT_NAME)?])
}

pub fn version_tuple(v: &str) -> Option<(u32, u32, u32)> {
    let mut it = v.trim_start_matches('v').split('.').map(|p| p.parse::<u32>().ok());
    Some((it.next()??, it.next()??, it.next().unwrap_or(Some(0))?))
}

#[derive(Debug, PartialEq)]
pub enum UpdatePlan {
    UpToDate,
    Update { to: String },
    LauncherTooOld { need: String },
    NotStable,
}

pub fn plan_update(installed: Option<&str>, m: &Manifest) -> UpdatePlan {
    if m.channel != "stable" {
        return UpdatePlan::NotStable;
    }
    if version_tuple(LAUNCHER_VERSION) < version_tuple(&m.min_launcher) {
        return UpdatePlan::LauncherTooOld { need: m.min_launcher.clone() };
    }
    match installed.and_then(version_tuple) {
        Some(i) if Some(i) >= version_tuple(&m.loader) => UpdatePlan::UpToDate,
        _ => UpdatePlan::Update { to: m.loader.clone() },
    }
}

// ---------- finding the game on any setup ----------

/// Steps 1 to 3 of ADR 0037 are `core::find_game` (libraryfolders.vdf, Steam locations, appmanifest). This is step 4: a bounded search.
/// It looks for `mgsvtpp.exe` under the given roots, never enters system folders, stops after `max_dirs` folders, and reports progress.
pub fn drive_search(roots: &[PathBuf], max_dirs: usize, progress: &mut dyn FnMut(usize)) -> Vec<PathBuf> {
    const SKIP: &[&str] = &["windows", "$recycle.bin", "system volume information", "proc", "sys", "dev", "run", "tmp", "boot", "lost+found", "node_modules", ".git", "appdata", "programdata", "proton", "compatdata", "shadercache", "workshop", "snap", "var"];
    let mut found = Vec::new();
    let mut q: VecDeque<(PathBuf, u32)> = roots.iter().cloned().map(|r| (r, 0)).collect();
    let mut seen = 0usize;
    while let Some((d, depth)) = q.pop_front() {
        if seen >= max_dirs {
            break;
        }
        seen += 1;
        if seen % 500 == 0 {
            progress(seen);
        }
        if d.join("mgsvtpp.exe").is_file() {
            found.push(d);
            continue;
        }
        if depth >= 7 {
            continue;
        }
        let Ok(rd) = fs::read_dir(&d) else { continue };
        for e in rd.flatten() {
            let Ok(ft) = e.file_type() else { continue };
            if !ft.is_dir() || ft.is_symlink() {
                continue;
            }
            let name = e.file_name().to_string_lossy().to_ascii_lowercase();
            if SKIP.contains(&name.as_str()) || (name.starts_with('.') && name != ".steam" && name != ".local") {
                continue;
            }
            q.push_back((e.path(), depth + 1));
        }
    }
    found
}

/// Local drive roots to search: letters on Windows; the home folder and typical mount points on Linux (mounted disks, SD cards).
pub fn search_roots() -> Vec<PathBuf> {
    let mut v = Vec::new();
    #[cfg(windows)]
    for c in b'C'..=b'Z' {
        let p = PathBuf::from(format!("{}:\\", c as char));
        if p.is_dir() {
            v.push(p);
        }
    }
    #[cfg(not(windows))]
    {
        if let Some(h) = dirs::home_dir() {
            v.push(h);
        }
        for m in ["/run/media", "/media", "/mnt", "/home"] {
            if let Ok(rd) = fs::read_dir(m) {
                for e in rd.flatten() {
                    if e.path().is_dir() {
                        v.push(e.path());
                    }
                }
            }
        }
    }
    v.sort();
    v.dedup();
    v
}

/// Accepts a folder only if its exe is the pinned build. Returns why not in words a player can read.
pub fn verify_game(dir: &Path) -> Result<(), String> {
    let exe = dir.join("mgsvtpp.exe");
    if !exe.is_file() {
        return Err("mgsvtpp.exe is not in that folder".into());
    }
    let sha = sha256_file(&exe).map_err(|e| format!("could not read mgsvtpp.exe: {}", explain_io(&e.to_string())))?;
    if sha == PINNED_GAME_SHA {
        Ok(())
    } else {
        Err("this is not the game build the loader supports (1.0.15.4). Update or verify the game in Steam".into())
    }
}

// ---------- registering the join link ----------

/// The text of the Linux launcher entry. `exe` is quoted; `%u` receives the link.
pub fn desktop_entry(exe: &Path) -> String {
    format!(
        "[Desktop Entry]\nType=Application\nName=Joint Operations Launcher\nComment=Install and start MGSV: Joint Operations\nExec=\"{}\" %u\nTerminal=false\nNoDisplay=true\nMimeType=x-scheme-handler/{LINK_SCHEME};\nCategories=Game;\n",
        exe.display()
    )
}

#[cfg(not(windows))]
pub fn register_link() -> Result<String, String> {
    let exe = std::env::current_exe().map_err(|e| format!("cannot find this program: {e}"))?;
    let dir = dirs::data_dir().ok_or("no user data folder")?.join("applications");
    fs::create_dir_all(&dir).map_err(|e| format!("cannot create {}: {e}", dir.display()))?;
    let f = dir.join("jo-launcher.desktop");
    fs::write(&f, desktop_entry(&exe)).map_err(|e| format!("cannot write the launcher entry: {e}"))?;
    let ok = std::process::Command::new("xdg-mime").args(["default", "jo-launcher.desktop", &format!("x-scheme-handler/{LINK_SCHEME}")]).status().map(|s| s.success()).unwrap_or(false);
    if ok {
        Ok(format!("{LINK_SCHEME}:// links open this launcher"))
    } else {
        Err("the entry was written but xdg-mime did not register it (is xdg-utils installed?)".into())
    }
}

#[cfg(windows)]
pub fn register_link() -> Result<String, String> {
    use winreg::{enums::HKEY_CURRENT_USER, RegKey};
    let exe = std::env::current_exe().map_err(|e| format!("cannot find this program: {e}"))?;
    let hkcu = RegKey::predef(HKEY_CURRENT_USER);
    let (k, _) = hkcu.create_subkey(format!("Software\\Classes\\{LINK_SCHEME}")).map_err(|e| format!("cannot write the registry: {e}"))?;
    k.set_value("", &"URL:Joint Operations").map_err(|e| e.to_string())?;
    k.set_value("URL Protocol", &"").map_err(|e| e.to_string())?;
    let (c, _) = hkcu.create_subkey(format!("Software\\Classes\\{LINK_SCHEME}\\shell\\open\\command")).map_err(|e| e.to_string())?;
    c.set_value("", &format!("\"{}\" \"%1\"", exe.display())).map_err(|e| e.to_string())?;
    Ok(format!("{LINK_SCHEME}:// links open this launcher"))
}

pub fn link_registered() -> bool {
    #[cfg(windows)]
    {
        use winreg::{enums::HKEY_CURRENT_USER, RegKey};
        RegKey::predef(HKEY_CURRENT_USER).open_subkey(format!("Software\\Classes\\{LINK_SCHEME}\\shell\\open\\command")).is_ok()
    }
    #[cfg(not(windows))]
    {
        dirs::data_dir().map(|d| d.join("applications").join("jo-launcher.desktop").is_file()).unwrap_or(false)
    }
}

// ---------- the install run ----------

pub const STEP_FIND: &str = "Find the game";
pub const STEP_BUILD: &str = "Check the game build";
pub const STEP_LOADER: &str = "Install the loader";
pub const STEP_VERIFY: &str = "Check the installed files";
pub const STEP_UPDATE: &str = "Check for a newer loader";
pub const STEP_PROTON: &str = "Proton launch option";
pub const STEP_REMOVE: &str = "Remove the loader";
pub const STEP_LINK: &str = "Register the join link";

/// How the game folder was chosen: automatically, or by the user's Browse button.
pub fn locate_game(rep: &mut Report, browse: Option<&Path>, progress: &mut dyn FnMut(usize)) -> Option<GameInstall> {
    if let Some(p) = browse {
        return match game_from_path(p) {
            Ok(g) => {
                rep.set(STEP_FIND, Mark::Pass, "chosen folder");
                Some(g)
            }
            Err(e) => {
                rep.set(STEP_FIND, Mark::Fail(e), "");
                None
            }
        };
    }
    rep.line("Looking in Steam's library list...");
    if let Some(g) = find_game() {
        rep.set(STEP_FIND, Mark::Pass, "Steam library");
        return Some(g);
    }
    rep.line("Not in a Steam library. Searching local drives (this can take a minute)...");
    let hits = drive_search(&search_roots(), 60_000, progress);
    for h in hits {
        match verify_game(&h) {
            Ok(()) => {
                rep.set(STEP_FIND, Mark::Pass, "found by drive search");
                return game_from_path(&h).ok();
            }
            Err(why) => rep.line(format!("Skipped a folder: {why}")),
        }
    }
    rep.set(STEP_FIND, Mark::Fail("MGSV was not found. Use Browse to pick the folder with mgsvtpp.exe".into()), "");
    None
}

/// Runs the steps on a located game. Writes into the game folder only through `core::install`, which keeps a backup.
pub fn run_install(rep: &mut Report, g: &GameInstall) {
    match verify_game(&g.dir) {
        Ok(()) => rep.set(STEP_BUILD, Mark::Pass, "build 1.0.15.4"),
        Err(e) => {
            rep.set(STEP_BUILD, Mark::Fail(e), "");
            return;
        }
    }
    if game_running() {
        rep.set(STEP_LOADER, Mark::Fail("the game is running. Close it and run this again".into()), "");
        return;
    }
    let st = status(g);
    if st.loader == LoaderState::Current && st.xinput == LoaderState::Current {
        rep.set(STEP_LOADER, Mark::Pass, "already installed and current");
    } else {
        match install(g) {
            Ok(lines) => {
                lines.iter().for_each(|l| rep.line(l.clone()));
                rep.set(STEP_LOADER, Mark::Pass, "");
            }
            Err(e) => {
                rep.set(STEP_LOADER, Mark::Fail(explain_io(&e)), "");
                return;
            }
        }
    }
    let after = status(g);
    let ok = after.loader == LoaderState::Current && after.xinput == LoaderState::Current;
    if ok {
        rep.set(STEP_VERIFY, Mark::Pass, "files match the expected hashes");
    } else {
        rep.set(STEP_VERIFY, Mark::Fail("the files in the game folder do not match what was installed. Antivirus may have removed or changed one".into()), "");
        return;
    }
    if !cfg!(windows) {
        match after.launch_option {
            Some(2) => rep.set(STEP_PROTON, Mark::Pass, "set in Steam"),
            Some(_) => rep.set(STEP_PROTON, Mark::Warn(format!("not set. In Steam, game Properties, Launch Options, paste: {LAUNCH_OPTION}")), ""),
            None => rep.set(STEP_PROTON, Mark::Warn("could not read Steam's settings; see the Workbench guide for the launch option".into()), ""),
        }
    }
}

/// Checks for a newer loader with a signed manifest. Never installs anything: it reports what it found.
pub fn check_update(rep: &mut Report, g: &GameInstall) {
    let installed = installed_loader_version(g);
    let body = match http_text(MANIFEST_URL) {
        Ok(b) => b,
        Err(e) => {
            rep.set(STEP_UPDATE, Mark::Warn(format!("could not reach the update server ({e}). Using the installed loader")), "");
            return;
        }
    };
    let sig = http_text(MANIFEST_SIG_URL).unwrap_or_default();
    match verify_manifest(body.as_bytes(), &sig, MANIFEST_PUBKEY_HEX) {
        Err(e) => rep.set(STEP_UPDATE, Mark::Warn(e), ""),
        Ok(m) => match plan_update(installed.as_deref(), &m) {
            UpdatePlan::UpToDate => rep.set(STEP_UPDATE, Mark::Pass, format!("loader {} is current", m.loader)),
            UpdatePlan::Update { to } => match apply_manifest_update(g, &m, &to) {
                Ok(()) => rep.set(STEP_UPDATE, Mark::Pass, format!("loader updated to {to}")),
                Err(e) => rep.set(STEP_UPDATE, Mark::Warn(format!("update to {to} not applied: {e}. The installed loader was kept")), ""),
            },
            UpdatePlan::LauncherTooOld { need } => rep.set(STEP_UPDATE, Mark::Warn(format!("this launcher is too old, need {need}")), ""),
            UpdatePlan::NotStable => rep.set(STEP_UPDATE, Mark::Warn("the manifest is not on the stable channel".into()), ""),
        },
    }
}

/// Downloads the manifest's loader files, checks each against the signed hash, installs them, re-checks the files on disk,
/// and puts the old files back if anything differs. Never runs while the game runs (install_loader_files refuses).
pub fn apply_manifest_update(g: &GameInstall, m: &Manifest, version: &str) -> Result<(), String> {
    let [(h1, u1), (h2, u2)] = loader_entries(m)?;
    let a = http_get(&u1, 16 << 20)?;
    let b = http_get(&u2, 16 << 20)?;
    if sha256_bytes(&a) != h1 || sha256_bytes(&b) != h2 {
        return Err("a download does not match the signed hash: refused".into());
    }
    let old_a = fs::read(g.dir.join("dinput8.dll")).ok();
    let old_b = fs::read(g.dir.join(XINPUT_NAME)).ok();
    install_loader_files(g, version, &a, &b)?;
    let ok = sha256_file(&g.dir.join("dinput8.dll")).ok().as_deref() == Some(h1.as_str()) && sha256_file(&g.dir.join(XINPUT_NAME)).ok().as_deref() == Some(h2.as_str());
    if !ok {
        if let Some(o) = old_a { let _ = fs::write(g.dir.join("dinput8.dll"), o); }
        if let Some(o) = old_b { let _ = fs::write(g.dir.join(XINPUT_NAME), o); }
        return Err("the files on disk did not match after writing; the old loader was put back".into());
    }
    Ok(())
}

fn http_text(url: &str) -> Result<String, String> {
    ureq::get(url).timeout(std::time::Duration::from_secs(8)).call().map_err(|e| e.to_string())?.into_string().map_err(|e| e.to_string())
}

/// Points the game at the host (the existing Packline partner setting) and asks Steam to start it. The caller asked the user first.
pub fn join(rep: &mut Report, g: &GameInstall, req: &JoinRequest) -> Result<(), String> {
    set_partner(g, &req.host).map_err(|e| format!("could not set the session partner: {e}"))?;
    rep.line(format!("Session partner set: {}", mask_steam_id(&req.host)));
    launch()?;
    rep.line("Steam was asked to start the game.");
    Ok(())
}

#[cfg(test)]
mod tests {
    use super::*;
    use ed25519_dalek::{Signer, SigningKey};

    fn key() -> (SigningKey, String) {
        let sk = SigningKey::from_bytes(&[7u8; 32]);
        let pk = sk.verifying_key().to_bytes().iter().map(|b| format!("{b:02x}")).collect::<String>();
        (sk, pk)
    }
    fn sig_hex(sk: &SigningKey, body: &[u8]) -> String {
        sk.sign(body).to_bytes().iter().map(|b| format!("{b:02x}")).collect()
    }
    fn manifest_body(url: &str) -> Vec<u8> {
        format!(r#"{{"v":1,"channel":"stable","loader":"0.21.0","min_launcher":"0.1.0","files":[{{"name":"dinput8.dll","sha256":"{}","url":"{}"}}]}}"#, "ab".repeat(32), url).into_bytes()
    }

    #[test]
    fn join_link_is_strict() {
        let ok = parse_join_link("jointops://join/76561198000000001").unwrap();
        assert_eq!(ok, JoinRequest { host: "76561198000000001".into(), loader: None });
        assert_eq!(parse_join_link("jointops://join/76561198000000001/").unwrap().host, "76561198000000001");
        assert_eq!(parse_join_link("jointops://join/76561198000000001?v=0.21.0").unwrap().loader.as_deref(), Some("0.21.0"));
        for bad in [
            "", "http://join/76561198000000001", "jointops://run/76561198000000001", "jointops://join/1234", "jointops://join/76561198000000001extra",
            "jointops://join/../etc/passwd", "jointops://join/76561198000000001?x=1", "jointops://join/76561198000000001?v=", "jointops://join/76561198000000001?v=1..2",
            "jointops://join/76561198000000001?v=1.2;rm", "jointops://join/76561198000000001?v=.1", "jointops://join/%37656119800000000", "jointops://join/ 76561198000000001",
            "jointops://join/76561198000000001 --game x", "jointops://join/12345678901234567", "jointops://join/76561198000000001?v=1&v=2", "JOINTOPS://join/76561198000000001",
        ] {
            assert!(parse_join_link(bad).is_err(), "should be refused: {bad}");
        }
    }

    #[test]
    fn manifest_needs_a_valid_signature() {
        let (sk, pk) = key();
        let body = manifest_body(&format!("{RELEASE_DOWNLOADS}v0.21.0/dinput8.dll"));
        let m = verify_manifest(&body, &sig_hex(&sk, &body), &pk).unwrap();
        assert_eq!((m.loader.as_str(), m.channel.as_str(), m.files.len()), ("0.21.0", "stable", 1));
        // a changed byte, a wrong signature, a wrong key, junk, and no key at all are all refused
        let mut tampered = body.clone();
        tampered[10] ^= 1;
        assert!(verify_manifest(&tampered, &sig_hex(&sk, &body), &pk).is_err());
        let other = SigningKey::from_bytes(&[9u8; 32]);
        assert!(verify_manifest(&body, &sig_hex(&other, &body), &pk).is_err());
        assert!(verify_manifest(&body, "zz", &pk).is_err());
        assert!(verify_manifest(&body, &sig_hex(&sk, &body), "").unwrap_err().contains("no signing key"));
        assert!(verify_manifest(&body, &sig_hex(&sk, &body), "00").is_err());
    }

    #[test]
    fn manifest_only_allows_our_releases_and_safe_names() {
        let (sk, pk) = key();
        for (name, url) in [("dinput8.dll", "https://evil.example/dinput8.dll"), ("../x.dll", &format!("{RELEASE_DOWNLOADS}a")), ("a b.dll", &format!("{RELEASE_DOWNLOADS}a"))] {
            let body = format!(r#"{{"v":1,"channel":"stable","loader":"0.21.0","min_launcher":"0.1.0","files":[{{"name":"{name}","sha256":"{}","url":"{url}"}}]}}"#, "ab".repeat(32)).into_bytes();
            assert!(verify_manifest(&body, &sig_hex(&sk, &body), &pk).is_err(), "{name} {url}");
        }
        let body = br#"{"v":2,"channel":"stable","loader":"1.0.0","min_launcher":"0.1.0","files":[]}"#.to_vec();
        assert!(verify_manifest(&body, &sig_hex(&sk, &body), &pk).unwrap_err().contains("newer"));
    }

    #[test]
    fn loader_entries_need_both_files() {
        let f = |n: &str| (n.to_string(), "ab".repeat(32), format!("{RELEASE_DOWNLOADS}loader-v1/{n}"));
        let mut m = Manifest { channel: "stable".into(), loader: "1.0.0".into(), min_launcher: "0.1.0".into(), files: vec![f("dinput8.dll"), f(XINPUT_NAME)] };
        assert!(loader_entries(&m).is_ok());
        m.files.pop();
        assert!(loader_entries(&m).unwrap_err().contains("xinput"));
    }

    #[test]
    fn update_plan() {
        let m = |loader: &str, ch: &str, min: &str| Manifest { channel: ch.into(), loader: loader.into(), min_launcher: min.into(), files: vec![] };
        assert_eq!(plan_update(Some("0.20.0"), &m("0.20.0", "stable", "0.1.0")), UpdatePlan::UpToDate);
        assert_eq!(plan_update(Some("0.21.0"), &m("0.20.0", "stable", "0.1.0")), UpdatePlan::UpToDate);
        assert_eq!(plan_update(Some("0.19.0"), &m("0.20.0", "stable", "0.1.0")), UpdatePlan::Update { to: "0.20.0".into() });
        assert_eq!(plan_update(None, &m("0.20.0", "stable", "0.1.0")), UpdatePlan::Update { to: "0.20.0".into() });
        assert_eq!(plan_update(Some("0.19.0"), &m("0.20.0", "beta", "0.1.0")), UpdatePlan::NotStable);
        assert_eq!(plan_update(Some("0.19.0"), &m("0.20.0", "stable", "99.0.0")), UpdatePlan::LauncherTooOld { need: "99.0.0".into() });
        assert_eq!(version_tuple("v1.2"), Some((1, 2, 0)));
        assert_eq!(version_tuple("x"), None);
    }

    #[test]
    fn masking_removes_what_rule_5_names() {
        let t = mask_text("id 76561198000000001 at 192.168.1.5 in /home/forge/.steam and C:\\Users\\Bob\\Desktop, build 1.0.15.4, loader 0.20.0");
        assert!(t.contains("7656...0001"), "{t}");
        assert!(!t.contains("76561198000000001") && !t.contains("192.168") && !t.contains("forge") && !t.contains("Bob"), "{t}");
        assert!(t.contains("build 1.0.15.4") && t.contains("loader 0.20.0"), "{t}");
        assert!(t.contains("/home/(user)/.steam") && t.contains("\\Users\\(user)\\Desktop"), "{t}");
        assert_eq!(mask_text("plain text 12345"), "plain text 12345");
        assert_eq!(mask_text("12345678901234567"), "12345678901234567"); // 17 digits but not a Steam ID
        // masking twice changes nothing more
        assert_eq!(mask_text(&t), t);
    }

    #[test]
    fn drive_search_finds_the_game_and_stays_bounded() {
        let root = std::env::temp_dir().join(format!("jo-search-{}", std::process::id()));
        let _ = fs::remove_dir_all(&root);
        let game = root.join("Games").join("SteamLibrary").join("steamapps").join("common").join("MGS_TPP");
        fs::create_dir_all(&game).unwrap();
        fs::write(game.join("mgsvtpp.exe"), b"x").unwrap();
        fs::create_dir_all(root.join("windows").join("hidden")).unwrap();
        fs::write(root.join("windows").join("hidden").join("mgsvtpp.exe"), b"x").unwrap();   // inside a skipped folder: not found
        let mut ticks = 0;
        let hits = drive_search(&[root.clone()], 1000, &mut |_| ticks += 1);
        assert_eq!(hits, vec![game.clone()]);
        // a tiny budget stops the search before it reaches the game
        assert!(drive_search(&[root.clone()], 2, &mut |_| {}).is_empty());
        // the wrong exe is rejected by the hash check, with a reason
        assert!(verify_game(&game).unwrap_err().contains("1.0.15.4"));
        assert!(verify_game(&root).unwrap_err().contains("not in that folder"));
        let _ = fs::remove_dir_all(&root);
    }

    #[test]
    fn report_marks_and_masked_copy() {
        let mut r = Report::default();
        r.set(STEP_FIND, Mark::Pass, "Steam library");
        assert!(r.all_pass() && !r.failed());
        r.set(STEP_BUILD, Mark::Fail("wrong build in /home/bob/x".into()), "");
        assert!(r.failed() && !r.all_pass());
        r.set(STEP_BUILD, Mark::Pass, "fixed");   // a later result replaces the earlier mark
        assert!(!r.failed() && r.steps.len() == 2);
        r.set(STEP_PROTON, Mark::Warn("not set".into()), "");
        assert!(r.all_pass());
        r.line("steam id 76561198000000001");
        let t = r.masked_text();
        assert!(t.contains("[OK  ] Find the game") && t.contains("[WARN] Proton launch option: not set") && t.contains("7656...0001") && !t.contains("bob"));
    }

    #[test]
    fn desktop_entry_text() {
        let t = desktop_entry(Path::new("/opt/jo/JO-Launcher"));
        assert!(t.contains("Exec=\"/opt/jo/JO-Launcher\" %u") && t.contains("MimeType=x-scheme-handler/jointops;") && t.contains("NoDisplay=true"));
    }
}
