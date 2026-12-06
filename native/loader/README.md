# Loader (0.1.0): first stage, crash watch, mapping, link test

Status: runs in the real game on Windows (test run 1); Proton pending · Contracts C04, C05 · Research R2, R3, R13 (first evidence)

**Only in The Phantom Pain (0.0.5):** Metal Gear Online (`mgsvmgo.exe`) shares the folder and loads the same DLL. In any process other than `mgsvtpp.exe` the loader stays dormant: it only forwards DirectInput calls, with no log, handlers or dumps (HP-POL-003).

A `dinput8.dll` proxy, written from scratch with the Windows API only. Windows loads it from the game folder when MGSV starts. It changes nothing in the game: it passes every DirectInput call to the real system `dinput8.dll` and writes `JointOps\jointops.log` next to `mgsvtpp.exe` with:

| Line | Answers |
|---|---|
| `platform:` | Windows, or Wine/Proton with its version |
| `game executable`, `file version`, `size`, `sha256` | Which build this is. Build 1.0.15.4 is pinned (`085c2f82…`, from [test run 1](../../research/test-runs/2026-12-03-windows-1.md)); JO_Workbench writes it into `jointops.ini` |
| `build check:` | PASS or FAIL against `JointOps\jointops.ini` `[game] sha256=`. Until a hash is pinned it only logs |
| `steam:` lines | When `steam_api64.dll` loads, its version, and which Steam exports it offers. First evidence for R13 (Steam networking from the game) |
| `game called DirectInput8Create` | The proxy is really in the input path |
| `module:` lines | Every DLL loaded, with base address and size, so crash offsets can be matched |
| `crash:` lines | First 5 faults (first chance: the game may still handle them): code, `module+offset`, read/write address, registers, 32-frame stack walk. `crash: UNHANDLED` when nothing handled it and the game is going down (0.0.4) |
| `map:` lines (0.0.6) | Layout of `mgsvtpp.exe`: sections, TLS callbacks, every imported DLL and function (Windows and Steam API names) |
| `threads (…)` | New threads grouped by start address (`module+offset`) and ended ones, at start, every 10 s and at each marker |
| `modules (…)` | DLLs loaded or unloaded since the last look |
| `memory (…)` | Working set, private bytes, peak, handles, threads: at start, every minute, at each marker |
| `MARK n (tester)` | The tester pressed F10 or Ctrl+Alt+M (0.0.7: a beep confirms); lines up the timeline with what they were doing |
| `thread name (…)` | 0.0.7: names the game gives its threads, from Windows thread descriptions or the Visual C++ thread-naming exception (seen by the exception watcher, no hooks) |
| `net (…)` | 0.0.7: the process's own TCP/UDP sockets from Windows' connection tables, when they change: listening ports, local UDP ports, and outgoing connections as `category:port`. Remote addresses are only ever written as a category (loopback, private, link-local, carrier-nat, public) |
| `LOAD n start/end (auto)` | 0.0.8: loading screens found from the process's disk reads and memory growth, with duration and MB read. 0.0.9 also counts page faults (the game maps its files into memory) and uses lower thresholds |
| `activity (10 s): …` | 0.0.9: the busiest second of each busy 10 s window (reads, memory growth, page faults), to tune the load thresholds |
| `link: you are …; warming up Steam's relays` | 0.0.11: 60 s after Steam is up, not at once (an early relay query crashed the game under Proton, test run 9); the relay status is not polled while idle |
| `link: QUALITY …` | 0.1.0, Probe 5-1A: once linked, 25 unreliable 128-byte updates a second for 2 minutes on channel 8. The line gives sent, received, % lost, out of order, duplicates and jitter (from arrival-time changes, no clock sync needed). The link runs on its own thread every 4 ms. A 30 s first-connection window, retries while looking, the partner's loader version (a warning if it differs). **Automatic link:** about 70 s after Steam is up, it starts by itself and looks for 5 minutes (`[link] auto=0` turns it off); F9 looks for 90 s |
| `link: no partner set …` | 0.0.12: F9 that cannot start shows why in the link window for 8 s (NO PARTNER SET, WRONG GAME BUILD, NOT READY); the partner is read again on every F9 |
| `display: …` | 0.0.10: how the game shows itself (exclusive fullscreen, borderless or windowed), its size, the screen and its scaling; logged again when it changes |
| `chat: …`, `probe6: verdict player object …`, `probe6: verdict facing (player object …)`, `probe6: verdict pointer: …`, `link: QUALITY cut short …` | 0.8.0, Probe 6-2C: the position is read from the game's player object (found from the position code's registers, 2 s quietly after the first load and after loads; [jo_player.h](jo_player.h)), a direction in it is checked with TURN AROUND ON THE SPOT, and the exe is searched for a fixed pointer to it. Partner chat ([jo_chat.h](jo_chat.h)): T opens it, Enter sends, Esc closes; channel 10 of the link; only counts are logged, never text. Long HUD text shrinks or rolls. A stopped or restarted link test says cut short |
| `reset (F6) …`, `link: F9: cancelled by the tester` | 0.6.1: F6 resets the in-game tests (routine, watch, verdicts, live position, a running link test); F9 cancels a running link test. The HUD gets a splash, keeps the controls up (hidden: `Show HUD F7`), runs at up to 60 frames a second while something moves |
| `hud: ready …`, `hud: start-up banner …`, `hud: hidden/shown` | 0.6.0: the probe HUD ([jo_hud.h](jo_hud.h), [docs/probe-overlay.md](../../docs/probe-overlay.md)) replaces the link window: a start-up banner with the checks, the prompt at the top (routine, watch, link test, notices, F8), steps and verdicts with an event log on the left, the keys on the right; four small windows of our own on the game's window, scaled with its height, never taking clicks or focus. F7 (`hud_hide_key`) hides it; `[overlay] hud_motion=0`, `hud_opacity=` change it; `corner=` is gone. Previews without Windows: `tools/overlay_preview/hud.sh` |
| `link: window ready …` | 0.0.10 to 0.5.0: the link window, drawn by [ov_render.h](ov_render.h) (smooth edges, our fonts, see-through, scaled per monitor) and its sounds ([assets](assets/README.md)). F9 and F10 count only while the game is in front; with a failed build check F9 stays off |
| `crash: deleted … old crash dumps` | 0.0.10: only the newest 5 dumps are kept. Dumps are written by a standby thread (also for stack overflows), and stack walks use Windows' unwind tables instead of loading symbols |
| `log: 50 MB reached` | 0.0.10: the log stops at 50 MB and the debug log at 20 MB |
| `clock: …` | 0.0.9: the current UTC time and the log's UTC offset, so two testers' logs line up |
| `memory step`, `focus:` | 0.0.8: working set changes over 200 MB in 5 s; the game window going to the background or front |
| `link: …` | 0.0.9, Probe 5-0B: the link test, shared with the Workbench's connection test ([jo_link.h](jo_link.h), [../linktest](../linktest/linktest.cpp)). Steam's relay network is started when Steam is up (testers with a partner set only); the reason and Steam's own text when a session fails (addresses scrubbed); up to 3 attempts; both testers' masked IDs; UTC times; a small always-on-top, click-through status window and sounds (`[overlay] show=0`, `sound=0` in `jointops.ini` switch them off); `JointOps\link-status.txt` for the Workbench's light. |
| `handshake …` | 0.0.8, Probe 5-0A: after F9 with a partner set, 60 s of small reliable messages on channel 7 through `SteamNetworkingMessages002`; state, ping, quality and relayed/direct every 5 s; a `RESULT` line with round-trip times. Steam IDs masked, no IP addresses. Declarations from Valve's open-source GameNetworkingSockets ([third_party/gns](third_party/gns/), BSD-3) |
| `steam: interface …` (0.0.6-0.0.7) | R13 step 2: whether Steam hands out `SteamNetworkingMessages002`, `SteamNetworkingSockets012`, `SteamNetworkingUtils004` and others to code in the game (looked up 30 s after Steam is up; nothing is sent) |
| `crash handler:` | Whether the game had its own top-level crash handler; ours chains to it |
| `alive:` lines | Every minute: shows how long the game ran when it ends without a `game closing` line |

