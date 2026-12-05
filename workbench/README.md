# JO_Workbench

Status: **Probe 5-0A** (app 0.6.0) · Carries loader 0.0.8 · Used on Windows by the first tester ([test runs](../research/test-runs/2026-12-03-windows-1.md))

The test kit for MGSV: Joint Operations.

## Probe names
Each kit sent to testers is a **Probe N-MX**, set once in `src/core.rs` (`PROBE`) and shown in the window, the package names and every report:
- **N**: a whole new test.
- **M**: a deeper pass of the same test.
- **X** (A, B, C…): a small, targeted variant on the same subject.

Probes 1 and 2 were Workbench 0.1.0 and 0.1.1. The app's own version (`Cargo.toml`) is internal.

## Reports
`JO-Report_Probe-<N-MX>_<tester>_<YYYY-MM-DD>_<HHMM>Z.zip` (UTC). The tester types their name once; it is kept in the user's config folder and cleaned to letters, digits, `-` and `_`. `summary.txt` starts with `report format:` (now 2), `probe:` and `tester:`, and lists crash-dump names, sizes and times. Both the current and the previous game session's logs are included.

## Look
The window draws everything itself (title bar, buttons, colours, fonts, icon), so it looks the same on Windows and Linux whatever the system theme. Colours and the Barlow Semi Condensed face follow the website; JetBrains Mono for data. Fonts: [assets/fonts](assets/fonts/README.md). The icon is plain geometry drawn by `assets/make_icon.py`. One small program for Windows and Linux, with the [loader](../native/loader/README.md) built in. It:

| Button | Does |
|---|---|
| **Install** | Finds MGSV in every Steam library (Windows registry, native, Flatpak and Snap Steam on Linux), backs up any `dinput8.dll` already there to `dinput8.dll.jo-backup` (often Infinite Heaven's IHHook), writes the loader and verifies it byte for byte |
| **Launch game** | Asks Steam to start MGSV. On Linux it shows the Proton launch option with a Copy button and reads (never writes) Steam's config to say whether it is set |
| **Make report** | The named report zip on the Desktop: summary, JointOps logs (current and previous session), the Proton log. Home folder and user name are scrubbed. Crash dumps only when the tester ticks the box |
| **Partner and mistakes** (Probe 5-1A) | FRIENDS lists Steam friends from Steam's `userdata/<account>/config/localconfig.vdf` (read only; the chosen ID is kept). It also warns about: exclusive fullscreen (from the last log), a partner on an older loader (from `link-status.txt`), a game session without a new loader log, an unwritable game folder, and running from inside a zip. Reports end with `contents.txt` |
| **Single files** (Probe 5-1A) | Releases carry `JO_Workbench.exe` and `jo-workbench` (no zips). Linux: ADD TO APP MENU writes a desktop entry and the icon. The connection test runs on Linux through the game's own Proton (`proton run`, the game's prefix) |
| **Updates** (Probe 5-0C) | **UPDATE NOW** in the newer-probe banner downloads the Workbench from this repository's releases only, checks it against `SHA256SUMS.txt`, swaps the program (Windows keeps the old one as `.old` until the next start) and restarts; the new Workbench then updates an older loader in the game folder by itself |
| **Versions** | Probe = what is tested; Workbench version (`Cargo.toml`, shown as `v0.8.0` in the title bar) = the program; loader version = the part in the game. A probe's first build is tagged `probe-5-0c`, a later fixed build of the same probe `probe-5-0c-v0.8.1` |
| **Sounds** | Windows: short UI sounds (`src/sound.rs`, files in `native/loader/assets`); the title bar's speaker mutes them |
| **Link** (Probe 5-0B) | A light that shows the link with the partner: **TEST CONNECTION** runs the link test before the game (Windows: `jo-linktest.exe`, built from `native/linktest`, signs in to Steam as MGSV through the game folder's own `steam_api64.dll`), and the light follows F9 in the game through `JointOps\\link-status.txt`. The test stops when the Workbench closes or the game is launched |
| **Handshake** (Probe 5) | Shows your Steam ID (read from Steam's `loginusers.vdf`) with Copy, and takes your partner's; writes `[handshake] partner=` into `JointOps\\jointops.ini`. Steam IDs are masked in reports |
| **Remove** | Deletes our loader only (never a `dinput8.dll` that isn't ours), restores the backup, optionally deletes `JointOps` |

The same commands run without a window: `jo-workbench status|install|remove|report|launch [--game <folder>]`.

Nothing from the game is shipped or read beyond `mgsvtpp.exe`'s hash (HP-POL-003).

## Build
```
./package.sh     # loader + tests + Windows and Linux builds → dist/ with SHA256SUMS.txt
```
Needs MinGW-w64 and Rust with the `x86_64-pc-windows-gnu` target; with `pip install ziglang cargo-zigbuild` the Linux build targets glibc 2.31 so it runs on older SteamOS and distros. The loader build is reproducible (no PE timestamp), so its SHA-256 is the same on every machine.

Official packages come from the **Workbench** workflow (Actions → Run workflow) with a GitHub build attestation.

## Distribution
From Probe 3-0B, every probe is a public **GitHub pre-release** tagged `probe-<n>-<m><x>` (decided by the project lead, 2026-12-03). The **Workbench** workflow (Actions → Run workflow) tests, builds, attests and publishes it; an existing tag is never overwritten, so a published probe never changes. The website's Download page reads the newest `probe-*` release from GitHub and offers it with its steps, so the site updates itself. The app asks the same GitHub endpoint once at start and shows a banner when a newer probe exists (read only; `JO_NO_UPDATE_CHECK=1` turns it off). Reports come back on Discord. `TESTERS.txt`, inside each package, is the tester's guide.

Releasing a probe: set `PROBE` in `src/core.rs` (and `LOADER_VERSION` if the loader changed), write `probes/<probe>.md` (what to test), merge, run the workflow.

## Tests
`cargo test` builds a stand-in Steam install (two libraries, app manifest, Proton prefix, launch option) and checks: the game is found in the second library, a foreign `dinput8.dll` is backed up and restored, install is idempotent, reports scrub the home folder and leave dumps out unless asked, and install refuses when both a foreign DLL and an old backup exist.
