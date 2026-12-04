# Test run 10: first Windows ↔ Proton link attempt (Probe 5-0C, fixed build 0.8.1)

Date: 2026-12-04 · Testers: project lead (Linux, Bazzite, Proton) and SHAK (Windows) · Kit: Probe 5-0C, Workbench 0.8.1, loader 0.0.11 · All sessions ended cleanly, 0 faults · Previous run: [test run 9](2026-12-04-proton-dryrun.md)

## Results
| Question | Result |
|---|---|
| Pairing | **Correct this time:** the lead (…0132) had SHAK (…2572) as partner, and the reverse |
| Did both sides ever send at the same time? | **No.** In UTC: the lead's three F9 tests ran 22:20:16–22:21:22, 22:24:31–22:25:37 and 22:25:40–22:26:45. SHAK pressed F9 at 22:20:15, at the same moment as the lead's first test, but his game had **no partner**, so nothing was sent. SHAK's Workbench TEST CONNECTION ran 22:28:38–22:29:44, after the lead had stopped. SHAK's later F9 presses (22:31–22:33) again had no partner. So the link itself is still untested |
| Why SHAK's F9 "only made the sound" | His `JointOps\jointops.ini` and the Workbench's install record were **gone** from the game folder, while the loader 0.0.11 was still installed. The loader reads the partner from that file on every F9, found none, logged "no partner set" and played the error sound. The window showed nothing, because nothing had started. The Workbench still showed the partner, because it keeps its own copy. Most likely the JointOps folder was deleted by hand; the logs alone cannot tell |
| SHAK's connection test before the game | It worked as designed: relays ready in 9 s, three attempts, each Steam reason 5003 (timed out). Expected with nobody on the other end |
| Lead's in-game tests | Relays warmed 60 s after start (the 0.0.11 fix), with no crash. Each attempt timed out (5003), as expected with no partner answering |
| Display | SHAK played in **exclusive fullscreen**: the link window may not show there. The lead's borderless Proton desktop showed it |
| Report | SHAK's zip also held a `Discord.lnk` shortcut added by hand. It was ignored |

## Fixed in Workbench 0.8.2 / loader 0.0.12 (`probe-5-0c-v0.8.2`)
- **The Workbench repairs the game folder's settings** at start, when the game folder changes, and before Launch. It restores a missing `jointops.ini`, pins the build and writes the partner, and says so in its activity list.
- **F9 explains itself in the game:** "NO PARTNER SET", "WRONG GAME BUILD" or "NOT READY" shows in the link window for 8 s, with the error sound. The partner is read again on every F9, so fixing it in the Workbench works without restarting the game.
- The connection test reports the loader's version (it said 0.0.9).

## Next
- Both testers update (UPDATE NOW), set **borderless** display mode, and press **F9 together on a countdown** (Discord voice), so both sides send during the same minute.
