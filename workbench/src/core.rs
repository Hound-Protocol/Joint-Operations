//! Everything JO_Workbench does, without any window: find the game, install, remove, report.
//! The window (main.rs) and the command line both call these functions.

use sha2::{Digest, Sha256};
use std::fs;
use std::io::{Read, Write};
use std::path::{Path, PathBuf};

pub const WORKBENCH_VERSION: &str = env!("CARGO_PKG_VERSION");
/// The tester-facing release name: Probe N-MX. N = a whole new test, M = a deeper pass of the same test,
/// X = a small targeted variant (A, B, C…). Shown in the window, package names and reports.
/// The tier name of this build (ADR 0028): Bronze 1, ALPHA. Tags are `bronze-1`, fixes `bronze-1a`.
pub const PROBE: &str = "Bronze 1";
/// File-safe form of PROBE for names and tags.
pub fn tier_slug() -> String { PROBE.to_ascii_lowercase().replace(' ', "-") }
/// Version of the report zip's layout and summary fields. Raise it when either changes.
pub const REPORT_FORMAT: u32 = 2;
pub const APP_ID: &str = "287700";
pub const LOADER: &[u8] = include_bytes!("../../native/loader/out/dinput8.dll");
pub const LOADER_VERSION: &str = "0.19.0";
/// The connection test (Probe 5-0B): runs the loader's link test before the game, through the game's own steam_api64.dll.
/// Windows runs it directly; Linux runs it through the game's own Proton (Probe 5-1A).
pub const LINKTEST: &[u8] = include_bytes!("../../native/linktest/out/jo-linktest.exe");
/// The controller stand-in (Probe 6-0B): xinput1_3.dll in the game folder, counts the game rhythm (native/xinput)
pub const XINPUT: &[u8] = include_bytes!("../../native/xinput/out/xinput1_3.dll");
pub const XINPUT_NAME: &str = "xinput1_3.dll";
pub const XINPUT_BACKUP: &str = "xinput1_3.dll.jo-backup";
/// The probe plan (timings the loader reads at start), written to JointOps\probe-plan.ini by Install
pub const PROBE_PLAN: &str = include_str!("../probes/plan.ini");
/// mgsvtpp.exe 1.0.15.4 (Steam), 166,517,760 bytes. Pinned from the first tester report, 2026-12-03.
pub const PINNED_GAME_SHA: &str = "085c2f82d1c963c40b3d2d55786661dfee2b18cbbf388a710c00fa76c5e9bb45";
/// Earlier Joint Operations loader builds, so they are updated rather than backed up as someone else's DLL.
const KNOWN_JO_LOADERS: &[&str] = &[
    "a4bdc14d16055fd737608cc0a7f28a2e0ec334854649c03674b15c4ec0c2510c", // 0.17.0, Probe 7-1A
    "f3a1c1efa791cf5908a6fd0bcc1f6a7e3ba99d3548d0879299c807f3f25c2a92", // 0.16.0, Probe 7-0A
    "5931870c147fae488d06a85c9ae8361fa01d0da967a2c70c0758a190a61cc32e", // 0.15.0, Probe 6-2J
    "49bb60e04b0b905db8a571409f2a1e98a57c3003581a1bd2572b69fa80c62566", // 0.14.1, Probe 6-2I second build
    "9e37c5d1a693ff735be293435b106f5e5d9846611e62e45b46bd501b662a126c", // 0.14.0, Probe 6-2I
    "5269bd35e0e158da96914772ce01ba4dc8fea84588e91b51e483517850552c14", // 0.13.0, Probe 6-2H
    "b53ae32a2e6579774087ae35318c6302d77a48d472fa9f96f1f2cfeae6fac9eb", // 0.0.2, first hand-sent build
    "0cd31bccf78a4d3c4481045c40fcc6cedaae9f3270b461f264801f1055d7034f", // 0.0.2, Probes 1-2
    "f99a14d2b968aa7dab4c58279d116604f61e2500f331595a9da500a43e15aac8", // 0.0.3, Probe 3-0A
    "011efdcf444f356bc6f671444f1494e0dfb6ed67fba3cbf0380ec0cf313bc495", // 0.0.4, Probe 3-0B
    "767fc165d9d6f3093d0d983fd8bf1616ee555bb23df604611516ceab2e01c951", // 0.0.5, Probe 3-0C
    "a8d8f442d01c13bf1f0e05d79f4776d8c3382bb1ab96ee17547237cfaf0922f5", // 0.0.6, Probe 4-0A
    "dfba0cca28f1a12e225b44f145a58e3bc661479214741c05d35ebaba3170fbb8", // 0.0.7, Probe 4-1A
    "9630fadf9dac4d5016b43359527aa4f0bd022f43cfdfe2207e5d7cd9bbdd1f44", // 0.0.8, Probe 5-0A
    "cd54243d36fbcbee972daf7dfd1fc8f3fb601006c4f92d13b4110e7554a8e703", // 0.0.9, Probe 5-0B
    "9313c2226da84837d7460ca461ac107840b172a7881b2a7c33739309fe7857d6", // 0.0.10, Probe 5-0C
    "370deca8e69bf37e983f77746d2ba67cc3a341d4e0c0925f01babb9f531cbb72", // 0.0.11, Probe 5-0C fixed build 0.8.1
    "1be9d207b6189eb26ea3a7212545589539439afe0a0d3127505df88b253c60cb", // 0.0.12, Probe 5-0C fixed build 0.8.2
    "01bf4bfdc6f38269ea148f295189a56b9663c6b07874570c9efedc9b3a094a2b", // 0.1.0, Probe 5-1A
    "b838895b78c9199c3c31630adec44df755af4c1ab858448ca2793e5062b6429b", // 0.1.1, Probe 5-1A fixed build 0.9.1
    "1342dcbb963b3f9ee956a82c68becc1fbdf6091cfcd0ac03bb56811f809ba7b2", // 0.2.0, Probe 6-0A
    "c6058627044de4e7197e3c4e37dff2ff9f023e3f6a6afacd26d0bec02ab7a052", // 0.3.0, Probe 6-0B
    "a30dd30e2d521aeb26e4fa42241a6434001613362fe63bc24765c0d9a8275bc0", // 0.4.0, Probe 6-1A
    "cc78fd5b0957ef5dad04fe752d81ab5c06f66fadea8689ecc756b290f491fd7a", // 0.4.1, loader-only update
    "f0134d2b25d5f20bfb0df69a5b997b860f2d7b11148ca1ad252e25588fb02fd3", // 0.4.2, Probe 6-1A
    "353f6b1b7a0ac9c57dab6dedb2cdeba2faadc7653c0dc8565f879ac0138a05c1", // 0.4.3, Probe 6-1A
    "e5ef3cfd7d93f9bda3ef168f4481d851ad7b015393a5f8faae58ebd7288ec184", // 0.5.0, Probe 6-2A
    "162230c8bcdb5985e20b4e460243a62a856b418f3ad8083ae688a4319caf0e7a", // 0.6.0, Probe 6-2A
    "b28195e8f00e958a802201a5af4da1dc1562bbe7dc6f8aa7b23f75f52fab0092", // 0.6.1, Probe 6-2A
    "ed3984dd338173079f70f68c628219ee9928851f10f38e20bfb6f5241ee71331", // 0.7.0, Probe 6-2B
    "7767a7084bf3028ac5a373a29af827af3406c3c88329188ec6aed77fa1327b04", // 0.8.0, Probe 6-2C
    "0ca5feacdb6990b5a3b53770867273664f5d5e983e9d5ff6138cecd803d85125", // 0.8.1, Probe 6-2C fixed build 0.15.1
    "afb7131659685aa5cf2f69efc5d14134e833ae9b933062c566583c053232d373", // 0.9.0, Probe 6-2D
    "54d250f22efed7423eb4374bf7caa6bf3197a1edaeeff498330bd2a3cb74e641", // 0.10.1, Probe 6-2E
    "5b64b42c2efc0d4aa3ad4ff09ab9d6bf394f36e5984d56602d53998057dec3a3", // 0.11.0, Probe 6-2F
    "21616da85d7be4b87e80d44f07c10f0e6e1f489dea6d74b46a78326006138b03", // 0.12.0, Probe 6-2G
    "6213c84d0e7e08e8df95590b0920e85587370b2a9654c4e47b300c75948b629b", // 0.10.0, Probe 6-2E
    "807d4c4058cae26dd033c0503f5a41a51a3df521a812b6eac599c2c44d8765c1", // 0.17.1, Bronze 1
    "b9f598bb4616108cb614d50dee86ebf6fd1391b6034fc4de0fe4648c85accfbb", // 0.18.0, Bronze 1
    "82f504829e17cac88cfe48fc4a63ffa13e6b50fcba9ee392e731acf496c76229", // 0.18.1, Bronze 1
];
pub const RELEASES_API: &str = "https://api.github.com/repos/Hound-Protocol/Joint-Operations/releases?per_page=20";
pub const RELEASES_PAGE: &str = "https://hound-protocol.github.io/joint-operations-web/#/download";
pub const BACKUP_NAME: &str = "dinput8.dll.jo-backup";
pub const MARKER_NAME: &str = "workbench.txt";
/// Proton loads the game folder's dinput8.dll (the loader) and xinput1_3.dll (the controller stand-in, from 6-0B) only when told to
pub const LAUNCH_OPTION: &str = r#"PROTON_LOG=1 WINEDEBUG=+seh,+loaddll WINEDLLOVERRIDES="dinput8,xinput1_3=n,b" %command%"#;
fn ini_default() -> String {
    format!("; Written by JO_Workbench. Install fills in an empty sha256 and leaves other values alone.\n[game]\n; SHA-256 of mgsvtpp.exe 1.0.15.4\nsha256={PINNED_GAME_SHA}\n")
}

pub fn sha256_bytes(b: &[u8]) -> String {
    hex(&Sha256::digest(b))
}

/// The game exe's SHA-256 and its file version (from the version resource), read in one pass. Lets the Workbench say
/// "1.0.15.4, but changed" for an exe that mods or patches altered.
pub fn exe_facts(p: &Path) -> std::io::Result<(String, Option<String>)> {
    let mut f = fs::File::open(p)?;
    let mut h = Sha256::new();
    let mut buf = vec![0u8; 1 << 20];
    let (mut tail, mut ver) = (Vec::<u8>::new(), None);
    loop {
        let n = std::io::Read::read(&mut f, &mut buf)?;
        if n == 0 {
            break;
        }
        h.update(&buf[..n]);
        if ver.is_none() {
            tail.extend_from_slice(&buf[..n]);
            if let Some(i) = tail.windows(4).position(|w| w == [0xBD, 0x04, 0xEF, 0xFE]) {
                if tail.len() >= i + 16 {
                    let rd = |o: usize| u32::from_le_bytes([tail[i + o], tail[i + o + 1], tail[i + o + 2], tail[i + o + 3]]);
                    let (ms, ls) = (rd(8), rd(12));
                    ver = Some(format!("{}.{}.{}.{}", ms >> 16, ms & 0xffff, ls >> 16, ls & 0xffff));
                }
            }
            let keep = tail.len().saturating_sub(32);
            tail.drain(..keep);
        }
    }
    Ok((hex(&h.finalize()), ver))
}

pub fn sha256_file(p: &Path) -> std::io::Result<String> {
    let mut f = fs::File::open(p)?;
    let mut h = Sha256::new();
    let mut buf = vec![0u8; 1 << 20];
    loop {
        let n = f.read(&mut buf)?;
        if n == 0 {
            break;
        }
        h.update(&buf[..n]);
    }
    Ok(hex(&h.finalize()))
}

fn hex(b: &[u8]) -> String {
    b.iter().map(|x| format!("{x:02x}")).collect()
}

pub fn loader_sha() -> String {
    sha256_bytes(LOADER)
}

// ---------- Valve's KeyValues (VDF) text format: just enough to read Steam's own files ----------

#[derive(Debug, Clone)]
pub enum Vdf {
    Str(String),
    Map(Vec<(String, Vdf)>),
}

impl Vdf {
    pub fn get(&self, key: &str) -> Option<&Vdf> {
        match self {
            Vdf::Map(m) => m.iter().find(|(k, _)| k.eq_ignore_ascii_case(key)).map(|(_, v)| v),
            _ => None,
        }
    }
    pub fn str(&self) -> Option<&str> {
        match self {
            Vdf::Str(s) => Some(s),
            _ => None,
        }
    }
    pub fn entries(&self) -> &[(String, Vdf)] {
        match self {
            Vdf::Map(m) => m,
            _ => &[],
        }
    }
    /// Depth-first search for the first value under `key` anywhere in the tree.
    pub fn find(&self, key: &str) -> Option<&Vdf> {
        for (k, v) in self.entries() {
            if k.eq_ignore_ascii_case(key) {
                return Some(v);
            }
            if let Some(x) = v.find(key) {
                return Some(x);
            }
        }
        None
    }
}

pub fn parse_vdf(text: &str) -> Vdf {
    let mut toks = Vec::new();
    let mut it = text.chars().peekable();
    while let Some(c) = it.next() {
        match c {
            '"' => {
                let mut s = String::new();
                while let Some(c) = it.next() {
                    match c {
                        '\\' => match it.next() {
                            Some('n') => s.push('\n'),
                            Some('t') => s.push('\t'),
                            Some(o) => s.push(o),
                            None => {}
                        },
                        '"' => break,
                        o => s.push(o),
                    }
                }
                toks.push(Some(s));
            }
            '{' => toks.push(None),
            '}' => toks.push(Some("\u{0}}".into())),
            '/' if it.peek() == Some(&'/') => {
                for c in it.by_ref() {
                    if c == '\n' {
                        break;
                    }
                }
            }
            _ => {}
        }
    }
    let mut pos = 0;
    fn block(t: &[Option<String>], pos: &mut usize) -> Vec<(String, Vdf)> {
        let mut out = Vec::new();
        while *pos < t.len() {
            let key = match &t[*pos] {
                Some(k) if k == "\u{0}}" => {
                    *pos += 1;
                    return out;
                }
                Some(k) => k.clone(),
                None => {
                    *pos += 1;
                    continue;
                }
            };
            *pos += 1;
            match t.get(*pos) {
                Some(None) => {
                    *pos += 1;
                    out.push((key, Vdf::Map(block(t, pos))));
                }
                Some(Some(v)) if v != "\u{0}}" => {
                    *pos += 1;
                    out.push((key, Vdf::Str(v.clone())));
                }
                _ => {}
            }
        }
        out
    }
    Vdf::Map(block(&toks, &mut pos))
}

// ---------- finding Steam and the game ----------

