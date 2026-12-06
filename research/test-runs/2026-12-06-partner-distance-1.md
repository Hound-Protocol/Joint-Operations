# Test run 16: where is my partner (Probe 6-2A)

Date: 2026-12-05/06 · Testers: project lead (Portugal, Linux, Bazzite, Proton 11.0) two sessions, SHAK (India, Windows) two sessions, Aaron (Windows, windowed 1286×749) one session · Kit: Probe 6-2A, Workbench 0.13.0–0.13.1, loader 0.6.0 (SHAK's first session ran 0.5.0) · Pinned build 1.0.15.4 · All sessions ended cleanly, 0 faults · Previous run: [test run 15](2026-12-05-prove-it-1.md)

## Results
| Question | Lead (Proton) | SHAK (Windows) | Aaron (Windows) | What it means |
|---|---|---|---|---|
| **Position** (F11 routine) | `+0x2bc34bc` passed 5 of 5; values (0.000, 1692, −10 \| next 1502). Second session: `+0x2c040cc`, the same shape, 1 of 4 | `+0x2bf3550` passed 4 of 5; values (626, 348, 847 \| next **1.000**), the same at `+0x2c552e0` and `+0x2c93480` | No candidate (16 of 18 steps) | The two PCs picked **different fields**. The lead's first number never moves: the window probably starts one number early (`+0x2bc34c0` would read 1692, −10, 1502). SHAK's looks like a real (x, y, z, w) position |
| **Partner distance** | 1,680–2,735 | 1,678–2,737 | — | Both PCs compared their own field with the other's, which are different quantities. **The distance is meaningless**, not a game fact |
| **Writer of the position** (processor watch) | 1 write in 10 s, from `+0xcb9148` | **605 writes in 10 s (60 a second) from `+0x9122a2`**; read by `+0x9122a2` and `+0x8b9a32`, 60 a second each | — | SHAK's is the game's player update. It still needs confirming on the lead's PC |
| **Facing** | none | `+0x2bf35a4` (position + 0x54) ranged 335° while turning; the camera step changed it too | none | First facing lead, next to the position. Seen on one PC |
| **Movement state / pause** | none | heap fields: 16 still, 15 walking, 0 sprinting; 7 with the iDroid open, 4 in play | none | Heap addresses change every start; useful only as a pattern to look for |
| **Link** | connected through Madrid, 1.8% lost, jitter 5 ms | connected 0.3–1.5% lost, jitter 7–16 ms | connected through Chicago, 0.2% lost | Linking works everywhere. Failures were only "partner not in the game yet" |
| **Rhythm** (controller reads) | 60 a second | the game did not ask (no controller) | 61 a second | As before |
| **Frame counter** `+0x2b592b0` | 24–28 a second standing | 24–40 | 42 | Confirmed on all three PCs |

## Problems found
1. **The routine picks the first field that passes**, which can be the wrong one, and different on each PC.
2. **Partner positions carry no field address**, so the loader cannot tell when the two PCs measured different things.
3. **Aaron's small window found nothing.** Not yet clear whether the window size or a short walk is the cause.
4. **SHAK's first session ran loader 0.5.0**: the Workbench's INSTALL put the older loader back (fixed in Workbench 0.13.1).
5. HUD feedback (splash, banner timing, controls, F7, reset, cancel, PASTE, scrambling numbers, 60 fps): fixed in loader 0.6.1 and Workbench 0.13.2.

## Next
- **Probe 6-2B:** prefer candidates followed by 1.000 and reject ones whose first number never moves; send the field's address with every partner position and show a distance only when both PCs use the same field; watch `+0x9122a2` directly on every PC.
- Confirm `+0x9122a2` and the facing at position + 0x54 on the lead's PC.
