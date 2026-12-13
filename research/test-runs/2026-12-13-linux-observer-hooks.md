# Observer hooks, Bazzite (Linux, Proton), 2026-12-13

Build 1.0.15.4, loader 0.20.0 (branch build), `[hooks] observe=1`. Names and numbers only: nothing here is a game file or derived from one.

## What was tried (each row is one live start)
| Setting | Reached the menu? |
|---|---|
| all observers off (baseline) | yes |
| T1 (player-instance setup) alone | yes |
| T2 (Lua chunk load), old forwarding, with logging | no: stops after chunk 115 |
| T2 old forwarding, `hash=0` | no |
| T2 old forwarding, `quiet=1` (count only) | once yes, once no |
| T2 old forwarding, `quiet=2/3/4` (ring, loader thread) | no |
| T2 new thunk (registers and stack kept, jump to the original) | yes |
| T1 + T2 new thunk, free roam, about 1 minute | yes, 169 chunks, 2 setups |

- OBSERVED: the hang follows the old T2 forwarding, not the logging, the hashing, the memory reads or the extra thread.
- INFERRED (unproven): the old hook passed on five arguments and the true signature may have more. The new thunk avoids the question.
- UNKNOWN: the true signature of the chunk loader; Windows behaviour; whether the thunk is stable over many runs (two Linux boots so far).

## Player-instance setups in time order (T1, one session, 4.5 minutes)
Times are from the loader log (UTC). Chunk names are the names the game gives its own scripts; no script text was read or kept.

| Time | What the log shows just before | Setup (package name only) | Block size |
|---|---|---|---|
| 02:54:03.6 | `heli_common_sequence`, `title_sequence`, `afgh_*` location scripts, `mission_main` (0.6 s earlier) | #1 two_players_game_obj | 1126400 |
| 02:55:18.7 | `mission2/free/f30010_*` scripts, `mission_main` (4.4 s earlier) | #2 single_player_game_obj | 563200 |
| 02:57:59.0 | `heli_common_sequence`, `title_sequence`, `afgh_*`, `mission_main` again (0.6 s earlier) | #3 two_players_game_obj | 1126400 |

- OBSERVED: the same two packages alternate with the mission being loaded. The helicopter-type load (`heli_common_sequence`) comes with the two-players package, twice. The free-roam load (the `free/f30010` scripts) comes with the single-player package.
- OBSERVED: the first block is exactly twice the second.
- INFERRED (three events, unproven): the game picks the player-object package by mission type, and free roam uses the single-player one. If so, the Bronze 1 two-player free roam must change what the free-roam load declares (the single package's count), not add a package. This fits the fox2 count samples (one-player and two-player game objects differ only in the counts).
- UNKNOWN: why the helicopter load uses the two-players package in single-player play; whether the second player slot is really used there.
- Not run: nothing was changed in the game. Both hooks only log names and numbers.
