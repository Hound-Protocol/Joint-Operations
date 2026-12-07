# Test run 26: 7-1A on Windows, the camera hunt and the pose watch (Workbench 0.24.0)

Date: 2026-12-07 · Tester: SHAK (Windows, 47 min, ended cleanly) · Kit: Probe 7-1A, loader 0.17.0 (`a4bdc14d…`) · Pinned build 1.0.15.4

## Results
| Question | Result | What it means |
|---|---|---|
| **Real render camera** | 7,684 places hold the camera direction; 112 followed during the pan; 75 follow it (correlation 0.95+); frame gap 16.7 ms | The drawn camera exists as many copies. Copies lag the player object's by well under one frame, so the marker's lag is probably in our own picture pipeline |
| **Class census** | About 4,190 classes; the player object's class has 518 to 536 objects, rank 73 to 75 | Players and soldiers are not the biggest class. 7-1B marks classes that look like a player object |
| **Stance** | No field differs for crouch or crawl | Stance is not in the player object |
| **Speed** | Three numbers (`+0x9a0`, `+0x9a4`, `+0x9a8`) are zero standing and non-zero walking and running | A speed vector |
| **Aim** | Focal length (`+0x110`) is 21.0 standing and 22.0 aiming; other numbers change only when aiming | Aim can be read from the object |
| **Body and camera** | Panning 152 degrees moved the body's facing the same | The body follows the camera yaw |
| **Frame times** | No frame gaps timed: the game asked for the controller too rarely | 7-1B times the game's own frame counter in the exe instead |
| **Focus losses** | 0 of 36 followed a panel emptying; all went to the browser or a system window | Panels did not cause them |
| **Mission and area** | Not read (a call level was missed) | Fixed in 7-1B |
| **Crash dumps** | 2 small fault dumps in the report | Analysed only, not opened, deleted |

## Next
7-1B: panel lists every action, exe frame counter, per-page candidate list, then a second look at the camera.