pub fn steam_roots() -> Vec<PathBuf> {
    let mut v: Vec<PathBuf> = Vec::new();
    if let Ok(p) = std::env::var("JO_STEAM_ROOT") {
        v.push(PathBuf::from(p)); // for tests and unusual installs
    }
    #[cfg(windows)]
    {
        use winreg::{enums::*, RegKey};
        for (hive, key, val) in [
            (HKEY_CURRENT_USER, r"Software\Valve\Steam", "SteamPath"),
            (HKEY_LOCAL_MACHINE, r"SOFTWARE\WOW6432Node\Valve\Steam", "InstallPath"),
            (HKEY_LOCAL_MACHINE, r"SOFTWARE\Valve\Steam", "InstallPath"),
        ] {
            if let Ok(k) = RegKey::predef(hive).open_subkey(key) {
                if let Ok(s) = k.get_value::<String, _>(val) {
                    v.push(PathBuf::from(s.replace('/', "\\")));
                }
            }
        }
        v.push(PathBuf::from(r"C:\Program Files (x86)\Steam"));
    }
    #[cfg(not(windows))]
    if let Some(h) = dirs::home_dir() {
        for rel in [
            ".local/share/Steam",
            ".steam/steam",
            ".steam/root",
            ".var/app/com.valvesoftware.Steam/.local/share/Steam",
            "snap/steam/common/.local/share/Steam",
        ] {
            v.push(h.join(rel));
        }
    }
    dedup(v.into_iter().filter(|p| p.join("steamapps").is_dir()).collect())
}

/// fs::canonicalize on Windows adds a \\?\ prefix; strip it so paths read normally.
fn plain(p: PathBuf) -> PathBuf {
    let s = p.to_string_lossy();
    match s.strip_prefix(r"\\?\") {
        Some(r) if !r.starts_with("UNC") => PathBuf::from(r),
        _ => p,
    }
}

fn dedup(v: Vec<PathBuf>) -> Vec<PathBuf> {
    let mut out: Vec<PathBuf> = Vec::new();
    for p in v {
        let c = plain(fs::canonicalize(&p).unwrap_or(p));
        if !out.contains(&c) {
            out.push(c);
        }
    }
    out
}

pub fn libraries(root: &Path) -> Vec<PathBuf> {
    let mut v = vec![root.to_path_buf()];
    if let Ok(t) = fs::read_to_string(root.join("steamapps").join("libraryfolders.vdf")) {
        let vdf = parse_vdf(&t);
        if let Some(lf) = vdf.get("libraryfolders") {
            for (_, e) in lf.entries() {
                if let Some(p) = e.get("path").and_then(|p| p.str()) {
                    v.push(PathBuf::from(p));
                }
            }
        }
    }
    dedup(v.into_iter().filter(|p| p.join("steamapps").is_dir()).collect())
}

#[derive(Debug, Clone)]
pub struct GameInstall {
    pub dir: PathBuf,
    pub library: Option<PathBuf>,
    pub steam_root: Option<PathBuf>,
}

pub fn find_game() -> Option<GameInstall> {
    for root in steam_roots() {
        for lib in libraries(&root) {
            let sa = lib.join("steamapps");
            let installdir = fs::read_to_string(sa.join(format!("appmanifest_{APP_ID}.acf")))
                .ok()
                .and_then(|t| parse_vdf(&t).find("installdir").and_then(|v| v.str()).map(String::from))
                .unwrap_or_else(|| "MGS_TPP".into());
            let dir = sa.join("common").join(installdir);
            if dir.join("mgsvtpp.exe").is_file() {
                return Some(GameInstall { dir, library: Some(lib), steam_root: Some(root.clone()) });
            }
        }
    }
    None
}

pub fn game_from_path(p: &Path) -> Result<GameInstall, String> {
    let dir = if p.is_file() { p.parent().unwrap_or(p).to_path_buf() } else { p.to_path_buf() };
    if dir.join("mgsvtpp.exe").is_file() {
        Ok(GameInstall { dir, library: None, steam_root: None })
    } else {
        Err(format!("No mgsvtpp.exe in {}", dir.display()))
    }
}

// ---------- status ----------

#[derive(Debug, Clone, PartialEq)]
pub enum LoaderState {
    NotInstalled,
    Current,
    OlderJo(String),
    Foreign, // a dinput8.dll that is not ours (often Infinite Heaven's IHHook)
}

#[derive(Debug, Clone)]
pub struct Status {
    pub loader: LoaderState,
    pub xinput: LoaderState,            // the controller stand-in (6-0B)
    pub mods: Vec<String>,              // other mods seen in the game folder (SnakeBite, Infinite Heaven)
    pub backup_present: bool,
    pub proton: Option<bool>,           // Some(true) when a Proton prefix for the game exists
    pub launch_option: Option<u8>,      // Linux: 0 missing, 1 an older one without xinput1_3, 2 set
    pub logs: Vec<PathBuf>,
    pub dumps: Vec<PathBuf>,
}

pub fn marker_sha(g: &GameInstall) -> Option<String> {
    let t = fs::read_to_string(g.dir.join("JointOps").join(MARKER_NAME)).ok()?;
    t.lines().find_map(|l| l.strip_prefix("loader_sha256=").map(|s| s.trim().to_string()))
}

pub fn xinput_sha() -> String {
    static S: std::sync::OnceLock<String> = std::sync::OnceLock::new();
    S.get_or_init(|| sha256_bytes(XINPUT)).clone()
}
fn marker_value(g: &GameInstall, key: &str) -> Option<String> {
    let t = fs::read_to_string(g.dir.join("JointOps").join(MARKER_NAME)).ok()?;
    t.lines().find_map(|l| l.strip_prefix(&format!("{key}=")).map(|s| s.trim().to_string()))
}
/// Other mods in the game folder: SnakeBite (snakebite.xml) and Infinite Heaven (the mod folder, IHHook's log)
pub fn mods_found(g: &GameInstall) -> Vec<String> {
    let mut m = Vec::new();
    if g.dir.join("snakebite.xml").is_file() {
        m.push("SnakeBite".to_string());
    }
    if g.dir.join("mod").is_dir() || g.dir.join("ihhook_log.txt").is_file() {
        m.push("Infinite Heaven".to_string());
    }
    m
}
pub fn status(g: &GameInstall) -> Status {
    let dll = g.dir.join("dinput8.dll");
    let loader = if !dll.is_file() {
        LoaderState::NotInstalled
    } else {
        let s = sha256_file(&dll).unwrap_or_default();
        let newer = marker_value(g, "loader_version").and_then(|v| parse_version(&v)) > parse_version(LOADER_VERSION);
        if s == loader_sha() || (Some(s.clone()) == marker_sha(g) && newer) {
            LoaderState::Current // the Workbench's own loader, or a newer one from UPDATE LOADER
        } else if Some(s.clone()) == marker_sha(g) || KNOWN_JO_LOADERS.contains(&s.as_str()) {
            LoaderState::OlderJo(s)
        } else {
            LoaderState::Foreign
        }
    };
    let xi = g.dir.join(XINPUT_NAME);
    let xinput = if !xi.is_file() {
        LoaderState::NotInstalled
    } else {
        let s = sha256_file(&xi).unwrap_or_default();
        let ours = Some(s.clone()) == marker_value(g, "xinput_sha256");
        if s == xinput_sha() || (ours && matches!(loader, LoaderState::Current)) {
            LoaderState::Current
        } else if ours {
            LoaderState::OlderJo(s)
        } else {
            LoaderState::Foreign
        }
    };
    let jo = g.dir.join("JointOps");
    let (mut logs, mut dumps) = (Vec::new(), Vec::new());
    if let Ok(rd) = fs::read_dir(&jo) {
        for e in rd.flatten() {
            let p = e.path();
            match p.extension().and_then(|x| x.to_str()) {
                Some("log") => logs.push(p),
                Some("dmp") => dumps.push(p),
                _ => {}
            }
        }
    }
    logs.sort();
    dumps.sort();
    let proton = g.library.as_ref().map(|l| l.join("steamapps").join("compatdata").join(APP_ID).is_dir());
    Status {
        loader,
        xinput,
        mods: mods_found(g),
        backup_present: g.dir.join(BACKUP_NAME).is_file(),
        proton: if cfg!(windows) { None } else { proton },
        launch_option: if cfg!(windows) { None } else { g.steam_root.as_ref().map(|r| launch_option_set(r)) },
        logs,
        dumps,
    }
}

/// Reads (never writes) Steam's per-user config: 2 when the game's launch options load both our files, 1 when only
/// the loader (an option from before 6-0B), 0 when neither.
pub fn launch_option_set(steam_root: &Path) -> u8 {
    let Ok(rd) = fs::read_dir(steam_root.join("userdata")) else { return 0 };
    for u in rd.flatten() {
        let p = u.path().join("config").join("localconfig.vdf");
        if let Ok(t) = fs::read_to_string(&p) {
            let v = parse_vdf(&t);
            if let Some(app) = v.find("apps").and_then(|a| a.get(APP_ID)) {
                if let Some(o) = app.get("LaunchOptions").and_then(|o| o.str()) {
                    return launch_option_level(o);
                }
            }
        }
    }
    0
}

pub fn launch_option_level(o: &str) -> u8 {
    let Some(i) = o.find("WINEDLLOVERRIDES=") else { return 0 };
    let v: String = o[i + 17..].trim_start_matches('"').chars().take_while(|c| *c != '"' && *c != ' ').collect();
    let native = |dll: &str| v.split(';').any(|part| part.split_once('=').is_some_and(|(names, mode)| names.split(',').any(|n| n.trim() == dll) && mode.starts_with('n')));
    match (native("dinput8"), native("xinput1_3")) {
        (true, true) => 2,
        (true, false) => 1,
        _ => 0,
    }
}

// ---------- install and remove ----------

pub fn install(g: &GameInstall) -> Result<Vec<String>, String> {
    let mut log = Vec::new();
    let dll = g.dir.join("dinput8.dll");
    let backup = g.dir.join(BACKUP_NAME);
    // A newer loader from UPDATE LOADER stays: Install never puts this Workbench's older built-in loader over it (0.13.1;
    // before, REINSTALL brought back the old loader and its old in-game window)
    let st0 = status(g);
    let dll_sha = sha256_file(&dll).ok();
    let keep = matches!(st0.loader, LoaderState::Current) && dll_sha.as_deref().is_some_and(|s| s != loader_sha());
    let keep_ver = if keep { marker_value(g, "loader_version") } else { None };
    match st0.loader {
        LoaderState::Current if keep => log.push(format!("Kept the newer loader {} from UPDATE LOADER.", keep_ver.clone().unwrap_or_default())),
        LoaderState::Current => log.push("The loader is already installed and current; rewriting it.".into()),
        LoaderState::OlderJo(_) => log.push("Updating an older Joint Operations loader.".into()),
        LoaderState::Foreign => {
            if backup.exists() {
                return Err(format!(
                    "There is a dinput8.dll that is not ours, and a backup ({BACKUP_NAME}) already exists. \
                     Move one of them out of the game folder by hand, then try again."
                ));
            }
            fs::rename(&dll, &backup).map_err(|e| format!("Could not back up the existing dinput8.dll: {e}"))?;
            log.push(format!(
                "Backed up the existing dinput8.dll to {BACKUP_NAME}. If it was Infinite Heaven's IHHook, IH's in-game menu is off until you remove the Workbench loader."
            ));
        }
        LoaderState::NotInstalled => {}
    }
    if !keep {
        fs::write(&dll, LOADER).map_err(|e| format!("Could not write dinput8.dll: {e} (is the game running?)"))?;
        let got = sha256_file(&dll).map_err(|e| e.to_string())?;
        if got != loader_sha() {
            return Err("dinput8.dll did not verify after writing. Antivirus may have changed or removed it.".into());
        }
    }
    let (m_ver, m_sha) = if keep { (keep_ver.clone().unwrap_or_else(|| LOADER_VERSION.into()), dll_sha.clone().unwrap_or_default()) } else { (LOADER_VERSION.to_string(), loader_sha()) };
    // the controller stand-in, backing up an xinput1_3.dll that is not ours (another mod's) the same way
    let xi = g.dir.join(XINPUT_NAME);
    let xb = g.dir.join(XINPUT_BACKUP);
    if matches!(status(g).xinput, LoaderState::Foreign) {
        if xb.exists() {
            return Err(format!("There is an {XINPUT_NAME} that is not ours, and a backup ({XINPUT_BACKUP}) already exists. Move one of them out of the game folder by hand, then try again."));
        }
        fs::rename(&xi, &xb).map_err(|e| format!("Could not back up the existing {XINPUT_NAME}: {e}"))?;
        log.push(format!("Backed up the existing {XINPUT_NAME} to {XINPUT_BACKUP}."));
    }
    fs::write(&xi, XINPUT).map_err(|e| format!("Could not write {XINPUT_NAME}: {e} (is the game running?)"))?;
    if sha256_file(&xi).map_err(|e| e.to_string())? != xinput_sha() {
        return Err(format!("{XINPUT_NAME} did not verify after writing. Antivirus may have changed or removed it."));
    }
    let jo = g.dir.join("JointOps");
    fs::create_dir_all(&jo).map_err(|e| e.to_string())?;
    fs::write(jo.join("probe-plan.ini"), PROBE_PLAN).map_err(|e| e.to_string())?;
    let ini = jo.join("jointops.ini");
    match fs::read_to_string(&ini) {
        Err(_) => fs::write(&ini, ini_default()).map_err(|e| e.to_string())?,
        Ok(t) if t.lines().any(|l| l.trim() == "sha256=") => {
            fs::write(&ini, t.replace("\nsha256=\n", &format!("\nsha256={PINNED_GAME_SHA}\n"))).map_err(|e| e.to_string())?;
            log.push("Pinned the game build in jointops.ini.".into());
        }
        Ok(_) => {}
    }
    fs::write(
        jo.join(MARKER_NAME),
        format!(
            "installed_by=JO_Workbench {PROBE} (app {WORKBENCH_VERSION})\nloader_version={m_ver}\nloader_sha256={}\nxinput_sha256={}\ninstalled_at={}\n",
            m_sha,
            xinput_sha(),
            humantime::format_rfc3339_seconds(std::time::SystemTime::now())
        ),
    )
    .map_err(|e| e.to_string())?;
    let partner = load_partner();
    if !partner.is_empty() {
        set_partner(g, &partner)?;
        log.push(format!("Handshake partner set: {}.", mask_steam_id(&partner)));
    }
    if keep {
        log.push(format!("Kept loader {m_ver}, reinstalled the controller counter, and verified it."));
    } else {
        log.push(format!("Installed loader {LOADER_VERSION} (sha256 {}…) and the controller counter, and verified both.", &loader_sha()[..12]));
    }
    Ok(log)
}

