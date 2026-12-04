# Test run 11: first link between two players' games (Probe 5-0C, fixed build 0.8.2)

Date: 2026-12-04 · Testers: project lead (Portugal, Linux, Bazzite, Proton) and SHAK (India, Windows) · Kit: Probe 5-0C, Workbench 0.8.2, loader 0.0.12 · Both in borderless mode · Both sessions ended cleanly, 0 faults · Previous run: [test run 10](2026-12-04-windows-proton-link-1.md)

## Result: the games talked (R13 step 3 answered)
Two copies of The Phantom Pain, one on Windows and one on Linux through Proton, exchanged messages through Steam (`SteamNetworkingMessages002`) from inside the game process. They pressed F9 together on a countdown and ran three tests in a row: **every test connected**.

| Test (UTC) | Lead (Proton) | SHAK (Windows) | Route |
|---|---|---|---|
| 1 · 23:02–23:04 | Connected on attempt 3: 18 round trips, min 200 ms | Connected (his second F9): 17 round trips, min 201 ms | Steam relay **mad** (Madrid) |
| 2 · 23:04–23:06 | Connected on attempt 2: 27 round trips, min 200 ms, avg 375 ms | 29 round trips, min 201 ms, avg 399 ms | Steam relay **lhr** (London) |
| 3 · 23:06–23:07 | Connected: 26 round trips | 26 round trips, min 201 ms, avg 317 ms | Relayed |

- **Steam's own ping: 166–216 ms**, steady, with connection quality 1.00 on both ends once settled. For Portugal ↔ India through a relay, that is about what physics allows.
- **Our round trip:** minimum 200 ms. It includes up to 100 ms of our own polling on each side (both loaders check for messages every 100 ms). The average is pulled up by the first messages of each test, which waited in Steam's queue while the session formed (up to 8.4 s for test 1).
- **Relayed, not direct:** Steam chose its relay network every time. No addresses were exchanged or logged.
- The link window showed **LINK CONFIRMED** in the game (lead's screenshot), and the sounds played.

## What the logs teach
- **Connecting takes two sides at once.** An attempt in which only one side is trying ends after about 10 s with Steam's reason 5003 (*Timed out attempting to connect*). Steam's default first-connection timeout is 10 s. The lead's first attempt of each test also failed at once with *App did not respond; discarding*, which was left over from the previous test's session. The countdown is what made it work.
- **Proton ↔ Windows works:** Steam networking through Proton's bridge behaves like native Windows once the game has settled (the 0.0.11 warm-up delay).
- **Small reporting issues:**
  - The final RESULT line says "direct" when the session had already closed; the route seen during the test was relayed.
  - `link-status.txt` keeps the last failure reason after a success.
  - Both are cosmetic.

## Next
- **Probe 5-1A (deeper pass of the link):** what game traffic would feel like. Unreliable messages at 20–30 per second, the size of a player-state update, for 2 minutes. Measure loss, jitter and order, use a 30 s first-connection timeout so one side may start later, and keep both sides retrying so no countdown is needed.
- Fix the cosmetic RESULT and status issues in the same probe.
