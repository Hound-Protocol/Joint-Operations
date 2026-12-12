# JO_Workbench

Status: **Workbench 0.29.0** · Carries loader **0.20.0** · Current use: Bronze 1 (ALPHA)

JO_Workbench is the Windows and Linux test utility for MGSV: Joint Operations. The old Probe-specific workflow and naming are retired. Historical Probe builds and their reports remain in the repository as evidence.

## What it does

| Function | Behaviour |
|---|---|
| **Install / update** | Finds the MGSV Steam installation, backs up an existing dinput8.dll before replacing it, installs the JO loader and verifies the installed file. |
| **Launch game** | Starts MGSV through Steam. On Linux, displays the required Proton DLL override and checks whether it is present without changing Steam's configuration. |
| **Connection test** | Runs the shared JO link test before the game. It checks the Steam path used by the loader; it does not prove a playable second character. |
| **Make report** | Creates a ZIP report with the current and previous JointOps logs, summary, available Proton log and route-scan output. Steam IDs are masked; IP addresses and personal paths are excluded. It does not package game files or memory dumps. |
| **Remove** | Removes the JO loader and restores the user's backed-up dinput8.dll. It does not remove another mod's file. |

## Bronze status

- The Workbench has only the Bronze functions: install/update, launch, connection test and report.
- The update check reads tier releases only. Old probe-* tags remain historical and are not offered as newer builds.
- Reports help diagnose the loader and Packline. They do not establish that native Player2 creation, independent input or live two-PC movement works.
- The current Packline path uses Steam Networking Messages. The Sockets transport is not implemented.

## Reports and privacy

Reports are intended for the project's test process. Before sharing one, check that it contains no full Steam IDs, IP addresses, home paths, user names, game files or dumps. Do not commit raw crash dumps or locally generated game-derived data.

## Build and test

Rust toolchain required. From the repository root:

```bash
cd workbench
cargo test --release
cargo build --release
cargo build --release --target x86_64-pc-windows-gnu
```

The packaged Windows and Linux applications are built through the release workflow. The Workbench version lives in Cargo.toml and is separate from the loader version.

## Current source of truth

- [Bronze work order](../Lexicon/work-orders/bronze-1a.md)
- [Packline](../Lexicon/packline.md)
- [Tester field manual](../Lexicon/guides/HP-GDE-020-testers-field-manual.md)
- [Loader README](../native/loader/README.md)
- Historical Probe findings: [test runs](../research/test-runs/)