pub fn remove(g: &GameInstall, delete_logs: bool) -> Result<Vec<String>, String> {
    let mut log = Vec::new();
    let dll = g.dir.join("dinput8.dll");
    let backup = g.dir.join(BACKUP_NAME);
    match status(g).loader {
        LoaderState::Current | LoaderState::OlderJo(_) => {
            fs::remove_file(&dll).map_err(|e| format!("Could not delete dinput8.dll: {e} (is the game running?)"))?;
            log.push("Removed the Joint Operations loader.".into());
        }
        LoaderState::Foreign => log.push("The dinput8.dll in the game folder is not ours; left it alone.".into()),
        LoaderState::NotInstalled => log.push("No loader was installed.".into()),
    }
    if backup.is_file() && !dll.exists() {
        fs::rename(&backup, &dll).map_err(|e| format!("Could not restore the backup: {e}"))?;
        log.push("Restored your original dinput8.dll.".into());
    }
    let xi = g.dir.join(XINPUT_NAME);
    let xb = g.dir.join(XINPUT_BACKUP);
    match status(g).xinput {
        LoaderState::Current | LoaderState::OlderJo(_) => {
            fs::remove_file(&xi).map_err(|e| format!("Could not delete {XINPUT_NAME}: {e} (is the game running?)"))?;
            log.push("Removed the controller counter.".into());
        }
        LoaderState::Foreign => log.push(format!("The {XINPUT_NAME} in the game folder is not ours; left it alone.")),
        LoaderState::NotInstalled => {}
    }
    if xb.is_file() && !xi.exists() {
        fs::rename(&xb, &xi).map_err(|e| format!("Could not restore the {XINPUT_NAME} backup: {e}"))?;
        log.push(format!("Restored your original {XINPUT_NAME}."));
    }
    let jo = g.dir.join("JointOps");
    if delete_logs {
        if jo.is_dir() {
            fs::remove_dir_all(&jo).map_err(|e| e.to_string())?;
            log.push("Deleted the JointOps folder and its logs.".into());
        }
    } else if jo.is_dir() {
        let _ = fs::remove_file(jo.join(MARKER_NAME));
        // Crash dumps hold game memory: they go even when the logs stay
        let mut dumps = 0;
        if let Ok(rd) = fs::read_dir(&jo) {
            for e in rd.flatten() {
                if e.path().extension().is_some_and(|x| x == "dmp") && fs::remove_file(e.path()).is_ok() {
                    dumps += 1;
                }
            }
        }
        for f in [LINK_STATUS, LINK_STOP, "probe-plan.ini"] {
            let _ = fs::remove_file(jo.join(f));
        }
        log.push(if dumps > 0 { format!("Kept the JointOps folder with its logs; deleted {dumps} crash dump(s).") } else { "Kept the JointOps folder with its logs.".into() });
    }
    Ok(log)
}

// ---------- is the game running? ----------

/// True when The Phantom Pain (mgsvtpp.exe) is running, natively or under Proton/Wine.
pub fn game_running() -> bool {
    #[cfg(windows)]
    unsafe {
        use windows_sys::Win32::Foundation::{CloseHandle, INVALID_HANDLE_VALUE};
        use windows_sys::Win32::System::Diagnostics::ToolHelp::*;
        let snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
        if snap == INVALID_HANDLE_VALUE {
            return false;
        }
        let mut e: PROCESSENTRY32W = std::mem::zeroed();
        e.dwSize = std::mem::size_of::<PROCESSENTRY32W>() as u32;
        let mut found = false;
        let mut ok = Process32FirstW(snap, &mut e);
        while ok != 0 {
            let len = e.szExeFile.iter().position(|&c| c == 0).unwrap_or(e.szExeFile.len());
            if String::from_utf16_lossy(&e.szExeFile[..len]).eq_ignore_ascii_case("mgsvtpp.exe") {
                found = true;
                break;
            }
            ok = Process32NextW(snap, &mut e);
        }
        CloseHandle(snap);
        found
    }
    #[cfg(not(windows))]
    {
        let Ok(rd) = fs::read_dir("/proc") else { return false };
        rd.flatten().any(|e| {
            fs::read(e.path().join("cmdline"))
                .map(|b| String::from_utf8_lossy(&b).to_ascii_lowercase().contains("mgsvtpp.exe"))
                .unwrap_or(false)
        })
    }
}

// ---------- launch ----------

pub fn launch() -> Result<(), String> {
    open::that(format!("steam://rungameid/{APP_ID}")).map_err(|e| format!("Could not ask Steam to start the game: {e}"))
}

// ---------- one-click update (Probe 5-0C) ----------

/// Release assets the updater may download: only from this repository's own releases.
pub const RELEASE_DOWNLOADS: &str = "https://github.com/Hound-Protocol/Joint-Operations/releases/download/";

/// The program file inside each release (published next to the zips since Probe 5-0C).
pub fn update_asset_name() -> &'static str {
    if cfg!(windows) {
        "JO_Workbench.exe"
    } else if std::env::var_os("APPIMAGE").is_some() {
        "JO_Workbench-x86_64.AppImage"
    } else {
        "jo-workbench"
    }
}

/// The file to replace on update: the AppImage itself when running as one (the program inside it is read-only).
pub fn program_file() -> Result<PathBuf, String> {
    if let Some(a) = std::env::var_os("APPIMAGE") {
        return Ok(PathBuf::from(a));
    }
    std::env::current_exe().map_err(|e| e.to_string())
}

/// Windows lets an unpacked zip be run straight from the compressed folder view: the program then sits in a
/// temporary folder and its settings and updates are lost.
pub fn running_from_zip() -> bool {
    cfg!(windows)
        && std::env::current_exe()
            .map(|p| {
                let s = p.to_string_lossy().to_lowercase();
                s.contains("\\appdata\\local\\temp\\") && (s.contains(".zip") || s.contains("temp1_") || s.contains("rar$"))
            })
            .unwrap_or(false)
}

/// Plain words for "not allowed to write here", with what to do about it.
pub fn explain_io(e: &str) -> String {
    let l = e.to_lowercase();
    if l.contains("denied") || l.contains("os error 5)") || l.contains("os error 13)") || l.contains("permission") {
        format!("{e}. The game folder is not writable for the Workbench: run it once as administrator (right-click > Run as administrator), or move the game to a Steam library outside Program Files.")
    } else {
        e.to_string()
    }
}

/// Bytes done and total of a running download, for the progress bar (total 0 while unknown)
#[derive(Default)]
pub struct Progress {
    pub done: std::sync::atomic::AtomicU64,
    pub total: std::sync::atomic::AtomicU64,
}
fn http_get_progress(url: &str, limit: u64, pr: &Progress) -> Result<Vec<u8>, String> {
    use std::sync::atomic::Ordering::Relaxed;
    let r = ureq::get(url)
        .set("User-Agent", concat!("JO_Workbench/", env!("CARGO_PKG_VERSION")))
        .timeout(std::time::Duration::from_secs(300))
        .call()
        .map_err(|e| format!("download failed: {e}"))?;
    pr.total.store(r.header("Content-Length").and_then(|v| v.parse().ok()).unwrap_or(0), Relaxed);
    pr.done.store(0, Relaxed);
    let mut rd = r.into_reader().take(limit);
    let (mut out, mut buf) = (Vec::new(), vec![0u8; 64 << 10]);
    loop {
        let n = std::io::Read::read(&mut rd, &mut buf).map_err(|e| format!("download failed: {e}"))?;
        if n == 0 {
            break;
        }
        out.extend_from_slice(&buf[..n]);
        pr.done.store(out.len() as u64, Relaxed);
    }
    Ok(out)
}

fn http_get(url: &str, limit: u64) -> Result<Vec<u8>, String> {
    let r = ureq::get(url)
        .set("User-Agent", concat!("JO_Workbench/", env!("CARGO_PKG_VERSION")))
        .timeout(std::time::Duration::from_secs(120))
        .call()
        .map_err(|e| format!("download failed: {e}"))?;
    let mut buf = Vec::new();
    std::io::Read::read_to_end(&mut r.into_reader().take(limit), &mut buf).map_err(|e| format!("download failed: {e}"))?;
    Ok(buf)
}

/// Finds the program and checksum files of release `probe-<probe>` in the GitHub API's answer.
pub fn update_urls(release_json: &str, asset: &str) -> Result<(String, String), String> {
    let v: serde_json::Value = serde_json::from_str(release_json).map_err(|_| "unreadable release information")?;
    let find = |name: &str| -> Option<String> {
        v["assets"].as_array()?.iter().find(|a| a["name"].as_str() == Some(name))?["browser_download_url"].as_str().map(String::from)
    };
    let prog = find(asset).ok_or("this release has no one-click update file: use GET IT instead")?;
    let sums = find("SHA256SUMS.txt").ok_or("this release has no checksum file")?;
    for u in [&prog, &sums] {
        if !u.starts_with(RELEASE_DOWNLOADS) {
            return Err("the download is not from the project's own releases: refused".into());
        }
    }
    Ok((prog, sums))
}

/// The expected SHA-256 of `asset` in a SHA256SUMS.txt ("<hash>  [dir/]name" lines).
pub fn expected_sum(sums: &str, asset: &str) -> Option<String> {
    sums.lines().find_map(|l| {
        let (h, name) = l.split_once(char::is_whitespace)?;
        let name = name.trim().trim_start_matches('*');
        (name == asset || name.ends_with(&format!("/{asset}"))).then(|| h.trim().to_lowercase()).filter(|h| h.len() == 64)
    })
}

/// Downloads the Workbench of Probe `probe` and checks it against the release's checksums, reporting progress.
pub fn download_update_progress(tag: &str, pr: &Progress) -> Result<Vec<u8>, String> {
    let api = format!("https://api.github.com/repos/Hound-Protocol/Joint-Operations/releases/tags/{tag}");
    let json = String::from_utf8(http_get(&api, 2 << 20)?).map_err(|_| "unreadable release information")?;
    let asset = update_asset_name();
    let (prog, sums_url) = update_urls(&json, asset)?;
    let sums = String::from_utf8(http_get(&sums_url, 64 << 10)?).map_err(|_| "unreadable checksum file")?;
    let want = expected_sum(&sums, asset).ok_or("the checksum file does not list the program")?;
    let bytes = http_get_progress(&prog, 200 << 20, pr)?;
    if sha256_bytes(&bytes) != want {
        return Err("the download does not match the release's checksum: refused".into());
    }
    Ok(bytes)
}

// ---------- loader-only updates (from 6-0B): release loader-v<version> with dinput8.dll, xinput1_3.dll, SHA256SUMS ----------

/// The newest loader-only release newer than the loader this Workbench carries (and newer than the one installed).
pub fn newer_loader(installed: Option<&str>) -> Option<(String, String)> {
    let body = String::from_utf8(http_get(RELEASES_API, 4 << 20).ok()?).ok()?;
    newest_loader_from_json(&body, installed)
}
pub fn newest_loader_from_json(body: &str, installed: Option<&str>) -> Option<(String, String)> {
    let v: serde_json::Value = serde_json::from_str(body).ok()?;
    let base = [Some(LOADER_VERSION), installed].into_iter().flatten().filter_map(parse_version).max()?;
    v.as_array()?
        .iter()
        .filter(|r| !r["draft"].as_bool().unwrap_or(false))
        .filter_map(|r| {
            let tag = r["tag_name"].as_str()?;
            let ver = tag.strip_prefix("loader-v")?;
            let names: Vec<&str> = r["assets"].as_array()?.iter().filter_map(|a| a["name"].as_str()).collect();
            (parse_version(ver)? > base && ["dinput8.dll", XINPUT_NAME, "SHA256SUMS.txt"].iter().all(|n| names.contains(n))).then(|| (tag.to_string(), ver.to_string()))
        })
        .max_by_key(|(_, v)| parse_version(v))
}
/// Downloads a loader-only release's two files and checks them against its checksums. Returns (loader, stand-in).
pub fn download_loader(tag: &str, pr: &Progress) -> Result<(Vec<u8>, Vec<u8>), String> {
    let api = format!("https://api.github.com/repos/Hound-Protocol/Joint-Operations/releases/tags/{tag}");
    let json = String::from_utf8(http_get(&api, 2 << 20)?).map_err(|_| "unreadable release information")?;
    let (dll, sums_url) = update_urls(&json, "dinput8.dll")?;
    let (xi, _) = update_urls(&json, XINPUT_NAME)?;
    let sums = String::from_utf8(http_get(&sums_url, 64 << 10)?).map_err(|_| "unreadable checksum file")?;
    let a = http_get_progress(&dll, 16 << 20, pr)?;
    let b = http_get_progress(&xi, 16 << 20, pr)?;
    for (bytes, name) in [(&a, "dinput8.dll"), (&b, XINPUT_NAME)] {
        if Some(sha256_bytes(bytes)) != expected_sum(&sums, name) {
            return Err(format!("{name} does not match the release's checksum: refused"));
        }
    }
    Ok((a, b))
}
/// Installs a downloaded loader over ours (only over a Joint Operations loader, never over another mod's file)
pub fn install_loader_files(g: &GameInstall, version: &str, dll: &[u8], xi: &[u8]) -> Result<Vec<String>, String> {
    if game_running() {
        return Err("The game is running: quit it fully, then update the loader.".into());
    }
    let st = status(g);
    if matches!(st.loader, LoaderState::Foreign) || matches!(st.xinput, LoaderState::Foreign) {
        return Err("Another mod's file is in the game folder: press INSTALL first (it backs it up), then update the loader.".into());
    }
    fs::write(g.dir.join("dinput8.dll"), dll).map_err(|e| explain_io(&format!("Could not write dinput8.dll: {e}")))?;
    fs::write(g.dir.join(XINPUT_NAME), xi).map_err(|e| explain_io(&format!("Could not write {XINPUT_NAME}: {e}")))?;
    let jo = g.dir.join("JointOps");
    fs::create_dir_all(&jo).map_err(|e| e.to_string())?;
    fs::write(
        jo.join(MARKER_NAME),
        format!("installed_by=JO_Workbench {PROBE} (app {WORKBENCH_VERSION}), loader update\nloader_version={version}\nloader_sha256={}\nxinput_sha256={}\ninstalled_at={}\n",
            sha256_bytes(dll), sha256_bytes(xi), humantime::format_rfc3339_seconds(std::time::SystemTime::now())),
    )
    .map_err(|e| e.to_string())?;
    Ok(vec![format!("Loader {version} installed and verified against the release's checksums.")])
}
/// The loader version in use: the installed one when UPDATE LOADER put a newer one in place, else this kit's own
pub fn active_loader_version(g: Option<&GameInstall>) -> String {
    g.and_then(installed_loader_version)
        .filter(|v| parse_version(v) > parse_version(LOADER_VERSION) && matches!(g.map(|g| status(g).loader), Some(LoaderState::Current)))
        .unwrap_or_else(|| LOADER_VERSION.to_string())
}
/// The installed loader's version, from the marker the Workbench writes
pub fn installed_loader_version(g: &GameInstall) -> Option<String> {
    marker_value(g, "loader_version")
}

