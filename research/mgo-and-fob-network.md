# MGO3 and FOB: what is known about the game's own network side
Author: TrueMan (analysis in Ghidra), Claude (AI agent, write-up) · Date: 2026-12-08 · Game build: TPP 1.0.15.4; MGO3 `mgsvmgo.exe` 1.1.2.8 (the lead's Steam copy, SHA-256 `f9a1c190…47d4`) · Status: desk research plus a static read of the lead's own copy (facts only)

Facts only, in our own words, per [ADR 0023](../Lexicon/decisions/0023-code-analysis-with-ghidra.md). The exe, the Ghidra project and anything decompiled stay on the analyst's computer. Nothing was run: `mgsvmgo.exe` was never started, with or without our loader, so nothing touched Konami's online services (rule 3). The engine-side detail from the wiki (session class, synchronizers, send cap) is in [prior-art/mgsv-modding-wiki.md](prior-art/mgsv-modding-wiki.md).

**Policy note:** ADR 0023 names `mgsvtpp.exe` only. Reading `mgsvmgo.exe` was done by the lead on the lead's own copy. An amendment to the ADR is proposed and not yet written (open question 5).

## Question
Can the game's own multiplayer code (FOB in our exe, MGO3 in its own exe) tell us how the engine holds several live players, and how much of it is worth reading?

## Findings

### MGO3 as a product (confirmed, several public sources)
- MGO3 is the multiplayer part of MGSV. It supports 16 players on PC, PS4 and Xbox One, and 12 on PS3 and Xbox 360. CERT/CC describes it as 8 against 8.
- On PC it is a separate program, `mgsvmgo.exe`, not the `mgsvtpp.exe` we load into. It launched on Steam on 2016-01-19.
- It uses Steam Matchmaking lobbies. The lobby carries fields set by the host, for example a count of kicked players followed by one Steam ID entry per kicked player.

### The 2026 lobby flaw (confirmed, CERT/CC VU#728712, CVE-2026-19874)
- Version 1.1.2.8 did not check the kicked-player count from the lobby against the size of its fixed buffer. A lobby host could write past the buffer on every client that joined and reach code execution. Host power passes to another player when the host leaves, so one bad host could reach a whole match.
- Version 1.1.2.9 fixed it and raised the server and lobby version numbers (15 to 16 and 150 to 160), so older clients cannot join.
- CERT/CC states that the binary has Denuvo-protected regions with read-write-execute permission.

### The file as shipped (confirmed, read-only look on 2026-12-08)
| Item | MGO3 `mgsvmgo.exe` | TPP `mgsvtpp.exe` (from [exe-analysis.md](exe-analysis.md)) |
|---|---|---|
| Size on disk | 155,560,448 bytes | not recorded here |
| Image base | `0x140000000` | `0x140000000` |
| Sections | 13, with disguised names | 5 big ones |
| Main code section | `.debug$P`, `140001000`, 23 MB, r-x, entropy 6.49, **83,967** functions | `.xtext`, 33 MB, r-x, entropy 6.49, 109,376 functions |
| Second code section | `.idata`, `1422b4000`, 119 MB, rwx, entropy 6.64, **25,701** functions | `.xdata`, 114 MB, rwx, entropy 6.69, 25,299 functions |
| Small encrypted-looking section | `.sxdata`, 160 KB, entropy 7.85, 0 functions | `.ecode`, 1.6 MB, entropy 7.03, 0 functions |
| Total functions | **109,668** | 134,675 |

- Section names are disguised: `.debug$P` and `.idata` hold code. The read-only data section holding the game's text strings is `.tls$` (`1416f0000` to `141e18000`, 7.5 MB).
- Both code sections are plain machine code on disk (entropy well below 7.2) and Ghidra recognised functions in them. Whether some functions are virtualised is unknown; function recognition does not prove otherwise.
- **Function names are stripped** (no function name matches any of our keywords). Names survive only as text strings. Every lead below comes from strings and who references them.
- The second code section has the same size and function count as TPP's. The first is about three quarters of TPP's.

### What the text strings show (confirmed present; meaning is our reading)
676 keyword hits in the first report, 983 unique keyword strings in the second. Grouped:

| Group | Names found (short list) | What it tells us |
|---|---|---|
| Lobby fields | `lobby_type`, `max_player_num`, `owner_player_id`, `wormhole_player_id`, `kick_num`, `kicked_id`, `player_info`, `chimera_slot` | Matches the CERT/CC description; `kick_num` is referenced from 6 different functions |
| Konami server commands | `CMD_AUTH_STEAMTICKET`, `CMD_GET_PLAYERLIST`, `CMD_CREATE_PLAYER`, `CMD_SET_CURRENTPLAYER`, `CMD_UPDATE_SESSION`, `CMD_SYNC_LOADOUT`, `CMD_SYNC_RESOURCE`, `CMD_SYNC_SOLDIER_BIN`, `CMD_SYNC_MOTHER_BASE`, `CMD_SYNC_EMBLEM`, `CMD_SYNC_RESET`, `session_key`, `session_crypto` | MGO leans on Konami's servers for login, player lists and loadouts. Out of bounds for us (rule 3); context only |
| Steam use | `SteamAPI_Init`, `SteamAPI_RunCallbacks`, callback register calls, `SteamMatchmaking`, `SteamNetworking`, `SteamClient015`, `SteamUser017`, `STEAMAPPS_INTERFACE_VERSION006`, `steam_api64.dll` | The game loads the Steam DLL and looks up each function by name, and asks for interfaces by version string. Useful for [steam-interfaces.md](steam-interfaces.md) (R13) |
| Session functions (Lua) | `StartNetSynchronizer`, `EnableMultiPlaySession`, `SessionEnableAccept`, `GetSessionMemberCount`, `GetSessionMemberId`, `IsSessionConnect`, `CloseSession`, `SessionDisconnectPreparingMembers`, `SyncedExecute`, `SyncedExecuteSessionIndex` | Same bindings that [exe-analysis.md](exe-analysis.md) lists for TPP |
| Sync machinery | `NtMemberSyncActivator`, `NtMemberSyncInstance`, `SyncFactory2`, `SyncInstance`, `SyncRouteManager`, `SyncType`, `SyncUniqueId`, `GameCoreSynchronizer`, `Vehicle Synchronizer`, `JoinNewClientSyncRequest`, `IsJoinNewClientSynced`, `StartSyncControl`, `RegistSyncUniqueIdTable`, `CLIENT_SYNC_TYPE_ALL / SELF / SELF_AND_BUDDY / TEAM`, `PEER_ALL`, `PEER_LOCAL` | There is a join-late sync request, sync types by audience (all, self, self and buddy, team), and peers addressed as all or local |
| Player lookup and spawn | `GetPlayerByInstanceIndex`, `GetPlayerBySessionIndex`, `GetLocalPlayerIndex`, `GetLocalPlayerSessionIndex`, `GetAllActivePlayers`, `SpawnUsingPlayer`, `DespawnPlayer`, `DespawnAllPlayers`, `SetEnabledToSpawnPlayers`, `PlayerCreate`, `OnPlayerConnect`, `OnPlayerDisconnect`, `OnPlayerSpawn`, `OnPlayerRespawn` | Two different player numbers exist: an **instance index** and a **session index**. Players can be spawned and despawned by script |
| Player types and blocks | `GAME_OBJECT_TYPE_PLAYER2`, `TppPlayer2`, `TppPlayer2InstanceSettings`, `Player2InstanceBlock`, `Player2NewInstanceBlock`, `Player2BlockController`, `MGOPlayer`, `MgoGameObject`, `TppMpPlayerInfo`, `TppMpTeamInfo`, `GHOST_PLAYER`, `EquipGhost*BlockGroup`, `MultiPlayer`, `MultiPlayer System`, `networkPlayer` | Player resources are built per instance; there are separate MGO player and "ghost player" names. What a ghost player is, is unknown |
| Teams | `team_1_player_1_gamertag` to `team_2_player_8_gamertag` (8 names per team), `SetPlayerTeam`, `GetMaxPlayerCountByTeamIndex`, `TryTeamAssignment` | The 8 against 8 layout shows in the data |
| Dedicated host | `IsDedicatedHost`, `IsDedicatedHostRoom`, `WillBeHost`, `isGameplayHost`, `pl_is_dedicated_host`, `Host only function!` | MGO supports a host that does not play |
| Error texts | `Unexpected peer type received.`, `SendSignal - invalid peer id for type SESSIONID - should be player id via GameObjectIdCode`, `Invalid player index provided.` | Messages are addressed to a peer type; a session id as a player id is treated as an error |

### Who references the key strings (confirmed; addresses are MGO 1.1.2.8)
All hits are in the first code section (`.debug$P`); none are in the second. Addresses are function starts, sizes in bytes.

| String | Function (size, callers) | Note |
|---|---|---|
| `MultiPlayer`, `MultiPlayer System`, `Player System`, `TppPlayer`, `Vehicle Synchronizer` | `1406ff290` (3,748, 2) | One function holds all five. Likely a set-up function for game-object systems; the strings look like system or memory labels. Unconfirmed |
| `GHOST_PLAYER` | `140701050` (3,724, 2) | Sits right next to the function above |
| `StartNetSynchronizer`, `EnableMultiPlaySession`, `SessionEnableAccept`, `GetSessionMemberCount` | `140701ff0` (379, 2) | Four session calls in one small function; looks like registration of the Lua session bindings |
| `GAME_OBJECT_TYPE_PLAYER2` | `140741960` (858, 2), plus one data reference at `141e76c10` | The data reference is in a table, not in code |
| `networkPlayer` | `140747830` (1,780, 2) | Two references |
| `TppPlayer2InstanceSettings` | `140753500` (757, 2) | |
| `Player2InstanceBlock`, `Player2NewInstanceBlock` | `1416a09b0`, `1416a09e0` (33 each, 2) | Tiny; likely simple name getters |
| `max_player_num` | `1405a8a30` (894, 2) | Two references in one function |
| `GetLocalPlayerIndex` | `140302db0` (206, 2) | |
| `playerIndex` | `1402f5090` (401, 3) | |
| `IsPlayerAndHost`, `IsPlayerAndLocal` | `141685010`, `141684f80` (33 each, 2) | Tiny trap-check callbacks |
| `kick_num` | `1405d8800`, `1405d4aa0`, `1405d4140`, `1405a6750`, `1405a5d80`, `1405a2980` | Six functions; the flaw lived in one of them and 1.1.2.9 fixed it |
| `playerLocator`, `playerInstanceName` | `140501490` (1,002), `140361640` (1,025) | Mission data names for the player |

References from code to a string often come through a table that code reads later, so a "not in a function" or tiny-function result is a pointer to the next step, not an answer.

## What this means for us
1. **The file is readable.** Both code sections have functions, so the MGO build can be studied the same way as TPP. This answers the Denuvo worry for static reading at function level. It does not tell us whether parts are virtualised.
2. **Two player numbers.** An instance index and a session index exist in the engine. Our slot design (host-assigned slots) should say which one it means and how Packline's slot maps to each.
3. **Players are spawned and despawned by script, and built per instance.** That supports the idea that a second live player object can exist, but it is not proof for single-player missions in TPP. The route scan on the lead's PC is still the test.
4. **Sync by audience and a late-join request exist.** For the Events lane: the engine already separates "all", "self", "self and buddy" and "team", and has a request for a client that joins late.
5. **Steam interface versions.** The game asks for `SteamClient015` and `SteamUser017`, which is useful for R13.
6. **Validate everything that arrives.** The 2026 flaw is the reason. A count from the wire is checked against a fixed maximum before it sizes anything (Packline already does this; HELLO/WELCOME must too). A host is not trusted by default.

## Open questions
1. Which of these strings and functions also exist in `mgsvtpp.exe`? The same script (Rummage2) run on the TPP project, then a list difference, answers this. It tells us whether the 16-player player code is in our exe.
2. What `1406ff290`, `140701050` and `140741960` do. Next step is a plain-words note per function, never code.
3. The value behind `max_player_num` and the session peer limit (the wiki mentions game-socket counts up to 140).
4. What a "ghost player" is.
5. ADR 0023 amendment for `mgsvmgo.exe` (same rules: stays local, facts only, never run, no bypass of protection). Needs the lead's go.

## Evidence and method
- Section table: a read-only Python script on a read-only copy of the Steam file. Function counts, strings and references: Ghidra 12.1.3 (Flatpak) on the lead's computer, two small read-only scripts that write names, addresses and counts only (Rummage1, Rummage2; kept local).
- The full list of 983 keyword strings stays on the analyst's computer. This note keeps the grouped short list above.
- No code, decompiled text, game assets or dumps are in this repository.

## Sources
- [CERT/CC VU#728712](https://kb.cert.org/vuls/id/728712), 2026-08-24: the flaw, versions, fix, Denuvo remark, 8 against 8.
- [Cybernews, 2026-08-25](https://cybernews.com/security/metal-gear-online-3-critical-rce-vulnerability/): same flaw, press summary.
- [Metal Gear Informer, 2015-04-21](https://www.metalgearinformer.com/metal-gear-online-will-support-16-players-on-ps4-xbox-one-and-pc-12-on-ps3-and-xbox-360/) and [Konami PC launch, 2016-01-19](https://konami.com/games/us/en/topics/76): player counts, PC launch.
- [MGSV Modding Wiki, Network](https://mgsvmodding.wiki/Network/): engine session layer (no licence found; read for understanding only).
- Our own read of the lead's `mgsvmgo.exe`, 2026-12-08 (this note).
