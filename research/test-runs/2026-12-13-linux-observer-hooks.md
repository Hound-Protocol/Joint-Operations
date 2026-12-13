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

## Player-instance setups seen (T1, free roam)
| # | package (name only) | block size |
|---|---|---|
| 1 | two_players_game_obj | 1126400 |
| 2 | single_player_game_obj | 563200 |

- OBSERVED: both setups happened in one normal single-player session; the first block is exactly twice the second.
- INFERRED: block size follows the player count the package declares (matches the fox2 count evidence). UNKNOWN: why the game sets up both, and in what order relative to free roam.