/// Puts the new program in place of the running one and returns its path. Windows lets a running program be renamed,
/// not overwritten: the old one becomes `<name>.old` and is deleted at the next start.
pub fn apply_update(exe: &Path, bytes: &[u8]) -> Result<PathBuf, String> {
    if game_running() {
        return Err("The game is running: quit it fully, then update.".into());
    }
    replace_program(exe, bytes)
}

fn replace_program(exe: &Path, bytes: &[u8]) -> Result<PathBuf, String> {
    let dir = exe.parent().ok_or("unknown program folder")?;
    let new = dir.join(format!(".{}.new", exe.file_name().and_then(|n| n.to_str()).unwrap_or("jo-workbench")));
    fs::write(&new, bytes).map_err(|e| format!("Could not write the update next to the Workbench ({e}). Move the Workbench to a folder you own, or use GET IT."))?;
    #[cfg(unix)]
    {
        use std::os::unix::fs::PermissionsExt;
        fs::set_permissions(&new, fs::Permissions::from_mode(0o755)).map_err(|e| e.to_string())?;
    }
    if cfg!(windows) {
        let old = exe.with_extension("old");
        let _ = fs::remove_file(&old);
        fs::rename(exe, &old).map_err(|e| format!("Could not move the old Workbench aside: {e}"))?;
        if let Err(e) = fs::rename(&new, exe) {
            let _ = fs::rename(&old, exe); // put it back
            return Err(format!("Could not put the new Workbench in place: {e}"));
        }
    } else {
        fs::rename(&new, exe).map_err(|e| format!("Could not put the new Workbench in place: {e}"))?;
    }
    Ok(exe.to_path_buf())
}

/// Deletes what an earlier update left behind (Windows: `<name>.old`).
pub fn cleanup_after_update() {
    if let Ok(exe) = std::env::current_exe() {
        let _ = fs::remove_file(exe.with_extension("old"));
    }
}

// ---------- link light (Probe 5-0B): the connection test before the game, and F9 in the game ----------

pub const LINK_STATUS: &str = "link-status.txt";
pub const LINK_STOP: &str = "link-stop";

/// What the light shows, read from JointOps\link-status.txt (written by the loader in the game, or by the
/// Workbench's connection test). Every field is already masked by its writer.
#[derive(Clone, Debug, Default, PartialEq)]
pub struct LinkStatus {
    pub source: String,
    pub state: String,
    pub updated: String,
    pub me: String,
    pub partner: String,
    pub ping: i32,
    pub rtt: i32,
    pub relayed: bool,
    pub pop: String,
    pub attempt: i32,
    pub hellos: i32,
    pub echoes: i32,
    pub reason: String,
    pub partner_version: String,
    pub loss: f32,
    pub jitter: f32,
    pub quality_received: i32,
    /// Seconds since the file was last written
    pub age: u64,
}

impl LinkStatus {
    pub fn running(&self) -> bool {
        matches!(self.state.as_str(), "relay" | "searching" | "connected" | "failed")
    }
}

pub fn parse_link_status(t: &str) -> LinkStatus {
    let mut s = LinkStatus::default();
    for line in t.lines() {
        let Some((k, v)) = line.split_once('=') else { continue };
        let v = v.trim().to_string();
        match k.trim() {
            "source" => s.source = v,
            "state" => s.state = v,
            "updated" => s.updated = v,
            "me" => s.me = v,
            "partner" => s.partner = v,
            "ping" => s.ping = v.parse().unwrap_or(-1),
            "rtt" => s.rtt = v.parse().unwrap_or(-1),
            "relayed" => s.relayed = v == "1",
            "pop" => s.pop = v,
            "attempt" => s.attempt = v.parse().unwrap_or(0),
            "hellos" => s.hellos = v.parse().unwrap_or(0),
            "echoes" => s.echoes = v.parse().unwrap_or(0),
            "reason" => s.reason = v,
            "partner_version" => s.partner_version = v,
            "loss" => s.loss = v.parse().unwrap_or(-1.0),
            "jitter" => s.jitter = v.parse().unwrap_or(0.0),
            "quality_received" => s.quality_received = v.parse().unwrap_or(0),
            _ => {}
        }
    }
    s
}

/// One line for Discord: the link result as the light shows it (Steam IDs stay masked)
pub fn link_result_line(l: &LinkStatus, kit: &str) -> String {
    let route = if l.relayed { format!("relayed ({})", l.pop) } else { "direct".into() };
    let head = match l.state.as_str() {
        "done-ok" => "LINK CONFIRMED",
        "connected" => "LINKED",
        "done-fail" => "LINK FAILED",
        "searching" | "relay" | "failed" => "SEARCHING",
        _ => "NO RESULT",
    };
    let mut s = format!("{head} · {}", if l.source == "workbench" { "before the game" } else { "in game" });
    if l.ping > 0 {
        s += &format!(" · {} ms", l.ping);
    }
    if l.quality_received > 0 {
        s += &format!(" · {:.1}% lost · jitter {:.0} ms", l.loss.max(0.0), l.jitter);
    }
    if l.state == "done-ok" || l.state == "connected" {
        s += &format!(" · {route}");
    } else if !l.reason.is_empty() {
        s += &format!(" · {}", l.reason);
    }
    s += &format!(" · kits {kit}/{}", if l.partner_version.is_empty() { "?" } else { &l.partner_version });
    s
}

pub fn link_status(g: &GameInstall) -> Option<LinkStatus> {
    let p = g.dir.join("JointOps").join(LINK_STATUS);
    let t = fs::read_to_string(&p).ok()?;
    let mut s = parse_link_status(&t);
    s.age = fs::metadata(&p).ok()?.modified().ok()?.elapsed().map(|d| d.as_secs()).unwrap_or(0);
    // A running state that has not been refreshed for 15 s belongs to a test that was cut off (game closed, crash)
    if s.running() && s.age > 15 {
        s.state = "stale".into();
    }
    Some(s)
}

/// Starts the connection test: writes jo-linktest.exe to the temporary folder and runs it with the game folder and
/// the partner's ID. Refused while the game runs (Steam would see MGSV twice).
#[cfg(windows)]
pub fn start_link_test(g: &GameInstall, partner: &str) -> Result<std::process::Child, String> {
    use std::os::windows::process::CommandExt;
    if game_running() {
        return Err("The game is running: use F9 in the game instead, or quit it to test from here.".into());
    }
    let id = clean_steam_id(partner).ok_or("Set your partner's Steam ID first.")?;
    let exe = std::env::temp_dir().join("jo-linktest.exe");
    if sha256_file(&exe).ok().as_deref() != Some(sha256_bytes(LINKTEST).as_str()) {
        fs::write(&exe, LINKTEST).map_err(|e| format!("Could not prepare the connection test: {e}"))?;
    }
    let jo = g.dir.join("JointOps");
    let _ = fs::create_dir_all(&jo);
    let _ = fs::remove_file(jo.join(LINK_STOP));
    let _ = fs::remove_file(jo.join(LINK_STATUS));
    const CREATE_NO_WINDOW: u32 = 0x0800_0000;
    std::process::Command::new(&exe)
        .arg(&g.dir)
        .arg(&id)
        .creation_flags(CREATE_NO_WINDOW)
        .spawn()
        .map_err(|e| format!("Could not start the connection test: {e}"))
}

/// The Proton MGSV runs with: Steam's per-game choice (config.vdf CompatToolMapping), else Proton Experimental, else the
/// newest Proton found. Returns the folder that holds the `proton` script.
#[cfg(not(windows))]
pub fn find_proton(g: &GameInstall) -> Option<PathBuf> {
    let roots: Vec<PathBuf> = g.steam_root.iter().cloned().chain(steam_roots()).collect();
    let mut wanted = String::new();
    for r in &roots {
        if let Ok(t) = fs::read_to_string(r.join("config").join("config.vdf")) {
            let v = parse_vdf(&t);
            let map = ["InstallConfigStore", "Software", "Valve", "Steam", "CompatToolMapping"].iter().try_fold(&v, |a, k| a.get(k));
            if let Some(m) = map {
                let pick = m.get(APP_ID).or_else(|| m.get("0")).and_then(|e| e.get("name")).and_then(|n| n.str()).unwrap_or("");
                if !pick.is_empty() {
                    wanted = pick.to_string();
                    break;
                }
            }
        }
    }
    let mut cands: Vec<(String, PathBuf)> = Vec::new();
    for r in &roots {
        for dir in [r.join("compatibilitytools.d")] {
            if let Ok(rd) = fs::read_dir(&dir) {
                cands.extend(rd.flatten().map(|e| (e.file_name().to_string_lossy().to_string(), e.path())));
            }
        }
        for lib in libraries(r) {
            if let Ok(rd) = fs::read_dir(lib.join("steamapps").join("common")) {
                cands.extend(rd.flatten().filter(|e| e.file_name().to_string_lossy().starts_with("Proton")).map(|e| (e.file_name().to_string_lossy().to_string(), e.path())));
            }
        }
    }
    cands.retain(|(_, p)| p.join("proton").is_file());
    let norm = |s: &str| s.to_lowercase().replace([' ', '-', '_', '.', '(', ')'], "");
    let w = norm(&wanted);
    if !w.is_empty() {
        if let Some((_, p)) = cands.iter().find(|(n, _)| norm(n) == w || (w == "protonexperimental" && norm(n).starts_with("protonexperimental"))) {
            return Some(p.clone());
        }
        if let Some(num) = wanted.strip_prefix("proton_") {
            if let Some((_, p)) = cands.iter().find(|(n, _)| n.starts_with(&format!("Proton {num}"))) {
                return Some(p.clone());
            }
        }
    }
    if let Some((_, p)) = cands.iter().find(|(n, _)| n == "Proton - Experimental") {
        return Some(p.clone());
    }
    cands.sort_by(|a, b| a.0.cmp(&b.0));
    cands.last().map(|(_, p)| p.clone())
}

/// Linux: the connection test runs through the game's own Proton, the way Steam starts MGSV, so Proton's Steam bridge
/// signs in exactly as in the game.
#[cfg(not(windows))]
pub fn start_link_test(g: &GameInstall, partner: &str) -> Result<std::process::Child, String> {
    if game_running() {
        return Err("The game is running: the test runs in it by itself (or press F9). Quit it to test from here.".into());
    }
    let id = clean_steam_id(partner).ok_or("Set your partner's Steam ID first.")?;
    let proton = find_proton(g).ok_or("Proton for MGSV was not found. Start the game once through Steam, then try again.")?;
    let lib = g.library.clone().ok_or("The game's Steam library was not found.")?;
    let compat = lib.join("steamapps").join("compatdata").join(APP_ID);
    if !compat.is_dir() {
        return Err("The game's Proton prefix is missing. Start the game once through Steam, then try again.".into());
    }
    let root = g.steam_root.clone().or_else(|| steam_roots().into_iter().next()).ok_or("Steam was not found.")?;
    let exe = std::env::temp_dir().join("jo-linktest.exe");
    if sha256_file(&exe).ok().as_deref() != Some(sha256_bytes(LINKTEST).as_str()) {
        fs::write(&exe, LINKTEST).map_err(|e| format!("Could not prepare the connection test: {e}"))?;
    }
    let jo = g.dir.join("JointOps");
    let _ = fs::create_dir_all(&jo);
    let _ = fs::remove_file(jo.join(LINK_STOP));
    let _ = fs::remove_file(jo.join(LINK_STATUS));
    // Proton shows the whole Linux file system as drive Z:
    let win = format!("Z:{}", g.dir.to_string_lossy().replace('/', "\\"));
    let log = fs::File::create(jo.join("linktest-proton.log")).map_err(|e| e.to_string())?;
    std::process::Command::new(proton.join("proton"))
        .arg("run")
        .arg(&exe)
        .arg(win)
        .arg(&id)
        .env("STEAM_COMPAT_DATA_PATH", &compat)
        .env("STEAM_COMPAT_CLIENT_INSTALL_PATH", &root)
        .env("SteamAppId", APP_ID)
        .env("SteamGameId", APP_ID)
        .env("WINEDEBUG", "-all")
        .stdout(log.try_clone().map_err(|e| e.to_string())?)
        .stderr(log)
        .spawn()
        .map_err(|e| format!("Could not start the connection test through Proton ({}): {e}", proton.display()))
}

/// Linux: puts the Workbench in the desktop's app menu, with its icon (the AppImage when running as one).
#[cfg(not(windows))]
pub fn add_to_app_menu() -> Result<String, String> {
    let exe = program_file()?;
    let data = dirs::data_dir().ok_or("no data folder")?;
    let icon_dir = data.join("icons").join("hicolor").join("256x256").join("apps");
    fs::create_dir_all(&icon_dir).map_err(|e| e.to_string())?;
    fs::write(icon_dir.join("jo-workbench.png"), APP_ICON_256).map_err(|e| e.to_string())?;
    let apps = data.join("applications");
    fs::create_dir_all(&apps).map_err(|e| e.to_string())?;
    let desktop = format!(
        "[Desktop Entry]\nType=Application\nName=JO Workbench\nComment=MGSV: Joint Operations test kit\nExec=\"{}\"\nIcon=jo-workbench\nTerminal=false\nCategories=Game;Utility;\nStartupWMClass=jo-workbench\n",
        exe.display()
    );
    fs::write(apps.join("jo-workbench.desktop"), desktop).map_err(|e| e.to_string())?;
    Ok("Added JO Workbench to your app menu, with its icon.".into())
}

#[cfg(not(windows))]
pub fn in_app_menu() -> bool {
    dirs::data_dir().is_some_and(|d| d.join("applications").join("jo-workbench.desktop").is_file())
}

#[cfg(not(windows))]
pub const APP_ICON_256: &[u8] = include_bytes!("../assets/icon-256.png");

/// Asks a running connection test to finish (it writes its result and signs out of Steam).
pub fn stop_link_test(g: &GameInstall) {
    let _ = fs::write(g.dir.join("JointOps").join(LINK_STOP), b"stop");
}

// ---------- Steam IDs for the handshake (Probe 5) ----------

/// A 17-digit SteamID64 (7656119…), cleaned of spaces; None if it isn't one.
pub fn clean_steam_id(s: &str) -> Option<String> {
    let d: String = s.chars().filter(|c| !c.is_whitespace()).collect();
    (d.len() == 17 && d.starts_with("765611") && d.chars().all(|c| c.is_ascii_digit())).then_some(d)
}

