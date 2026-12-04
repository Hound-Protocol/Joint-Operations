# Test run 9: the lead's dry run on Proton (Probe 5-0C)

Date: 2026-12-04 · Tester: project lead · Kit: Probe 5-0C (Workbench 0.8.0, loader 0.0.10) · Linux x86_64, Bazzite, Proton (Wine 11.0), 1920x1080 at 100% · Two sessions: the first **crashed 9 s after start**, the second ran about 5 min and ended cleanly · Previous run: [test run 8](2026-12-04-proton-1.md)

## Results
| Question | Result |
|---|---|
| **Crash at start (session 1)** | **Caused by us.** 5 s after Steam was up, the loader's routine relay-status check (`ISteamNetworkingUtils::GetRelayNetworkStatus`, called from our worker thread) faulted inside Proton's Steam bridge `lsteamclient.dll+0x13740`, reading address `0xbeef`. It faulted twice, then the game closed. The same call had worked once 5 s earlier, and in session 2 it worked for minutes, starting from the same point after launch. In session 1 the game had not yet installed its own crash handler when we started, so it was earlier in its start-up. **Reading:** under Proton, Steam networking calls made very early in the game's start are unsafe. Windows testers were not affected (5-0A to 5-0C reports) |
| Link test (session 2) | Relays ready after 10 s (25 valid, 1 great, 7 good+). F9 ran three attempts. Each sat in *connecting* for about 10 s and ended with Steam's reason **5003, "Timed out attempting to connect"**. The partner was not running a test at the time, so this is the expected result for a lone test. The log said "the partner's session request arrived", which was wrong: Steam reports any open session that way, including our own |
| Link window and sounds | **Confirmed by the lead:** the window showed in the top-right during F9 on Proton (KDE desktop), and the sounds played |
| One-click update | **Confirmed:** UPDATE NOW downloaded, replaced and restarted the Workbench |
| Display mode | Borderless or fullscreen, covering the 1920x1080 screen at 100%. While alt-tabbed a 160x31 window was logged as "windowed": a minimised window, now ignored |
| Load markers | **Now work:** LOAD 1 (8 s) and LOAD 2 (13 s) from memory growth. Under Wine, file reads and page faults read 0, so memory growth is the only signal |
| F10 | 5 marks, foreground only |
| Report | The game folder showed as `/var~/...`: Bazzite's home is `/var/home/<user>` behind a `/home` link, and only the link was scrubbed |

## Fixed in Workbench 0.8.1 / loader 0.0.11 (`probe-5-0c-v0.8.1`)
- Relays are warmed 60 s after Steam is up, not at once. The relay status is not polled while idle, and during F9 it is asked twice a second instead of ten times.
- The link log says "Steam opened a session" instead of claiming the partner answered, and shows "not connected" instead of "direct" before a link exists.
- Minimised windows are not logged as a display mode.
- Reports scrub the real home path as well as its link.

## Next
- Proton testers update (UPDATE NOW) before any F9 test.
- If an early Steam call still crashes under Proton, the loader will skip the warm-up entirely on Wine.
