# Exe analysis: facts from Ghidra
Author: TrueMan (analysis), Claude (write-up) · Date: 2026-12-05 · Game build: 1.0.15.4 (Steam, `mgsvtpp.exe`) · Status: Ongoing

Facts only, per [ADR 0023](../Lexicon/decisions/0023-code-analysis-with-ghidra.md): addresses, names, sizes and plain descriptions. The exe, the Ghidra project and any decompiled code stay on the analyst's computer. Addresses are absolute (load address `0x140000000`, fixed).

See also [mgo-and-fob-network.md](mgo-and-fob-network.md) for the same kind of facts on `mgsvmgo.exe` (the MGO3 program).

## Question
Where in our build are the player, camera and session code, and can the wiki's 1.0.15.3 addresses ([prior art](prior-art/mgsv-modding-wiki.md)) be reused?

## Findings

### Sections (confirmed)
| Section | Range | Access | Ghidra functions | Byte entropy |
|---|---|---|---|---|
| `.xtext` | `140001000`–`14208cfff` (33 MB) | r-x | 109,376 | 6.49 |
| `.edata` | `14208d000`–`1429e2fff` | r-- | 0 | 5.10 |
| `.data2` | `1429e3000`–`142ca3fff` | rw- | 0 | 3.58 |
| `.xdata` | `142f03000`–`149e77dff` (114 MB) | rwx | 25,299 | 6.69 |
| `.ecode` | `149e7f000`–`14a01cfff` | r-- | 0 | 7.03 |

- `.xdata` is plain machine code on disk, not packed or encrypted: its entropy matches `.xtext`, and Ghidra found 25,299 functions in it. The network code the wiki names lives there. (confirmed)
- The player-state pages found by Probe 6-0B (`+0x2bb0000`–`+0x2bb3000`, `+0x2b99000`) and the position candidate `+0x2bc34c4` fall in `.data2`. (confirmed)
- Lua 5.1.5 is built in. (confirmed)

### The wiki's addresses do not fit 1.0.15.4 (confirmed)
None of the 10 addresses checked starts a function in our exe. Those in `.xtext` land part-way inside other functions; those in `.xdata` land on instructions or undefined bytes. The code has moved between versions, so things are found by their strings and references, not by the wiki's addresses. The wiki's names still say what to look for.

### Session controls exposed to Lua (confirmed)
One function, `140a1b2e0`, registers the session library for Lua. Name → function:

| Lua name | Function | Size |
|---|---|---|
| `GetSessionMemberCount` | `140a1b0a0` | 65 bytes |
| `GetSessionMemberId` | `140a1b0f0` | 78 bytes |
| `IsHost` | `140a1b1e0` | 66 bytes |
| `IsSessionConnect` | `140a1b280` | 84 bytes |
| `CloseSession` | `140a1a710` | 113 bytes |
| `SessionDisconnectPreparingMembers` | `140a1b580` | 44 bytes |
| `SessionEnableAccept` | `140a1b5b0` | 64 bytes |
| `SetTimeOut` | `140a1b6c0` | 149 bytes |
| `StartNetSynchronizer`, `SyncedExecute`, `EnableMultiPlaySession` | `141c658e0` | **3 bytes** |

- The session functions are short wrappers (2 to 4 calls each) that hand on to session code elsewhere; nothing in the exe calls them directly, only Lua through the table. (confirmed)
- **`StartNetSynchronizer`, `SyncedExecute` and `EnableMultiPlaySession` do nothing when called from Lua:** all three point to a 3-byte, 2-instruction function that calls nothing and is shared by 20 callers, a do-nothing placeholder. (confirmed) This closes the *Lua* door only: the game's own online play (FOB) still runs its synchronizers from native code, so the session and sync code itself is in the exe and may be usable later. (likely)
- The same table also holds FOB server functions; noted only, not used (nothing touches Konami online services).

### Leads by name (confirmed: string and the function that uses it)
- Player: `GetLocalPlayerIndex` / `PlayerInfo` → `140554b80`; `PlayerStatus` → `140554650`; `IsPlayerAndLocal` → `141fead00`; `IsPlayerAndHost` → `141fead90`; `Player2` used by `1409ba700` and `1409bad80`.
- Camera: `CameraSelector` → `140438970`, `140438fe0`; `GetCameraDirection` → `14043aa70`; `DumpActiveCamera` → `140438550`.
- Sync: `Vehicle Synchronizer` → `140990a40`, `Soldier Synchronizer` → `1409f8aa0`, `Corpse Synchronizer` → `1409f9a10`, `GameCoreSynchronizer` → `140bf3640`.

### Who touches the player pages (Joref, confirmed)
- A static search finds no real code that names the player pages directly: the hits come from bytes in `.xdata` that Ghidra did not turn into functions, and they point at uneven addresses where no float can start. So the game reaches the player through a pointer (a stored address), and only a run can tie code to the position. Probe 6-2A does this with the processor's own watch.
- **Camera:** the camera selector (`140438fe0`), the active-camera dump (`140438550`) and the camera direction (`14043aa70`) read and write fixed places in one page: `142ba1670`, `142ba17a8` (read and written by two of them), `142ba17e0`, `142ba1918`. They may be live camera data or one-time setup values; Probe 6-2A watches them in every run. (likely camera globals, role unknown)
- **Local player:** `GetLocalPlayerIndex` / `PlayerInfo` (`140554b80`) reads `142b49330`. Also watched in 6-2A. (likely)
- The camera page lies about 130 KB before the position candidate, in the same stretch of `.data2` as the 6-0B moving pages: the game seems to keep player and camera state close together. (confirmed for the addresses, the reading is likely)

## What this means for us
- The game's own multiplayer sync cannot be started from Lua: those entry points are empty in this build. Our own link (Packline, ADR 0023 route) stays the way; the native session and synchronizer code is worth mapping, both for facts (which objects the game kept in step) and as a possible later shortcut.
- Session wrappers and synchronizer code can be read for facts (what a member, a host, a synced object is), but the wiki map has to be redone for 1.0.15.4.
- Next: the writer and reader places from Probe 6-2A lead to the player's update code; then the Lua commands that move objects (for a Probe 7 stand-in) and the fields the game's own synchronizers carry.

## Background
- Kojima, 28 November 2014: the Mother Base battle shown at Gamescom was "one of the online elements in MAIN STORY that players can sneak in MB together", not MGO ([report](https://gamerheadlines.com/infiltrating-someones-mother-base-is-not-part-of-metal-gear-online-hideo-kojima-confirms/)). Campaign co-op did not ship; that it was planned and partly built is a community claim without a primary source.

## Sources
- Ghidra 12 analysis of the lead's `mgsvtpp.exe` 1.0.15.4, scripts JoFacts, Jocheck (wiki check, Lua bindings), Joxcheck (sections, sizes) and Joref (references to the player pages, globals of the player and camera functions), 2026-12-05. Scripts and output stay local.
- [MGSV Modding Wiki notes](prior-art/mgsv-modding-wiki.md) for the 1.0.15.3 names.