/// The Steam account most recently signed in on this PC, read (never written) from Steam's loginusers.vdf.
pub fn own_steam_id(roots: &[PathBuf]) -> Option<String> {
    for r in roots {
        let Ok(t) = fs::read_to_string(r.join("config").join("loginusers.vdf")) else { continue };
        let v = parse_vdf(&t);
        let users = v.get("users")?;
        let mut first = None;
        for (id, u) in users.entries() {
            if clean_steam_id(id).is_none() {
                continue;
            }
            if u.get("MostRecent").and_then(|x| x.str()) == Some("1") {
                return Some(id.clone());
            }
            first.get_or_insert(id.clone());
        }
        if first.is_some() {
            return first;
        }
    }
    None
}

/// The Steam account the Workbench sees as yours, with its name (several accounts on one PC confused testers).
pub fn own_account(roots: &[PathBuf]) -> Option<(String, String)> {
    let id = own_steam_id(roots)?;
    for r in roots {
        let Ok(t) = fs::read_to_string(r.join("config").join("loginusers.vdf")) else { continue };
        let v = parse_vdf(&t);
        if let Some(u) = v.get("users").and_then(|u| u.get(&id)) {
            let name = u.get("PersonaName").and_then(|x| x.str()).unwrap_or("").to_string();
            return Some((id, name));
        }
    }
    Some((id, String::new()))
}

/// Your Steam friends, read from Steam's own file on this PC (userdata/<account>/config/localconfig.vdf): name and
/// Steam ID, sorted by name. Nothing is sent anywhere; only the friend you pick is kept, as your partner.
pub fn steam_friends(roots: &[PathBuf], own_id: &str) -> Vec<(String, String)> {
    const BASE: u64 = 76561197960265728;
    let Ok(own) = own_id.parse::<u64>() else { return Vec::new() };
    let account = own.saturating_sub(BASE);
    let mut out = Vec::new();
    for r in roots {
        let Ok(t) = fs::read_to_string(r.join("userdata").join(account.to_string()).join("config").join("localconfig.vdf")) else { continue };
        let v = parse_vdf(&t);
        let Some(fr) = v.get("UserLocalConfigStore").and_then(|x| x.get("friends")).or_else(|| v.get("friends")) else { continue };
        for (k, f) in fr.entries() {
            let Ok(acc) = k.parse::<u64>() else { continue };
            if acc == 0 || acc == account {
                continue;
            }
            let Some(name) = f.get("name").and_then(|x| x.str()) else { continue };
            out.push((name.to_string(), (BASE + acc).to_string()));
        }
        if !out.is_empty() {
            break;
        }
    }
    out.sort_by_key(|(n, _)| n.to_lowercase());
    out.dedup_by(|a, b| a.1 == b.1);
    out
}

/// What the last game session's log says about the display, for the "switch to borderless" warning.
pub fn last_display_mode(g: &GameInstall) -> Option<String> {
    let t = fs::read_to_string(g.dir.join("JointOps").join("jointops.log")).ok()?;
    t.lines().rev().find_map(|l| l.split_once("  display: ").map(|(_, d)| d.to_string()))
}

/// When the loader last wrote its log (to tell whether a game session ran with it).
pub fn log_written(g: &GameInstall) -> Option<std::time::SystemTime> {
    fs::metadata(g.dir.join("JointOps").join("jointops.log")).ok()?.modified().ok()
}

pub fn mask_steam_id(id: &str) -> String {
    format!("7656...{}", &id[id.len().saturating_sub(4)..])
}

/// Writes [handshake] partner=<id> into JointOps\jointops.ini, keeping everything else.
/// Makes sure JointOps\\jointops.ini exists, pins the game build and carries the partner from the Workbench (test run
/// 10: a tester's ini had gone, so F9 in the game had no partner while the Workbench still showed one). Returns what
/// it repaired, if anything.
pub fn ensure_game_settings(g: &GameInstall, partner: &str) -> Result<Option<String>, String> {
    if !matches!(status(g).loader, LoaderState::Current) {
        return Ok(None);
    }
    let ini = g.dir.join("JointOps").join("jointops.ini");
    let before = fs::read_to_string(&ini).ok();
    let mut fixed = Vec::new();
    if before.is_none() {
        fs::create_dir_all(g.dir.join("JointOps")).map_err(|e| format!("Could not create the JointOps folder: {e}"))?;
        fs::write(&ini, ini_default()).map_err(|e| format!("Could not write JointOps\\jointops.ini: {e}"))?;
        fixed.push("restored JointOps\\jointops.ini (it was missing)");
    } else if before.as_deref().is_some_and(|t| t.lines().any(|l| l.trim() == "sha256=")) {
        let t = before.clone().unwrap_or_default();
        fs::write(&ini, t.replace("\nsha256=\n", &format!("\nsha256={PINNED_GAME_SHA}\n"))).map_err(|e| e.to_string())?;
        fixed.push("pinned the game build in jointops.ini");
    }
    // the probe plan (test run 14: a game folder without it)
    let plan = g.dir.join("JointOps").join("probe-plan.ini");
    if fs::read_to_string(&plan).ok().as_deref() != Some(PROBE_PLAN) {
        fs::write(&plan, PROBE_PLAN).map_err(|e| format!("Could not write JointOps\\probe-plan.ini: {e}"))?;
        fixed.push("wrote this probe's plan (probe-plan.ini)");
    }
    if let Some(id) = clean_steam_id(partner) {
        let has = fs::read_to_string(&ini).ok().is_some_and(|t| t.lines().any(|l| l.trim().eq_ignore_ascii_case(&format!("partner={id}"))));
        if !has {
            set_partner(g, &id)?;
            fixed.push("wrote your partner into the game folder");
        }
    }
    Ok((!fixed.is_empty()).then(|| fixed.join(", ")))
}

pub fn set_partner(g: &GameInstall, id: &str) -> Result<(), String> {
    let jo = g.dir.join("JointOps");
    fs::create_dir_all(&jo).map_err(|e| e.to_string())?;
    let ini = jo.join("jointops.ini");
    let t = fs::read_to_string(&ini).unwrap_or_else(|_| ini_default());
    let mut out = Vec::new();
    let (mut in_hs, mut done) = (false, false);
    for l in t.lines() {
        let s = l.trim();
        if s.starts_with('[') {
            if in_hs && !done {
                out.push(format!("partner={id}"));
                done = true;
            }
            in_hs = s.eq_ignore_ascii_case("[handshake]");
        } else if in_hs && s.to_ascii_lowercase().starts_with("partner=") {
            if !done {
                out.push(format!("partner={id}"));
                done = true;
            }
            continue;
        }
        out.push(l.to_string());
    }
    if in_hs && !done {
        out.push(format!("partner={id}"));
        done = true;
    }
    if !done {
        out.push(String::new());
        out.push("[handshake]".into());
        out.push(format!("partner={id}"));
    }
    fs::write(&ini, out.join("\n") + "\n").map_err(|e| e.to_string())
}

pub fn partner_file() -> Option<PathBuf> {
    Some(dirs::config_dir()?.join("jo-workbench").join("partner.txt"))
}
pub fn load_partner() -> String {
    partner_file().and_then(|p| fs::read_to_string(p).ok()).and_then(|s| clean_steam_id(&s)).unwrap_or_default()
}
pub fn save_partner(id: &str) {
    if let Some(p) = partner_file() {
        let _ = p.parent().map(fs::create_dir_all);
        let _ = fs::write(p, id);
    }
}

/// Replaces every SteamID64 in a report text with its masked form.
fn mask_steam_ids(s: &str) -> String {
    let b = s.as_bytes();
    let mut out = String::with_capacity(s.len());
    let mut i = 0;
    while i < b.len() {
        if i + 17 <= b.len() && b[i..i + 6] == *b"765611" && b[i..i + 17].iter().all(|c| c.is_ascii_digit())
            && (i == 0 || !b[i - 1].is_ascii_digit()) && (i + 17 == b.len() || !b[i + 17].is_ascii_digit())
        {
            out.push_str(&mask_steam_id(&s[i..i + 17]));
            i += 17;
        } else {
            let ch = s[i..].chars().next().unwrap();
            out.push(ch);
            i += ch.len_utf8();
        }
    }
    out
}

// ---------- tester name ----------

fn settings_file() -> Option<PathBuf> {
    Some(dirs::config_dir()?.join("jo-workbench").join("tester.txt"))
}

/// Letters, digits, '-' and '_' only, at most 24: safe in a file name on every system.
pub fn clean_name(s: &str) -> String {
    let n: String = s.trim().chars().map(|c| if c.is_ascii_alphanumeric() || c == '-' || c == '_' { c } else if c == ' ' { '_' } else { '\0' }).filter(|c| *c != '\0').take(24).collect();
    n.trim_matches('_').to_string()
}

pub fn load_tester() -> String {
    settings_file().and_then(|p| fs::read_to_string(p).ok()).map(|s| clean_name(&s)).unwrap_or_default()
}

/// The Workbench's sounds: on unless the tester muted them (a "sound-off" file next to the tester name).
/// Whether the tester has seen this probe's guide (shown once, before the first launch)
pub fn guide_seen() -> bool {
    settings_file().map(|p| p.with_file_name(format!("guide-{}", tier_slug())).exists()).unwrap_or(false)
}
pub fn set_guide_seen() {
    if let Some(p) = settings_file() {
        let _ = p.parent().map(fs::create_dir_all);
        let _ = fs::write(p.with_file_name(format!("guide-{}", tier_slug())), b"");
    }
}
/// The probe's guide: the notes' "How to test" list, plain text, for the card before launch
pub const PROBE_NOTES: &str = include_str!(concat!("../probes/", "7-0A", ".md"));
pub fn guide_steps() -> Vec<String> {
    let t = PROBE_NOTES;
    let Some(i) = t.find("**How to test**") else { return Vec::new() };
    let mut out: Vec<String> = Vec::new();
    for l in t[i..].lines().skip(1) {
        let l = l.trim();
        if l.is_empty() {
            break;
        }
        match l.split_once(". ").filter(|(n, _)| !n.is_empty() && n.chars().all(|c| c.is_ascii_digit())) {
            Some((_, rest)) => out.push(rest.replace("**", "")),
            None => {
                if let Some(last) = out.last_mut() {
                    last.push(' ');
                    last.push_str(&l.replace("**", ""));
                }
            }
        }
    }
    out
}

pub fn load_sound_on() -> bool {
    settings_file().map(|p| !p.with_file_name("sound-off").exists()).unwrap_or(true)
}

pub fn save_sound_on(on: bool) {
    if let Some(p) = settings_file() {
        let f = p.with_file_name("sound-off");
        if on {
            let _ = fs::remove_file(f);
        } else {
            let _ = p.parent().map(fs::create_dir_all);
            let _ = fs::write(f, b"");
        }
    }
}

pub fn save_tester(name: &str) {
    if let Some(p) = settings_file() {
        let _ = p.parent().map(fs::create_dir_all);
        let _ = fs::write(p, clean_name(name));
    }
}

// ---------- newer probe check ----------

/// "3-0B" or "probe-3-0b" → (3, 0, 'b'). Letter optional (sorts before 'a').
pub fn parse_probe(s: &str) -> Option<(u32, u32, char)> {
    let s = s.trim().to_ascii_lowercase();
    let s = s.strip_prefix("probe-").unwrap_or(&s);
    let (n, rest) = s.split_once('-')?;
    let digits: String = rest.chars().take_while(|c| c.is_ascii_digit()).collect();
    let letter = rest[digits.len()..].chars().next().unwrap_or('`');
    Some((n.parse().ok()?, digits.parse().ok()?, letter))
}

/// A published kit, as the update check sees it.
#[derive(Debug, Clone, PartialEq)]
pub struct Release {
    /// What testers read: "5-0C", or "5-0C · Workbench 0.8.1" for a fixed build of the same probe
    pub name: String,
    pub tag: String,
    pub url: String,
}

/// "x.y.z" → (x, y, z)
pub fn parse_version(v: &str) -> Option<(u32, u32, u32)> {
    let mut it = v.trim().trim_start_matches('v').split('.').map(|p| p.parse::<u32>().ok());
    Some((it.next()??, it.next()??, it.next().flatten().unwrap_or(0)))
}

/// Kit versioning: a probe's first build is tagged `probe-5-0c`; a later build of the same probe (fixes, no new test)
/// is tagged `probe-5-0c-v0.8.1` with its Workbench version. Kits sort by probe first, then by Workbench version
/// (a plain tag counts as version 0.0.0).
/// A tier name such as `Bronze 1` or the tag `bronze-1a` (ADR 0028): stage, version, then a hotfix letter.
/// Returns (version, hotfix rank) where rank 0 means no hotfix and `a` is 1.
pub fn parse_tier(s: &str) -> Option<(u32, u32)> {
    let t = s.trim().to_ascii_lowercase().replace(' ', "-");
    let rest = t.strip_prefix("bronze-")?;
    let digits: String = rest.chars().take_while(|c| c.is_ascii_digit()).collect();
    let letter = rest[digits.len()..].chars().next();
    let rank = match letter { None => 0, Some(c) if c.is_ascii_lowercase() => c as u32 - 'a' as u32 + 1, Some(_) => return None };
    Some((digits.parse().ok()?, rank))
}

/// Release tags for tiers: `bronze-1`, a hotfix `bronze-1a`, or a fixed build of a tier `bronze-1-v0.25.1`.
pub fn parse_tier_tag(tag: &str) -> Option<((u32, u32), (u32, u32, u32))> {
    let t = tag.trim().to_ascii_lowercase();
    if !t.starts_with("bronze-") { return None; }
    let (tier, ver) = match t.split_once("-v") {
        Some((p, v)) => (p.to_string(), parse_version(v)?),
        None => (t.to_string(), (0, 0, 0)),
    };
    Some((parse_tier(&tier)?, ver))
}

pub fn parse_release_tag(tag: &str) -> Option<((u32, u32, char), (u32, u32, u32))> {
    let t = tag.trim().to_ascii_lowercase();
    let t = t.strip_prefix("probe-")?;
    let (probe, ver) = match t.split_once("-v") {
        Some((p, v)) => (p.to_string(), parse_version(v)?),
        None => (t.to_string(), (0, 0, 0)),
    };
    Some((parse_probe(&probe)?, ver))
}

/// Asks GitHub (read only, nothing about the tester is sent) for the newest published kit, and returns it when it
/// is newer than this one. Off with JO_NO_UPDATE_CHECK=1.
pub fn newer_probe() -> Option<Release> {
    if std::env::var_os("JO_NO_UPDATE_CHECK").is_some() {
        return None;
    }
    if let Ok(name) = std::env::var("JO_TEST_NEWER") {
        return Some(Release { tag: format!("probe-{}", name.to_lowercase()), name, url: RELEASES_PAGE.into() }); // for screenshots and tests
    }
    let body = ureq::get(RELEASES_API)
        .set("User-Agent", concat!("JO_Workbench/", env!("CARGO_PKG_VERSION")))
        .set("Accept", "application/vnd.github+json")
        .timeout(std::time::Duration::from_secs(8))
        .call()
        .ok()?
        .into_string()
        .ok()?;
    newest_from_json(&body)
}

