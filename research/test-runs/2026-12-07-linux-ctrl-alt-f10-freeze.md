# Test run 25: 7-1A on Proton, the freeze was the terminal switch (Workbench 0.24.0)

Date: 2026-12-07 · Tester: TrueMan (Linux, Wine/Proton 11.0) · Kit: Probe 7-1A, loader 0.17.0 (`a4bdc14d…`) · Pinned build 1.0.15.4

## Results
| Question | Result | What it means |
|---|---|---|
| **The freeze** | Ctrl+Alt+F10 was pressed twice; the game lost the foreground 3.8 s after the second press and its log stopped about 30 s later | Linux takes Ctrl+Alt+F1 to F12 as "switch to another text terminal". The kit saw F10 and dropped a mark. It was the desktop, not the game or the kit |
| **Do panels cause focus loss?** | Focus changes had no link to a panel emptying | The old "emptied N times" counter counted calls, not changes. 7-1B counts real changes and logs whether a Ctrl+Alt+F-key came first |
| **Routine start** | The player object was found 38 s after loading; the scan did not run cleanly | Starting before the object exists made the scan spin. 7-1B waits, shows a message and writes one log line |
| **Mission and area numbers** | The getter at `+0xbff050` is a call to an inner getter, then one more read | 7-1B follows the extra call level |
| **Picture model** | Focal length 21.0, field of view 81.2 degrees across the width | Same as before |
| **Proton** | Wine 11.0 on Linux 7.3.5; d3d11 and dxgi loaded; 11 overlay windows, 5 visible | Overlay stacking looks normal |
| **Partner field** | Same field for both players (player object `+0xf0`) | Keep |

## Next
7-1B: ignore F10 when Ctrl or Alt is held, say so in the TESTERS file, and re-run the camera hunt.
