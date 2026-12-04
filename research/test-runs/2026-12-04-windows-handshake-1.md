# Test run 7: first two-PC handshake (Probe 5-0A)

Date: 2026-12-04 · Testers: SHAK and godfather, both Windows x86_64 · Kit: Probe 5-0A (Workbench 0.6.0, loader 0.0.8) · Sessions 22 min and about 15 min, both **ended cleanly** (`game closing`, 0 faults) · Previous run: [test run 6](2026-12-04-windows-mapping-2.md)

## Results
| Question | Result |
|---|---|
| Could the two games talk through Steam (R13 step 3)? | **No, not yet.** Each side started a `SteamNetworkingMessages002` session to the other. The session sat in *connecting* (state 1) for about 5 s, then went to *problem detected locally* (state 5). The first 5 messages were queued, and every send after that was refused with result 35 (*connect failed*). Ping stayed at -1 and no packet arrived either way. godfather pressed F9 four times; all failed the same way |
| Were they trying at the same time? | **Yes.** The logs use local time only, so they were lined up through the Workbench's UTC install times (SHAK UTC+5:30, godfather UTC-6). SHAK's attempt ran 05:15:39-05:16:45 UTC and godfather's first 05:15:25-05:16:36 UTC: almost a minute of overlap. Timing is not the cause |
| Pairing | SHAK's partner ends in 5116 and godfather's in 2572. Neither log records its own ID, so the pairing could not be confirmed from the reports |
| Steam networking in the game | Alive: Steam's library logged *service thread waited 481 ms for lock* during the attempt, and *still have sockets open* at exit (the sessions were not closed) |
| Automatic markers | Focus changes: about 20 per session (testers alt-tabbing to coordinate). **No LOAD markers at all**: the thresholds were never met. One memory step (+216 MB in 5 s) |
| Crash handler | godfather's game had a top-level crash handler before ours; SHAK's did not |
| Stability | 0 faults in both |

## Reading
The failure happens at Steam's connection layer, before any message is delivered, on both sides. If the IDs were right, the most likely cause is that Steam's relay network was cold: P2P through Steam needs relay access, which takes several seconds to start the first time, and the loader only asked for networking when F9 was pressed.

## Next: Probe 5-0B
- Start Steam's relay network as soon as Steam is up (testers with a partner set), and wait for it before the first message.
- Log Steam's end reason and its own text (addresses scrubbed), each tester's own masked ID, and UTC times.
- Up to 3 attempts per F9; close sessions at the end.
- A **connection test in the Workbench before the game** (same code, `native/linktest`), and a **link light**: in the Workbench, and as a small always-on-top window with sounds in the game.
- Load markers: count page faults too (the game maps its files), lower thresholds, log busy-window peaks for tuning.