pub fn newest_from_json(body: &str) -> Option<Release> {
    let v: serde_json::Value = serde_json::from_str(body).ok()?;
    let mine = (parse_tier(PROBE)?, parse_version(env!("CARGO_PKG_VERSION"))?);
    v.as_array()?
        .iter()
        .filter(|r| !r["draft"].as_bool().unwrap_or(false))
        .filter_map(|r| {
            let tag = r["tag_name"].as_str()?;
            let key = parse_tier_tag(tag)?;
            let (n, rank) = key.0;
            let stage = if rank == 0 { format!("Bronze {n}") } else { format!("Bronze {n}-{}", (b'A' + rank as u8 - 1) as char) };
            let name = if key.1 == (0, 0, 0) { stage } else { format!("{stage} · Workbench {}.{}.{}", key.1 .0, key.1 .1, key.1 .2) };
            Some((key, Release { name, tag: tag.to_string(), url: r["html_url"].as_str().unwrap_or(RELEASES_PAGE).to_string() }))
        })
        .max_by_key(|x| x.0)
        .filter(|x| x.0 > mine)
        .map(|x| x.1)
}

// ---------- report ----------

pub fn proton_log() -> Option<PathBuf> {
    if cfg!(windows) {
        return None;
    }
    let p = dirs::home_dir()?.join(format!("steam-{APP_ID}.log"));
    p.is_file().then_some(p)
}

/// Replaces the home folder, the user name and Steam IDs with placeholders, so reports don't carry them.
fn scrub(s: &str) -> String {
    let mut out = mask_steam_ids(s);
    if let Some(h) = dirs::home_dir() {
        // The real path first: on Bazzite and other Fedora Atomic systems /home is a link to /var/home
        let mut homes = vec![h.to_string_lossy().to_string()];
        if let Ok(c) = fs::canonicalize(&h) {
            homes.insert(0, c.to_string_lossy().to_string());
        }
        for hs in homes {
            if hs.len() > 3 {
                out = out.replace(&hs, "~");
                out = out.replace(&hs.replace('\\', "/"), "~");
            }
        }
        if let Some(name) = h.file_name().map(|n| n.to_string_lossy().to_string()) {
            if name.len() >= 3 {
                for sep in ['\\', '/'] {
                    out = out.replace(&format!("{sep}{name}{sep}"), &format!("{sep}<user>{sep}"));
                }
            }
        }
    }
    out
}

const MAX_LOG: usize = 24 << 20;

fn tail_text(p: &Path) -> std::io::Result<String> {
    use std::io::{Seek, SeekFrom};
    let mut f = fs::File::open(p)?;
    let len = f.metadata()?.len() as usize;
    let start = len.saturating_sub(MAX_LOG);
    f.seek(SeekFrom::Start(start as u64))?; // never reads more than MAX_LOG, even from a multi-gigabyte Proton log
    let mut b = Vec::with_capacity(len - start);
    f.read_to_end(&mut b)?;
    let mut s = String::from_utf8_lossy(&b).to_string();
    if start > 0 {
        s = format!("[JO_Workbench: first {start} bytes cut, last {MAX_LOG} kept]\n{s}");
    }
    Ok(s)
}

pub fn summary(g: Option<&GameInstall>, tester: &str) -> String {
    let mut s = format!(
        "report format: {REPORT_FORMAT}\nbuild: {PROBE}\ntester: {}\nJO_Workbench {PROBE} (app {WORKBENCH_VERSION})\nloader embedded: {LOADER_VERSION} sha256 {}\nos: {} {}\ntime: {}\n",
        { let c = clean_name(tester); if c.is_empty() { "(not given)".to_string() } else { c } },
        loader_sha(),
        std::env::consts::OS,
        std::env::consts::ARCH,
        humantime::format_rfc3339_seconds(std::time::SystemTime::now())
    );
    if let Ok(t) = fs::read_to_string("/etc/os-release") {
        if let Some(l) = t.lines().find(|l| l.starts_with("PRETTY_NAME=")) {
            s += &format!("distro: {}\n", l.trim_start_matches("PRETTY_NAME=").trim_matches('"'));
        }
    }
    match g {
        None => s += "game: not found\n",
        Some(g) => {
            let st = status(g);
            s += &format!("game folder: {}\n", g.dir.display());
            let h = sha256_file(&g.dir.join("mgsvtpp.exe")).unwrap_or_else(|e| e.to_string());
            s += &format!("mgsvtpp.exe sha256: {h} ({})\n", if h == PINNED_GAME_SHA { "1.0.15.4, pinned" } else { "NOT the pinned 1.0.15.4" });
            if let Some(c) = last_session_check(g) {
                s += &format!("last game: {c}\n");
            }
            // Probe 6: where the exe loaded, this session and the one before (same address every start or not)
            let addr = |f: &str| fs::read_to_string(g.dir.join("JointOps").join(f)).ok().and_then(|t| {
                t.lines().find(|l| l.contains("probe6: load address ")).and_then(|l| l.split("probe6: load address ").nth(1)).and_then(|x| x.split(',').next()).map(str::to_string)
            });
            if let Some(a) = addr("jointops.log") {
                let prev = addr("jointops.previous.log");
                s += &format!("exe load address: {a}{}\n", match prev { Some(p) if p == a => " (same as the previous session)".to_string(), Some(p) => format!(" (previous session {p})"), None => String::new() });
            }
            if let Some(ended) = last_session_closed(g) {
                s += &format!("last game session ended cleanly: {ended}\n");
            }
            if let Some(ended) = session_closed(&g.dir.join("JointOps").join("jointops.previous.log")) {
                s += &format!("previous game session ended cleanly: {ended}\n");
            }
            s += &format!("loader: {:?}\nbackup present: {}\n", st.loader, st.backup_present);
            if let Some(p) = st.proton {
                s += &format!("proton prefix: {p}\n");
            }
            if let Some(l) = st.launch_option {
                s += &format!("launch option set: {l}\n");
            }
            s += &format!("logs: {}  dumps: {}\n", st.logs.len(), st.dumps.len());
            for d in &st.dumps {
                let m = fs::metadata(d).ok();
                let when = m.as_ref().and_then(|m| m.modified().ok()).map(|t| humantime::format_rfc3339_seconds(t).to_string()).unwrap_or_default();
                s += &format!("  dump {} ({} KB, written {when})\n", d.file_name().unwrap().to_string_lossy(), m.map(|m| m.len() / 1024).unwrap_or(0));
            }
        }
    }
    scrub(&s)
}

/// One line on the last game session, from the loader's log, shown before the report is made so the tester sees
/// what it will say: "link confirmed · 0.4% lost · 0 crashes · ended cleanly · 23 min". None when there is no log.
pub fn session_check(log: &str) -> Option<String> {
    let at = log.rfind("Joint Operations loader ")?; // its start line (other lines name the partner's loader)
    let t = &log[log[..at].rfind('\n').map_or(0, |n| n + 1)..]; // from the start of that line, with its time
    let stamp = |l: &str| l.get(..19).and_then(|d| humantime::parse_rfc3339(&format!("{}T{}Z", &d[..10], &d[11..])).ok());
    let mins = match (t.lines().next().and_then(stamp), t.lines().rev().find_map(stamp)) {
        (Some(a), Some(b)) => b.duration_since(a).map(|d| d.as_secs() / 60).unwrap_or(0),
        _ => 0,
    };
    let mut parts = Vec::new();
    match t.lines().rev().find(|l| l.contains("link: RESULT")) {
        Some(l) if l.contains("NOT CONNECTED") => parts.push("link NOT confirmed".to_string()),
        Some(_) => {
            parts.push("link confirmed".to_string());
            if let Some(q) = t.lines().rev().find(|l| l.contains("link: QUALITY ")) {
                if let Some(pct) = q.split(" (").nth(1).and_then(|x| x.split('%').next()) {
                    parts.push(format!("{pct}% lost"));
                }
            }
        }
        None if t.contains("link: started") => parts.push("link test did not finish".to_string()),
        None => parts.push("no link test".to_string()),
    }
    let lost = t.matches("link: LOST").count();
    if lost > 0 {
        parts.push(format!("link lost {lost}×"));
    }
    let crashes = t.matches("crash: UNHANDLED").count();
    parts.push(format!("{crashes} crash{}", if crashes == 1 { "" } else { "es" }));
    parts.push(if t.contains("game closing") { "ended cleanly".into() } else { "did NOT end cleanly".into() });
    parts.push(format!("{mins} min"));
    // Probe 6 highlights: the game rhythm, and saves
    let rates: Vec<f64> = t.lines().filter(|l| l.contains("rhythm (")).filter_map(|l| l.split(" read ").nth(1)?.split(' ').next()?.parse().ok()).collect();
    if !rates.is_empty() {
        let mut r = rates.clone();
        r.sort_by(|a, b| a.partial_cmp(b).unwrap());
        parts.push(format!("rhythm {:.0}/s", r[r.len() / 2]));
    }
    if let Some(l) = t.lines().rev().find(|l| l.contains("probe6: prove: done, ")) {
        if let Some(x) = l.split("done, ").nth(1).and_then(|x| x.split(" steps").next()) {
            parts.push(format!("routine {}", x.replace(" of ", "/")));
        }
    }
    if let Some(l) = t.lines().find(|l| l.contains("probe6: verdict position 1:")) {
        if let Some(x) = l.split(" passed ").nth(1).and_then(|x| x.split(':').next()) {
            parts.push(format!("position found {}", x.replace(" of ", "/")));
        }
    } else if t.contains("probe6: verdict position: no candidate") {
        parts.push("position not found".into());
    }
    // 6-2A: the writer watch (hits and places from "probe6: verdict writer: N hits in S s from K places")
    let watch = |kind: &str| -> Option<(u64, u64)> {
        let l = t.lines().find(|l| l.contains(&format!("probe6: verdict {kind}: ")) && l.contains(" hits in "))?;
        let hits = l.split(&format!("verdict {kind}: ")).nth(1)?.split(' ').next()?.parse().ok()?;
        let places = l.split(" from ").nth(1)?.split(' ').next()?.parse().ok()?;
        Some((hits, places))
    };
    if t.contains("processor watch was not taken") {
        parts.push("watch not taken".into());
    } else if let Some((h, p)) = watch("writer") {
        let mut w = if h > 0 { format!("writer found ({p} place{})", if p == 1 { "" } else { "s" }) } else { "writer not seen".to_string() };
        if let Some((rh, rp)) = watch("reader") {
            w.push_str(&if rh > 0 { format!(", {rp} reader{}", if rp == 1 { "" } else { "s" }) } else { ", no readers".to_string() });
        }
        parts.push(w);
    }
    // 6-2B: the game's position code, and whether both PCs used the same field
    if let Some(l) = t.lines().find(|l| l.contains("probe6: verdict code watch (")) {
        let runs: u64 = l.split("): ").nth(1).and_then(|x| x.split(' ').next()).and_then(|x| x.parse().ok()).unwrap_or(0);
        parts.push(if runs > 0 { format!("position code runs ({runs})") } else { "position code not seen".to_string() });
    }
    if let Some(l) = t.lines().rev().find(|l| l.contains("probe6: partner field:")) {
        parts.push(if l.contains("the same field") { "same field as partner".into() } else { "different field from partner".into() });
    }
    // 6-2C: the player object, the facing check, chat
    if t.contains("probe6: verdict player object:") {
        parts.push(if t.lines().any(|l| l.contains("probe6: verdict player object:") && (l.contains(" points at it ") || l.contains("taken from the fixed pointer"))) { "player object found".into() } else { "player object not found".to_string() });
    }
    if let Some(l) = t.lines().rev().find(|l| l.contains("probe6: verdict facing (player object")) {
        parts.push(if l.contains("it follows Snake") { "facing follows Snake".into() } else { "facing not confirmed".to_string() });
    }
    if t.lines().any(|l| l.contains("probe6: verdict pointer: ") && (l.contains(" holds the player object") || l.contains(" is the player object"))) {
        parts.push("fixed pointer found".into());
    }
    // 6-2E: the object scan: camera or Snake?
    if let Some(l) = t.lines().rev().find(|l| l.contains("probe6: scan: verdict: the position at")) {
        parts.push(if l.contains("follows the CAMERA") { "position follows the camera".into() } else if l.contains("follows Snake") { "position follows Snake's body".into() } else { "position not judged".to_string() });
    }
    if t.lines().any(|l| l.contains("probe6: scan: camera check:") && !l.contains("too few")) {
        parts.push("camera check done".into());
    }
    if t.lines().any(|l| l.contains("marker: test marker dropped")) {
        parts.push("test marker used".into());
    }
    if t.lines().any(|l| l.contains("marker: partner at")) {
        parts.push("partner marker shown".into());
    }
    if t.lines().any(|l| l.contains("probe6: scan: verdict: Snake's body position at") && l.contains("confirmed")) {
        parts.push("body position confirmed".into());
    }
    if t.lines().any(|l| l.contains("probe6: scan: verdict: Snake's body position taken")) {
        parts.push("body position taken for the link".into());
    }
    if t.lines().any(|l| l.contains("probe6: scan: Snake's body candidate")) {
        parts.push("body position candidates found".into());
    }
    // 6-2D: the object taken from the fixed pointer, the three paces, how the chat opened
    if t.contains("probe6: verdict player object: taken from the fixed pointer") {
        parts.push("player object from the fixed pointer".into());
    }
    if t.contains("probe6: verdict movement state (three paces): ") && t.lines().any(|l| l.contains("(three paces):") && l.contains(" jogging, ")) {
        parts.push("three paces told apart".into());
    }
    if let Some(l) = t.lines().rev().find(|l| l.contains("chat: sent ")) {
        let n = |k: &str| -> u64 { l.split(k).nth(1).and_then(|x| x.trim_start().split(|c: char| !c.is_ascii_digit()).next()).and_then(|x| x.parse().ok()).unwrap_or(0) };
        let before = |k: &str| -> u64 { l.split(k).next().and_then(|x| x.trim_end().rsplit(' ').next()).and_then(|x| x.parse().ok()).unwrap_or(0) };
        let (blanked, typed) = (before(" raw inputs blanked"), before(" keys typed by polling"));
        if blanked > 0 { parts.push(format!("input blocked {blanked} times")); }
        if typed > 0 { parts.push(format!("{typed} keys typed by polling")); }
        let polled = n("times,");
        parts.push(if polled > 0 { format!("chat {} sent, {} received ({} opened by polling)", n("sent"), n("received"), polled) } else { format!("chat {} sent, {} received", n("sent"), n("received")) });
    }
    if t.lines().any(|l| l.contains("link: QUALITY cut short")) {
        parts.push("a link test was cut short".into());
    }
    if t.contains("probe6: verdict same spot:") {
        parts.push("same spot confirmed".into());
    }
    let saves = t.lines().filter(|l| l.contains("  SAVE ")).count();
    if saves > 0 {
        parts.push(format!("{saves} save{}", if saves == 1 { "" } else { "s" }));
    }
    Some(parts.join(" · "))
}