Also written:
- `JointOps\jointops-debug.log`: the game's own `OutputDebugString` messages, captured without hooking (capped at 20,000 lines).
- `JointOps\fault-<time>.dmp`: minidump of the first fault (first chance, may be harmless); `crash-<time>.dmp`: minidump of an unhandled crash. Both open in WinDbg, Visual Studio or Ghidra on the user's machine. Never committed: it holds game memory.

The watcher only observes. It returns control to the game's own handlers, so the game behaves (and crashes) exactly as without it.

One exception since 0.10.0 (Probe 6-2E): while the partner chat is open, the game's `GetRawInputData` import is wrapped (keys come back as releases, mouse moves as zero) and the `xinput1_3.dll` stand-in blanks the pad, so Snake stops while you type. On Proton the chat also takes window focus and gives it back on close. `[chat] block_input=0` and `[chat] focus=0` in `jointops.ini` switch these off.

## Build
```
./build.sh        # needs g++-mingw-w64-x86-64; writes out/dinput8.dll and prints its exports
```

## Install and run
1. Back up any `dinput8.dll` already in the game folder (Infinite Heaven's IHHook uses the same name).
2. Copy `out/dinput8.dll` into the folder that holds `mgsvtpp.exe`.
3. Linux (Proton) only: Steam → MGSV → Properties → Launch Options: `WINEDLLOVERRIDES="dinput8=n,b" %command%`
4. Start the game, reach the title screen, wait 30 seconds, quit.
5. Send `JointOps/jointops.log` to the project.

To remove it, delete `dinput8.dll` and the `JointOps` folder, and restore the backup.

## Reading a report
`python3 tools/probe_map.py <report.zip> --out map.md` turns a report's logs into a map: layout, imports by purpose, the Steam probe, threads at start and a timeline with the tester's markers.

## Third-player investigation (C19)
To see why the engine fails when a third player is added: run with this loader plus `PROTON_LOG=1 WINEDEBUG=+seh,+loaddll` on Linux, reproduce the two-player FOB-path session, attempt the third, and send `jointops.log`, `jointops-debug.log`, the `.dmp` and `~/steam-287700.log`. A crash gives `module+offset` to study offline; a clean refusal ("failed to start") shows up in the debug log and needs session-layer logging (next stage).

## Next stage
R13 step 2 (networking interfaces by version string) and session-layer logging (who joins, slot counts, refusals), then: refuse to activate on any other build, and the IHHook plugin build of the same code (ADR 0004).
