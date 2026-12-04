# Test run 5: mapping (Probe 4-0A)

Date: 2026-12-04 · Tester: first outside tester · Kit: Probe 4-0A (Workbench 0.4.0, loader 0.0.6) · Windows x86_64, NVIDIA GPU · Session about 19 minutes, still running at report time · Map made with `tools/probe_map.py`

## Headline: Steam's modern networking works from inside the game (R13 step 2, Windows: PASS)
| Interface (looked up from the game's own `steam_api64.dll`) | Result |
|---|---|
| `SteamNetworkingMessages002` | **available** |
| `SteamNetworkingSockets012` | **available** |
| `SteamNetworkingUtils004` | **available** |
| `SteamNetworking006` (old peer-to-peer) | available |
| `SteamUser023`, `SteamFriends017`, `SteamUtils010` | available |
| `SteamMatchmaking009` | NULL: **our typo**. The real name is `SteamMatchMaking009` (capital M); Steam itself logged `Missing interface adapter for SteamMatchmaking009`, the first debug line the game process has ever produced |

The current Steam client hands its newest networking interfaces to code inside the 2015 game. This is the precondition for ADR 0003's Steam-based transport (relayed connections, NAT traversal, no ports to open). Next: send a message between two machines (R13 step 3) and repeat on Proton.

## How the game is built
- **Executable layout is not a plain compiler layout.** 13 sections, including `.xtext` (33 MB, code), `.xdata` (114 MB, **read-write-execute**), `.ecode`, `.edata`, `.trace`, `.impdata`; the entry point is at `+0x69b5f80`, inside `.xdata`; TLS callbacks are present. This is typical of a wrapped or protected executable whose code is unpacked at run time. **Consequence for reverse engineering:** the file on disk is not the code that runs; offsets must be studied on the running process (on the developer's own machine, nothing committed).
- **Imports by purpose:** networking (WinSock 30 functions, WinHTTP 12, WinINet 7, IP Helper 1), Steam 13, graphics (D3D11, DXGI), audio (WinMM, MSACM; XAudio 2.7 loaded at run time), input (DirectInput, XInput, HID), media (Media Foundation), runtime (MSVC 2012: `MSVCP110`, `MSVCR110`).
- **Steam use by the game itself:** `SteamAPI_Init`, callbacks and call results, `SteamUser`, `SteamUserStats`, `SteamUtils`, `SteamFriends`, `SteamRemoteStorage`, `SteamApps`, and the old `SteamNetworking`. **No `SteamMatchmaking`:** the game does not use Steam lobbies.
- **Its own network stack:** WinSock ordinals include `socket`, `bind`, `listen`, `accept`, `connect`, `send`/`recv`, `sendto`/`recvfrom`, `select` and event-based I/O: TCP and UDP, client and server. With WinHTTP and WinINet for web requests. About 20 s after start, TLS modules (`schannel`, `ncrypt`) load: the game makes a secure web connection at boot.

## Behaviour over time
| Time | What happens |
|---|---|
| 0 s | 7 threads (the entry thread, the Windows thread pool, our loader); 159 MB |
| 10 s | **About 100 threads**: 43 NVIDIA driver, 31 started through the MSVC 2012 runtime (the engine's worker pool), 3 started directly in game code (`mgsvtpp.exe+0x3ce3e0`, `+0x35c8e0`, `+0x39a7d0`), plus audio (XAudio 2.7), DXGI, input. 40 Windows/driver DLLs load (audio, input, NVIDIA, network config) |
| 20 s | TLS/web modules load (game contacts a web service) |
| 40 s | Steam client thread appears |
| 1-19 min | Stable around 97-101 threads; working set grows 1.2 → 1.7 GB, private memory 4.7 → 6.0 GB, then flat. 0 faults |

## Gaps in this run
- **No markers:** `Ctrl+Alt+M` was never registered (0 marks). Either not pressed or not working on this keyboard; the timeline cannot be matched to loading screens yet.
- Report made while the game was running again (no `game closing`, no previous-session log).

## Next probe (proposed: 4-1A, a deeper pass of the same mapping)
1. Correct the matchmaking lookup (`SteamMatchMaking009`, `SteamMatchMakingServers002`).
2. Thread **names**: the engine may name its threads (Windows thread descriptions, or the debugger naming exception the loader can see without hooks). Names turn "31 runtime workers" into a real map.
3. Network **shape**, passively from Windows' own tables: which TCP/UDP ports the game opens and listens on, and the kinds of endpoints it talks to (no remote addresses kept beyond a coarse category, for players' privacy).
4. **Audible marker:** a short beep when `Ctrl+Alt+M` registers, plus a second key (`F10`) for keyboards where the first fails.
5. Workbench: detect a running game and ask the tester to quit before reporting.