pub fn last_session_check(g: &GameInstall) -> Option<String> {
    session_check(&tail_text(&g.dir.join("JointOps").join("jointops.log")).ok()?)
}

/// Whether the loader's log ends with its "game closing" line. None when there is no log.
pub fn last_session_closed(g: &GameInstall) -> Option<bool> {
    session_closed(&g.dir.join("JointOps").join("jointops.log"))
}

fn session_closed(log: &Path) -> Option<bool> {
    let t = fs::read_to_string(log).ok()?;
    let last_start = t.rfind("Joint Operations loader ")?;
    Some(t[last_start..].contains("game closing"))
}

pub fn report_dir() -> PathBuf {
    dirs::desktop_dir().filter(|d| d.is_dir()).or_else(dirs::home_dir).unwrap_or_else(|| PathBuf::from("."))
}

/// JO-Report_bronze-1_<tester>_2026-12-03_2220Z.zip (time in UTC)
pub fn report_name(tester: &str) -> String {
    let now = humantime::format_rfc3339_seconds(std::time::SystemTime::now()).to_string(); // 2026-12-03T22:20:20Z
    let stamp = format!("{}_{}{}Z", &now[..10], &now[11..13], &now[14..16]);
    let who = clean_name(tester);
    format!("JO-Report_{}_{}_{stamp}.zip", tier_slug(), if who.is_empty() { "anonymous".to_string() } else { who })
}

