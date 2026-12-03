# JO_Workbench

Status: 0.1.1 · used by the first tester on Windows ([test run 1](../research/test-runs/2026-12-03-windows-1.md)) · Carries loader 0.0.2

The test kit for MGSV: Joint Operations. One small program for Windows and Linux, with the [loader](../native/loader/README.md) built in. It:

| Button | Does |
|---|---|
| **Install** | Finds MGSV in every Steam library (Windows registry, native, Flatpak and Snap Steam on Linux), backs up any `dinput8.dll` already there to `dinput8.dll.jo-backup` (often Infinite Heaven's IHHook), writes the loader and verifies it byte for byte |
| **Launch game** | Asks Steam to start MGSV. On Linux it shows the Proton launch option with a Copy button and reads (never writes) Steam's config to say whether it is set |
| **Make report** | `JO-report-<time>.zip` on the Desktop: summary, JointOps logs, the Proton log. Home folder and user name are scrubbed. Crash dumps only when the tester ticks the box |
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
Until 0.1, the Workbench goes to testers directly from the project lead, not as a public release (quiet until 0.1). Testers send the report zip back the same way. `TESTERS.txt`, inside each package, is the tester's guide.

## Tests
`cargo test` builds a stand-in Steam install (two libraries, app manifest, Proton prefix, launch option) and checks: the game is found in the second library, a foreign `dinput8.dll` is backed up and restored, install is idempotent, reports scrub the home folder and leave dumps out unless asked, and install refuses when both a foreign DLL and an old backup exist.
