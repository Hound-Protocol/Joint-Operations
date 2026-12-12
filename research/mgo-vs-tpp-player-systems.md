# MGO3 and TPP: do their player systems line up?

Author: Joint Operations research (Claude, AI agent, write-up) · Date: 2026-12-12 · Builds: TPP 1.0.15.4 (`mgsvtpp.exe`), MGO3 1.1.2.8 (`mgsvmgo.exe`, the lead's own copy) · Status: static, from our existing notes; nothing new was read or run

Evidence labels: **CONFIRMED**, **OBSERVED**, **INFERRED**, **UNKNOWN** as in [native-player2-architecture.md](native-player2-architecture.md). Do not mix the two programs: findings about one are not findings about the other.

## Question
Which player-related systems named in MGO3 also exist in TPP, and what does that say about more than two players?

## Sources inside the repository
- MGO side: [mgo-and-fob-network.md](mgo-and-fob-network.md) (string and reference list from the lead's read; function names are stripped, so these are string leads; the debug-section contamination caveat is in [native-player2-architecture.md](native-player2-architecture.md) section on MGO).
- TPP side: [native-player2-architecture.md](native-player2-architecture.md), [exe-analysis.md](exe-analysis.md), [fox2-player2-count-evidence-addendum.md](fox2-player2-count-evidence-addendum.md), [player2-input-and-identity.md](player2-input-and-identity.md).

Policy: ADR 0023 names `mgsvtpp.exe` only. The amendment for `mgsvmgo.exe` is proposed and not written (open question 5 in the MGO note). Until it exists, this note is context, not a basis for code. Nothing here touches Konami's services (hard rule 3).

## Comparison

| System | MGO3 | TPP | Fit |
|---|---|---|---|
| Player object | `TppPlayer2`, `Player2InstanceBlock`, `Player2NewInstanceBlock`, `Player2BlockController`, `TppPlayer2InstanceSettings` | `TppPlayer2`, `TppPlayer2BlockControllerData`, per-index settings writer (`SetGlobalSettingsAtIndex`) | Strong. Same class family. CONFIRMED present in TPP; MGO side is string leads. |
| Count in data | `max_player_num`; 8 gamertag slots per team | `totalCount` and `realizedCount` on the player game object (1 to 2); `max_player_num` is an MGO string lead with no confirmed TPP counterpart | Strong on the mechanism. UNKNOWN: what TPP accepts above 2. |
| Two player numbers | instance index and session index (`GetPlayerByInstanceIndex`, `GetPlayerBySessionIndex`) | both names present; mission `s10010` addresses the player by index | Good. The engine separates "which body" from "which person". |
| Spawn and despawn | `SpawnUsingPlayer`, `DespawnPlayer`, `DespawnAllPlayers`, `PlayerCreate`, `OnPlayerConnect` | Player2 constructors, slot creator and parts loader confirmed; the spawn and despawn names are in the MGO note only | Partial. |
| Sync by audience | all, self, self and buddy, team; late-join request; sync route manager | native synchronizer classes (soldier, vehicle, corpse, game core) | Good on the native side. |
| Lua session switches | `StartNetSynchronizer`, `EnableMultiPlaySession`, `SyncedExecute` | the same three names resolve to a shared 3-byte do-nothing function | Names align, behaviour does not. The Lua door is closed in TPP. CONFIRMED. |
| Host and peers | dedicated host, host handover, peer types | `IsPlayerAndHost`, `IsPlayerAndLocal` exist | Partial. |
| Teams | `SetPlayerTeam`, `TryTeamAssignment`, 8 against 8 | none found | MGO only. |
| Ghost player | `GHOST_PLAYER`, `EquipGhost*BlockGroup` | not found | UNKNOWN what it is. |
| Server commands | login, player list, loadout sync with Konami servers | not applicable | Out of bounds (rule 3). |

## What this suggests (INFERRED unless marked)
1. **16 is a designed scale for this class family.** MGO runs 16 players on `TppPlayer2`. That does not show TPP can do it: MGO is a separate program with its own spawn and session code.
2. **Counts live in data in both.** This is why the data-side approach (declare N, build a few bodies) is plausible. See [more-than-two-players-theory.md](more-than-two-players-theory.md).
3. **Index versus session.** Our slot design should say which number Packline's slot maps to. The engine has both.
4. **Late join exists as an idea.** The engine has a request for a client that joins late. Our Events lane needs the same (a state snapshot on join).
5. **A ghost player may be a light stand-in body.** UNKNOWN. If it is, it could back the "markers beyond four bodies" idea. One look later, static only.
6. **Safety.** The 2026 MGO lobby flaw came from trusting a count from the wire. Keep Packline's bounds checks on every count.

## Next steps (need the lead's go)
1. Write the ADR 0023 amendment for `mgsvmgo.exe` (same rules: local only, facts only, never run).
2. Run the planned set-difference scan: which MGO player strings also exist in `mgsvtpp.exe`. It turns the Partial rows into answers.
3. Plain-words notes on the three MGO functions listed as open in the MGO note. No code, no decompiled text.