pub fn make_report(g: Option<&GameInstall>, include_dumps: bool, out_dir: &Path, tester: &str) -> Result<PathBuf, String> {
    let mut path = out_dir.join(report_name(tester));
    for n in 2..100 {
        if !path.exists() {
            break;
        }
        path = out_dir.join(report_name(tester).replace(".zip", &format!("-{n}.zip")));
    }
    let f = fs::File::create(&path).map_err(|e| format!("Could not create {}: {e}", path.display()))?;
    let mut z = zip::ZipWriter::new(f);
    let opt = zip::write::SimpleFileOptions::default().compression_method(zip::CompressionMethod::Deflated);
    let mut packed: Vec<String> = Vec::new();
    let mut add = |name: &str, data: &[u8]| -> Result<(), String> {
        z.start_file(name, opt).map_err(|e| e.to_string())?;
        packed.push(format!("{name}  {} bytes", data.len()));
        z.write_all(data).map_err(|e| e.to_string())
    };
    add("summary.txt", summary(g, tester).as_bytes())?;
    if let Some(g) = g {
        let st = status(g);
        for l in &st.logs {
            let t = tail_text(l).map_err(|e| e.to_string())?;
            add(&format!("JointOps/{}", l.file_name().unwrap().to_string_lossy()), scrub(&t).as_bytes())?;
        }
        for extra in ["jointops.ini", MARKER_NAME, LINK_STATUS] {
            if let Ok(t) = fs::read_to_string(g.dir.join("JointOps").join(extra)) {
                add(&format!("JointOps/{extra}"), scrub(&t).as_bytes())?;
            }
        }
        if include_dumps {
            for d in &st.dumps {
                let b = fs::read(d).map_err(|e| e.to_string())?;
                add(&format!("JointOps/{}", d.file_name().unwrap().to_string_lossy()), &b)?;
            }
        }
    }
    if let Some(p) = proton_log() {
        let t = tail_text(&p).map_err(|e| e.to_string())?;
        add(&format!("steam-{APP_ID}.log"), scrub(&t).as_bytes())?;
    }
    // What the Workbench packed, so anything added to the zip by hand stands out (test run 10)
    let list = format!("Packed by JO_Workbench {WORKBENCH_VERSION}. Send this zip as it is.\n{}\n", packed.join("\n"));
    z.start_file("contents.txt", opt).map_err(|e| e.to_string())?;
    z.write_all(list.as_bytes()).map_err(|e| e.to_string())?;
    z.finish().map_err(|e| e.to_string())?;
    Ok(path)
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn exe_version_loader_releases_and_result_line() {
        // a fake exe with a version resource (VS_FIXEDFILEINFO 1.0.15.4) split across the read buffer
        let base = tmp("exefacts");
        let p = base.join("fake.exe");
        let mut b = vec![0u8; (1 << 20) - 6];
        b.extend_from_slice(&[0xBD, 0x04, 0xEF, 0xFE, 0, 0, 1, 0, 0, 0, 1, 0, 4, 0, 15, 0]);
        b.extend_from_slice(&[7u8; 100]);
        fs::write(&p, &b).unwrap();
        let (sha, ver) = exe_facts(&p).unwrap();
        assert_eq!(sha, sha256_bytes(&b));
        assert_eq!(ver.as_deref(), Some("1.0.15.4"));
        // loader-only releases: only newer than both the built-in and the installed loader, and only with all files
        let j = r#"[{"tag_name":"loader-v9.9.9","draft":false,"assets":[{"name":"dinput8.dll"},{"name":"SHA256SUMS.txt"}]},
                    {"tag_name":"loader-v9.1.0","draft":false,"assets":[{"name":"dinput8.dll"},{"name":"xinput1_3.dll"},{"name":"SHA256SUMS.txt"}]},
                    {"tag_name":"probe-9-0a","draft":false,"assets":[]}]"#;
        assert_eq!(newest_loader_from_json(j, None).map(|x| x.1), Some("9.1.0".to_string()));
        assert_eq!(newest_loader_from_json(j, Some("9.2.0")), None);
        let l = parse_link_status("source=game\nstate=done-ok\nping=152\nrelayed=1\npop=mad\nquality_received=2990\nloss=0.7\njitter=6\npartner_version=0.1.0\n");
        assert_eq!(link_result_line(&l, "0.3.0"), "LINK CONFIRMED · in game · 152 ms · 0.7% lost · jitter 6 ms · relayed (mad) · kits 0.3.0/0.1.0");
        let hl = "2026-12-05 20:00:00.000  Joint Operations loader 0.3.0 started (pid 1)\n2026-12-05 20:00:10.000  rhythm (10 s): controller (XInput) read 59.9 times a second (2400 calls)\n\
                  2026-12-05 20:00:20.000  rhythm (20 s): controller (XInput) read 60.1 times a second (2400 calls)\n2026-12-05 20:01:00.000  SAVE 1: TPP_GAME_DATA (311340) (auto)\n2026-12-05 20:02:00.000  game closing\n";
        assert_eq!(session_check(hl).unwrap(), "no link test · 0 crashes · ended cleanly · 2 min · rhythm 60/s · 1 save");
        let pv = hl.replace("game closing", "probe6: prove: done, 17 of 18 steps measured, 1 redone, 40960 fields watched\n2026-12-05 20:01:30.000  probe6: verdict position 1: +0x2bb0040 (3 floats) passed 4 of 4: x\n2026-12-05 20:02:40.000  game closing");
        assert_eq!(session_check(&pv).unwrap(), "no link test · 0 crashes · ended cleanly · 2 min · rhythm 60/s · routine 17/18 · position found 4/4 · 1 save");
        let ww = pv.replace("2026-12-05 20:02:40.000  game closing", "2026-12-05 20:01:41.000  probe6: verdict writer: 612 hits in 10.0 s from 2 places (own live view 0)\n2026-12-05 20:01:52.000  probe6: verdict reader: 9100 hits in 10.0 s from 14 places (own live view 3)\n2026-12-05 20:02:40.000  game closing");
        assert_eq!(session_check(&ww).unwrap(), "no link test · 0 crashes · ended cleanly · 2 min · rhythm 60/s · routine 17/18 · position found 4/4 · writer found (2 places), 14 readers · 1 save");
        let nt = pv.replace("2026-12-05 20:02:40.000  game closing", "2026-12-05 20:01:41.000  probe6: verdict writer: 0 hits in 10.0 s from 0 places (own live view 0)\n2026-12-05 20:01:41.001  probe6: verdict writer: the processor watch was not taken by any thread (this system may not allow it)\n2026-12-05 20:02:40.000  game closing");
        assert!(session_check(&nt).unwrap().contains("watch not taken"));
        let cw = pv.replace("2026-12-05 20:02:40.000  game closing", "2026-12-05 20:02:00.000  probe6: verdict code watch (+0x9122a2): 598 runs in 10.0 s (59.8 a second), processor watch taken by 40 of 40 threads\n2026-12-05 20:02:10.000  probe6: partner field: yours +0x2bf3550, partner's +0x2bf3550: the same field, distance counts\n2026-12-05 20:02:40.000  game closing");
        let c = session_check(&cw).unwrap();
        assert!(c.contains("position code runs (598)") && c.contains("same field as partner"), "{c}");
        let pl = cw.replace("2026-12-05 20:02:40.000  game closing", "2026-12-05 20:02:01.000  probe6: verdict player object: rax points at it on 6 of 6 hits; position at +0xf0 (1680.65, -9.60, 1539.98, 1.000)\n2026-12-05 20:02:15.000  probe6: verdict facing (player object +0x110): turned 410 degrees in 10 s over 100 looks: it follows Snake's turning\n2026-12-05 20:02:20.000  link: QUALITY cut short after 40 s at 25 Hz, 128 bytes: sent 1000, received 990 of 1000 (1.0% lost)\n2026-12-05 20:02:39.000  chat: sent 3, received 4, not delivered 0, opened 5 times (text is not logged)\n2026-12-05 20:02:40.000  game closing");
        let c2 = session_check(&pl).unwrap();
        assert!(c2.contains("player object found") && c2.contains("facing follows Snake") && c2.contains("chat 3 sent, 4 received") && c2.contains("cut short"), "{c2}");
        let p3 = pl.replace("2026-12-05 20:02:40.000  game closing", "2026-12-05 20:02:05.000  probe6: verdict player object: taken from the fixed pointer +0x2ba04a8: position at +0x60 (1.00, 2.00, 3.00), direction at +0x50\n2026-12-05 20:02:06.000  probe6: verdict movement state (three paces): +0x2b98020 = 0 still, 1 walking slowly, 2 jogging, 3 sprinting\n2026-12-05 20:02:39.500  chat: sent 3, received 4, not delivered 0, opened 5 times, 2 by polling, key hook events 90 (text is not logged)\n2026-12-05 20:02:40.000  game closing");
        let c3 = session_check(&p3).unwrap();
        assert!(c3.contains("player object from the fixed pointer") && c3.contains("three paces told apart") && c3.contains("2 opened by polling"), "{c3}");
        let p4 = p3.replace("2026-12-05 20:02:40.000  game closing", "2026-12-05 20:02:10.000  probe6: scan: verdict: the position at +0x60 follows the CAMERA (it moved with Snake standing still)\n2026-12-05 20:02:10.001  probe6: scan: Snake's body candidate +0x1c0: moved 20.0 jogging\n2026-12-05 20:02:39.600  chat: sent 3, received 4, not delivered 0, opened 5 times, 0 by polling, key hook events 90, hook delay up to 12 ms (0 over 200 ms), 7 keys typed by polling, 41 raw inputs blanked (text is not logged)\n2026-12-05 20:02:40.000  game closing");
        let c4 = session_check(&p4).unwrap();
        assert!(c4.contains("position follows the camera") && c4.contains("body position candidates found") && c4.contains("input blocked 41 times") && c4.contains("7 keys typed by polling"), "{c4}");
        let g = guide_steps();
        assert_eq!(g.len(), 7, "{g:?}");
        assert!(g[0].contains("UPDATE NOW") && g[0].contains("Install") && !g[0].contains("**"));
    }

    #[test]
    fn session_check_reads_the_last_session() {
        let ok = "2026-12-05 20:00:00.000  Joint Operations loader 0.1.0 started (pid 1)\n2026-12-05 20:01:00.000  link: the partner runs loader 0.0.12\n2026-12-05 20:01:10.000  link: started\n2026-12-05 20:03:00.000  link: RESULT 2026 CONNECTED: sent 9\n\
                  2026-12-05 20:03:00.001  link: QUALITY 120 s at 25 Hz, 128 bytes: sent 3000, received 2990 of 3000 (0.3% lost), out of order 0\n2026-12-05 20:23:30.000  game closing\n";
        assert_eq!(session_check(ok).unwrap(), "link confirmed · 0.3% lost · 0 crashes · ended cleanly · 23 min");
        let bad = "2026-12-05 20:00:00.000  Joint Operations loader 0.1.1 started (pid 1)\n2026-12-05 20:01:10.000  link: started\n2026-12-05 20:02:00.000  link: LOST after 30 s\n\
                   2026-12-05 20:08:00.000  link: RESULT x NOT CONNECTED\n2026-12-05 20:09:00.000  crash: UNHANDLED exception\n";
        assert_eq!(session_check(bad).unwrap(), "link NOT confirmed · link lost 1× · 1 crash · did NOT end cleanly · 9 min");
        assert!(session_check("").is_none());
    }

    #[test]
    fn update_only_from_our_releases_and_checksums_match() {
        let ok = r#"{"assets":[{"name":"jo-workbench","browser_download_url":"https://github.com/Hound-Protocol/Joint-Operations/releases/download/probe-5-0c/jo-workbench"},
                              {"name":"SHA256SUMS.txt","browser_download_url":"https://github.com/Hound-Protocol/Joint-Operations/releases/download/probe-5-0c/SHA256SUMS.txt"}]}"#;
        assert!(update_urls(ok, "jo-workbench").is_ok());
        assert!(update_urls(ok, "JO_Workbench.exe").is_err());
        let evil = ok.replace("Hound-Protocol/Joint-Operations/releases/download", "someone/else/releases/download");
        assert!(update_urls(&evil, "jo-workbench").is_err());
        let h = "a".repeat(64);
        let sums = format!("{h}  JO_Workbench-Probe-5-0C-linux.tar.gz\n{h}  linux/jo-workbench\n{}  win/JO_Workbench.exe\n", "b".repeat(64));
        assert_eq!(expected_sum(&sums, "jo-workbench").as_deref(), Some(h.as_str()));
        assert_eq!(expected_sum(&sums, "JO_Workbench.exe"), Some("b".repeat(64)));
        assert_eq!(expected_sum(&sums, "missing"), None);
    }

    #[cfg(unix)]
    #[test]
    fn update_replaces_the_program() {
        let d = std::env::temp_dir().join(format!("jo-upd-{}", std::process::id()));
        let _ = fs::create_dir_all(&d);
        let exe = d.join("jo-workbench");
        fs::write(&exe, b"old").unwrap();
        replace_program(&exe, b"new").unwrap();
        assert_eq!(fs::read(&exe).unwrap(), b"new");
        let _ = fs::remove_dir_all(&d);
    }

    #[test]
    fn missing_game_settings_are_restored_with_the_partner() {
        let d = std::env::temp_dir().join(format!("jo-ini-{}", std::process::id()));
        let _ = fs::remove_dir_all(&d);
        fs::create_dir_all(&d).unwrap();
        fs::write(d.join("dinput8.dll"), LOADER).unwrap();
        let g = GameInstall { dir: d.clone(), library: None, steam_root: None };
        let id = "76561198000000001";
        let what = ensure_game_settings(&g, id).unwrap().unwrap();
        assert!(what.contains("restored"));
        let ini = fs::read_to_string(d.join("JointOps").join("jointops.ini")).unwrap();
        assert!(ini.contains(&format!("partner={id}")));
        assert_eq!(ensure_game_settings(&g, id).unwrap(), None, "nothing to fix the second time");
        let _ = fs::remove_dir_all(&d);
    }

    #[test]
    fn friends_come_from_steams_local_file() {
        let d = std::env::temp_dir().join(format!("jo-fr-{}", std::process::id()));
        let _ = fs::remove_dir_all(&d);
        let own = "76561197960265829"; // account 101
        let cfg = d.join("userdata").join("101").join("config");
        fs::create_dir_all(&cfg).unwrap();
        fs::write(cfg.join("localconfig.vdf"), "\"UserLocalConfigStore\"\n{\n\t\"friends\"\n\t{\n\t\t\"PersonaName\"\t\t\"me\"\n\t\t\"202\"\n\t\t{\n\t\t\t\"name\"\t\t\"zed\"\n\t\t}\n\t\t\"303\"\n\t\t{\n\t\t\t\"name\"\t\t\"Alpha\"\n\t\t}\n\t\t\"101\"\n\t\t{\n\t\t\t\"name\"\t\t\"me\"\n\t\t}\n\t}\n}\n").unwrap();
        let f = steam_friends(&[d.clone()], own);
        assert_eq!(f, vec![("Alpha".to_string(), "76561197960266031".to_string()), ("zed".to_string(), "76561197960265930".to_string())]);
        let _ = fs::remove_dir_all(&d);
    }

    #[test]
    fn link_status_is_read() {
        let s = parse_link_status("source=game\nstate=connected\nme=7656...2572\npartner=7656...5116\nping=84\nrtt=86\nrelayed=1\npop=fra\nattempt=1\nhellos=4\nechoes=3\nreason=\n");
        assert_eq!(s.state, "connected");
        assert!(s.running() && s.relayed && s.ping == 84 && s.pop == "fra" && s.echoes == 3);
        assert!(!parse_link_status("state=done-ok").running());
    }

    fn fake_steam(base: &Path, extra_lib: bool) -> (PathBuf, PathBuf) {
        let root = base.join("Steam");
        let lib2 = base.join("Games2");
        fs::create_dir_all(root.join("steamapps")).unwrap();
        let game_lib = if extra_lib { &lib2 } else { &root };
        let game = game_lib.join("steamapps/common/MGS_TPP");
        fs::create_dir_all(&game).unwrap();
        fs::write(game.join("mgsvtpp.exe"), b"not the game, a test stand-in").unwrap();
        fs::write(
            game_lib.join("steamapps/appmanifest_287700.acf"),
            "\"AppState\"\n{\n\t\"appid\"\t\t\"287700\"\n\t\"installdir\"\t\t\"MGS_TPP\"\n}\n",
        )
        .unwrap();
        fs::create_dir_all(game_lib.join("steamapps/compatdata/287700")).unwrap();
        fs::write(
            root.join("steamapps/libraryfolders.vdf"),
            format!(
                "\"libraryfolders\"\n{{\n\t\"0\"\n\t{{\n\t\t\"path\"\t\t\"{}\"\n\t}}\n\t\"1\"\n\t{{\n\t\t\"path\"\t\t\"{}\"\n\t}}\n}}\n",
                root.display().to_string().replace('\\', "\\\\"),
                lib2.display().to_string().replace('\\', "\\\\")
            ),
        )
        .unwrap();
        if extra_lib {
            fs::create_dir_all(lib2.join("steamapps")).unwrap();
        }
        let cfg = root.join("userdata/12345/config");
        fs::create_dir_all(&cfg).unwrap();
        fs::write(
            cfg.join("localconfig.vdf"),
            "\"UserLocalConfigStore\"\n{\n\"Software\"{\"Valve\"{\"Steam\"{\"apps\"{\"287700\"{\"LaunchOptions\"\t\"WINEDLLOVERRIDES=\\\"dinput8=n,b\\\" %command%\"}}}}}\n}\n",
        )
        .unwrap();
        (root, game)
    }

    fn tmp(name: &str) -> PathBuf {
        let p = std::env::temp_dir().join(format!("jo-wb-test-{name}-{}", std::process::id()));
        let _ = fs::remove_dir_all(&p);
        fs::create_dir_all(&p).unwrap();
        p
    }

    #[test]
    fn probe_order_and_newest() {
        assert!(parse_probe("probe-3-0b") > parse_probe("3-0A"));
        assert!(parse_probe("3-1") > parse_probe("3-0Z"));
        assert!(parse_probe("4-0") > parse_probe("3-9C"));
        assert!(parse_probe("3-0") < parse_probe("3-0A"));
        // tiers (ADR 0028): a hotfix is newer than its version; probe tags never count
        assert!(parse_tier("Bronze 1") < parse_tier("bronze-1a"));
        assert!(parse_tier("bronze-1b") > parse_tier("bronze-1a"));
        assert!(parse_tier("bronze-2") > parse_tier("bronze-1z"));
        assert_eq!(parse_tier("probe-8-2c"), None);
        let j = r#"[{"tag_name":"probe-9-0","draft":false},{"tag_name":"v0.1.0","draft":false},{"tag_name":"bronze-1","draft":false,"html_url":"https://e/1"},{"tag_name":"bronze-1a","draft":false,"html_url":"https://e/1a"}]"#;
        assert_eq!(newest_from_json(j).map(|r| (r.name, r.url)), Some(("Bronze 1-A".into(), "https://e/1a".into())));
        // only tier releases; the build's own tier and version are not an update
        assert_eq!(newest_from_json(r#"[{"tag_name":"probe-8-2c","draft":false}]"#), None);
        assert_eq!(newest_from_json(r#"[{"tag_name":"bronze-1","draft":false}]"#), None);
        // a fixed build of this tier, with a higher Workbench version, is newer
        let r = newest_from_json(r#"[{"tag_name":"bronze-1-v99.0.0","draft":false,"html_url":"https://e/f"}]"#).unwrap();
        assert!(r.name.ends_with("Workbench 99.0.0") && r.tag.ends_with("-v99.0.0"));
        assert!(parse_release_tag("probe-5-0c-v0.8.1") > parse_release_tag("probe-5-0c"));
    }

    #[cfg(not(windows))]
    #[test]
    fn sees_a_running_game() {
        let mut child = std::process::Command::new("sh").args(["-c", "sleep 3", "mgsvtpp.exe"]).spawn().unwrap();
        std::thread::sleep(std::time::Duration::from_millis(200));
        assert!(game_running());
        child.kill().ok();
        child.wait().ok();
    }

    #[test]
    fn steam_ids_cleaned_masked_and_written() {
        assert_eq!(clean_steam_id(" 76561198000000042 "), Some("76561198000000042".into()));
        assert_eq!(clean_steam_id("1234"), None);
        assert_eq!(mask_steam_ids("peer 76561198000000042 ok 176561198000000042"), "peer 7656...0042 ok 176561198000000042");
        let base = tmp("partner");
        let (root, game) = fake_steam(&base, false);
        fs::create_dir_all(root.join("config")).unwrap();
        fs::write(root.join("config/loginusers.vdf"), "\"users\"{\"76561198000000001\"{\"MostRecent\" \"0\"}\"76561198000000002\"{\"MostRecent\" \"1\"}}").unwrap();
        assert_eq!(own_steam_id(&[root.clone()]), Some("76561198000000002".into()));
        let g = game_from_path(&game).unwrap();
        fs::create_dir_all(game.join("JointOps")).unwrap();
        fs::write(game.join("JointOps/jointops.ini"), "[game]\nsha256=x\n").unwrap();
        set_partner(&g, "76561198000000042").unwrap();
        set_partner(&g, "76561198000000043").unwrap();
        let ini = fs::read_to_string(game.join("JointOps/jointops.ini")).unwrap();
        assert!(ini.contains("sha256=x") && ini.contains("[handshake]\npartner=76561198000000043") && !ini.contains("0042"), "{ini}");
        let _ = fs::remove_dir_all(&base);
    }

    #[test]
    fn vdf_parses_nested_and_escaped() {
        let v = parse_vdf("\"a\"{ \"b\" \"x\\\\y\" // note\n \"c\"{\"d\" \"1\"} }");
        assert_eq!(v.get("a").unwrap().get("b").unwrap().str(), Some("x\\y"));
        assert_eq!(v.find("d").unwrap().str(), Some("1"));
    }

    #[test]
    fn finds_game_in_second_library_and_full_cycle() {
        let base = tmp("cycle");
        let (root, game) = fake_steam(&base, true);
        std::env::set_var("JO_STEAM_ROOT", &root);
        let g = find_game().expect("game found");
        assert_eq!(fs::canonicalize(&g.dir).unwrap(), fs::canonicalize(&game).unwrap());
        assert_eq!(launch_option_set(&root), 1); // the test's Steam has the older option, without xinput1_3
        assert_eq!(launch_option_level(LAUNCH_OPTION), 2);
        assert_eq!(launch_option_level(r#"WINEDLLOVERRIDES="xinput1_3=n,b;dinput8=n,b" %command%"#), 2);
        assert_eq!(launch_option_level("%command%"), 0);
        let st = status(&g);
        assert_eq!(st.loader, LoaderState::NotInstalled);
        if !cfg!(windows) {
            assert_eq!(st.proton, Some(true));
        }

        // someone else's dinput8.dll is backed up, then restored
        fs::write(game.join("dinput8.dll"), b"ihhook").unwrap();
        assert_eq!(status(&g).loader, LoaderState::Foreign);
        install(&g).unwrap();
        assert_eq!(status(&g).loader, LoaderState::Current);
        assert!(game.join(BACKUP_NAME).is_file());
        assert!(fs::read_to_string(game.join("JointOps/jointops.ini")).unwrap().contains(PINNED_GAME_SHA));
        install(&g).unwrap(); // idempotent

        // logs and report
        fs::write(game.join("JointOps/jointops.log"), format!("path {}\n", dirs::home_dir().unwrap().display())).unwrap();
        fs::write(game.join("JointOps/crash-1.dmp"), b"dump").unwrap();
        let r = make_report(Some(&g), false, &base, "Test Er!").unwrap();
        assert!(r.file_name().unwrap().to_string_lossy().starts_with(&format!("JO-Report_{}_Test_Er_", tier_slug())));
        let mut z = zip::ZipArchive::new(fs::File::open(&r).unwrap()).unwrap();
        let names: Vec<String> = (0..z.len()).map(|i| z.by_index(i).unwrap().name().unwrap().to_string()).collect();
        assert!(names.contains(&"summary.txt".to_string()));
        let mut sm = String::new();
        z.by_name("summary.txt").unwrap().read_to_string(&mut sm).unwrap();
        assert!(sm.contains("tester: Test_Er") && sm.contains(&format!("report format: {REPORT_FORMAT}")) && sm.contains("dump crash-1.dmp"), "{sm}");
        assert!(names.contains(&"JointOps/jointops.log".to_string()));
        assert!(!names.iter().any(|n| n.ends_with(".dmp")), "dumps only when asked");
        let mut log = String::new();
        z.by_name("JointOps/jointops.log").unwrap().read_to_string(&mut log).unwrap();
        assert!(log.contains("path ~"), "home folder scrubbed: {log}");

        remove(&g, false).unwrap();
        assert_eq!(fs::read(game.join("dinput8.dll")).unwrap(), b"ihhook");
        assert!(!game.join(BACKUP_NAME).exists());
        assert!(game.join("JointOps/jointops.log").is_file());
        remove(&g, true).unwrap();
        assert!(!game.join("JointOps").exists());
        std::env::remove_var("JO_STEAM_ROOT");
        let _ = fs::remove_dir_all(&base);
    }

    #[test]
    fn refuses_when_foreign_dll_and_backup_both_exist() {
        let base = tmp("refuse");
        let (_, game) = fake_steam(&base, false);
        let g = game_from_path(&game).unwrap();
        fs::write(game.join("dinput8.dll"), b"other").unwrap();
        fs::write(game.join(BACKUP_NAME), b"older").unwrap();
        assert!(install(&g).is_err());
        assert_eq!(fs::read(game.join("dinput8.dll")).unwrap(), b"other");
        let _ = fs::remove_dir_all(&base);
    }

    #[test]
    fn install_keeps_a_newer_loader_from_update_loader() {
        let dir = std::env::temp_dir().join(format!("jo-keep-{}", std::process::id()));
        let _ = fs::remove_dir_all(&dir);
        fs::create_dir_all(&dir).unwrap();
        fs::write(dir.join("mgsvtpp.exe"), b"MZ").unwrap();
        let g = GameInstall { dir: dir.clone(), library: None, steam_root: None };
        install(&g).unwrap();
        // what UPDATE LOADER leaves: a newer dinput8.dll, and the marker naming it
        let newer = b"a newer loader".to_vec();
        fs::write(dir.join("dinput8.dll"), &newer).unwrap();
        let sha = sha256_file(&dir.join("dinput8.dll")).unwrap();
        let m = dir.join("JointOps").join(MARKER_NAME);
        let t = fs::read_to_string(&m).unwrap();
        let t: String = t.lines().map(|l| if l.starts_with("loader_version=") { "loader_version=99.0.0".to_string() } else if l.starts_with("loader_sha256=") { format!("loader_sha256={sha}") } else { l.to_string() }).collect::<Vec<_>>().join("\n") + "\n";
        fs::write(&m, t).unwrap();
        assert!(matches!(status(&g).loader, LoaderState::Current));
        let log = install(&g).unwrap();
        assert_eq!(fs::read(dir.join("dinput8.dll")).unwrap(), newer, "install must not put the older built-in loader back");
        assert_eq!(installed_loader_version(&g).as_deref(), Some("99.0.0"));
        assert!(log.iter().any(|l| l.contains("Kept the newer loader")));
        assert!(matches!(status(&g).loader, LoaderState::Current));
        let _ = fs::remove_dir_all(&dir);
    }
}
