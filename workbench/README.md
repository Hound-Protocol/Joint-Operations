# JO_Workbench — historical Bronze test utility

**Status:** Historical Workbench 0.29.0 · Carries legacy loader 0.20.0  
**Current player launcher:** Silver launcher source and packages are under the DDT source tree and the Silver release assets.

JO_Workbench was the Windows/Linux utility for the earlier Bronze loader. It installs or removes that loader, launches MGSV for diagnostics, runs the older Packline connection test and collects reports. It is retained for historical testing and research; it is **not the Silver player launcher** and its version number does not identify the current Silver release.

For the current release, use the [Silver 1-F release notes](../.github/release-notes/silver-1f.md), [Player Guide](../Lexicon/guides/HP-GDE-001-player-guide.md) and [Current status & Priority 1](../Lexicon/current-status.md).

## Historical functions

| Function | Earlier behaviour |
|---|---|
| Install/update | Finds an MGSV Steam installation, backs up an existing dinput8.dll, installs the Bronze loader and verifies the file. |
| Launch game | Starts MGSV through Steam. Linux mode displayed the Proton DLL override and checked it without changing Steam configuration. |
| Connection test | Ran the earlier JO link test before the game; it did not prove a playable Silver session. |
| Make report | Collected older JointOps logs, summary, available Proton log and route-scan output, with Steam IDs masked and personal paths excluded. |
| Remove | Removed the older JO loader and restored the backed-up dinput8.dll. |

## Historical build

From the repository root, use the old commands in workbench/README history to reproduce the Bronze utility:

- cargo test --release
- cargo build --release
- cargo build --release --target x86_64-pc-windows-gnu

These commands do not build the current Silver launcher/runtime.
