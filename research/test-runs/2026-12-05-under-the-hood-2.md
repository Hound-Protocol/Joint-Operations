# Test run 14: what changes when you move (Probe 6-0B)

Date: 2026-12-05 · Testers: project lead (Portugal, Linux, Bazzite, Proton 11.0) and SHAK (India, Windows), linked · Kit: Probe 6-0B, Workbench 0.11.0, loader 0.3.0 · Pinned build 1.0.15.4 · Both borderless · Both sessions 14 min, ended cleanly, 0 faults · Previous run: [test run 13](2026-12-05-under-the-hood-1.md)

## Results
| Question | Lead (Proton) | SHAK (Windows) | What it means |
|---|---|---|---|
| **Pages that change only while moving** (F11 routine, 3 runs each) | `+0x2bb0000`–`+0x2bb3000` (4 pages in a row) in **all 3 runs**, `+0x2b99000` in 2; one-offs `+0x2ba0000`, `+0x2bf9000`, `+0x2c1c000` | `+0x2b99000`, `+0x2bc3000`, `+0x2c76000`, `+0x2bd0000`; the third run found none (probably no movement) | **First leads to the player's state.** All are in `.data2`, the game's global data, at fixed addresses (`0x142bb0000`, `0x142b99000`), and `+0x2b99000` showed up on both PCs |
| Pages changing all the time | about 50 (47–49 in `.data2`, 3 in `.xdata`) | about 50 (46–52 in `.data2`, 3 in `.xdata`) | Timers and counters: the background to filter out |
| Changing code pages | `+0x3118000` (about 120 bytes per look), `+0x9bcc000`, `+0x9bcd000` (16–72 bytes) all the time; `+0x311a000` once at start. Four more once at start, Proton only | The same four, the same pattern | Live data inside the runnable `.xdata` section. The Proton-only pages are probably Wine filling in addresses at start |
| Game rhythm (controller reads) | **60 a second, no stalls** for the whole session (4 calls each time: the four controller slots) | **None**: the game stopped asking after the first seconds | The game polls XInput only while a controller is present. Proton's Steam Input always shows one; SHAK had none. The 60 Hz never dropped, even during loads, so it is the input loop's rate, maybe not the frame rate |
| Saves | 0 seen (2 folders watched, the Linux one included) | 6, one line each | On Windows it works. On Proton: either no save happened in the session, or the saves go elsewhere still |
| One look of the routine | 74–83 ms | 578–641 ms | Asking Windows about each 4 KB page is slow there. Fix: ask once per memory region |
| Code fingerprint | 97 ms | up to 1047 ms | The same cause |

**Link (Proton ↔ Windows, the two in-game tests):** 180–195 ms through Steam's Frankfurt and London relays. Test 1: lead 3.0% lost, jitter 43 ms; SHAK 0% lost, jitter 46 ms. Test 2: both clean (0% lost, jitter 1.8 and 5.7 ms). **The lead changed his internet connection between test 1 and test 2.** So the loss and jitter of test 1 came from his old connection, and test 2 shows the new one is clean. This likely also explains the one-way loss in [test run 12](2026-12-05-link-quality-1.md), which arrived on the lead's side: his connection then, not Proton.

## Problems found
1. **The rhythm needs a controller.** Without one, Windows has no data.
2. **The page scan is slow on Windows** (about 0.6 s per look, 1 s per fingerprint): one memory query per page.
3. **SHAK's game folder had no `probe-plan.ini`** and no install marker, so the loader used its built-in timings (the same values). **Fix:** the Workbench writes missing files back when it starts.
4. Proton saves: not confirmed yet.

## Next
- **Probe 6-1A, the candidate pages:** watch `+0x2bb0000`–`+0x2bb3fff`, `+0x2b99000` and the other leads closely (10 looks a second) through a longer routine with separate moves: walk forward, turn the camera, crouch, ride, stand still. Find which fields inside those pages follow which move. Needs a decision on logging values (see the sitrep).
- Faster scan on Windows; the plan file rewritten by the Workbench.
- Rhythm: ask testers with a controller to plug it in, and keep the 60 Hz as the input loop's rate.
