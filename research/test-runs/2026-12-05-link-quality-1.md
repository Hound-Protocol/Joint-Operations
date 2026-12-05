# Test run 12: link quality with game-like traffic (Probe 5-1A)

Date: 2026-12-05 · Testers: project lead (Portugal, Linux, Bazzite, Proton) and SHAK (India, Windows) · Kit: Probe 5-1A, Workbench 0.9.0, loader 0.1.0 · Both borderless · Both sessions ended cleanly, 0 faults · Previous run: [test run 11](2026-12-04-windows-proton-link-2.md)

## Results
**Game-like traffic works:** 25 updates a second (128 bytes each, unreliable, about 3.2 KB/s each way) for 2 minutes, between Windows and Proton, through Steam's Madrid relay.

| Test (UTC) | Lead received (Proton) | SHAK received (Windows) | Steam ping | Round trip (min / avg) |
|---|---|---|---|---|
| 2 · 00:27–00:29 | 2988 of 2999, **0.4% lost**, 2 out of order, jitter 4.4 ms | 2999 of 2999, **0% lost**, jitter 10.2 ms | 148 ms | 152 / 191 ms |
| 3 · 00:29–00:31 | 2979 of 2999, **0.7% lost**, 2 out of order, jitter 5.5 ms | 2999 of 2999, **0% lost**, jitter 4.5 ms | 152 ms | 156 / 188 ms |

- **What this means for multiplayer:** about 150 ms of delay, under 1% loss and about 5 ms of jitter is a workable base for co-op. A game would smooth it with interpolation, and send important events (shots, damage) reliably. Loss went one way only (India → Portugal, arriving on Proton); with two tests we can't tell whether the cause is the route or Proton.
- **Our own measurement is now honest:** the round-trip minimum (about 152 ms) matches Steam's ping. In 5-0C, polling every 100 ms added about 50 ms; the 4 ms link thread removed that.
- **The automatic link worked on both sides:** each game started the test by itself about 70 s in, and the first connection took 1.5 s once both were looking.
- **Linux TEST CONNECTION through Proton worked:** the lead's Workbench connected to SHAK's game (already looking on its own) in 1 s. The two versions are compatible.

## Problems found
1. **A link that drops during the quality test is not noticed.** In test 1 the lead's quick Workbench test connected to SHAK's game, then finished. SHAK's game kept sending into the closed session for 2 minutes: 1741 send failures, and the numbers were meaningless. The lead's game then joined late and showed 74% loss. **Fix:** treat a session that stays down for 5 s as dropped and go back to looking (counters reset).
2. **Steam asserts when the Proton connection test exits.** After the result, signing out of Steam under Proton hit a "bad file descriptor" assert in Steam's client library, which wrote a crash dump and sent it to Valve (they discarded it). The test result was not affected. **Fix:** under Proton, end the test without the Steam sign-out call.
3. **F9 during a running test** only logs "already running": SHAK pressed it 8 times. **Fix:** show it in the window.
4. On exit, Steam's own library still says "sockets open" (SHAK's debug log). Harmless; it is Steam's message about its networking.

## Next
- Fixed build of 5-1A with fixes 1–3.
- Repeat with another pair (Windows ↔ Windows) to see whether the one-way loss follows Proton.
- After that: Probe 6, the read-only protection check (does the game's protection notice us reading memory?), the first step towards mapping game state.
