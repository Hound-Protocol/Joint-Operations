# Prior art: Diamond Dogs Together (DDT, 2-player co-op)

Author: TrueMan, with Claude (AI agent) · Date: 2026-12-07 · Method: public README, THIRD_PARTY_NOTICES.md and the native-puppet design notes on GitHub (TrollTaylor/diamond-dogs-together). Read only. No code copied or paraphrased. Repo has about 2,200 commits.

## What it is
Working 2-player co-op for MGSV 1.0.15.4, Windows 10/11, Steam running. Players join with a code. Shared world, enemy kills, Fultons, alerts, time and weather. Partner body, gear and weapons are visible and move, aim, reload and throw. Vehicles, horses, ladders, revives. Not yet: story missions, hospital prologue, side ops, cutscenes.

## How the second character works (concepts, as documented)
- The partner is a second player instance declared in the game's own data. Their notes call it "player instance 1". Each PC's copy declares a buddy/player count, and their notes record a declared count of one per copy. This is the number to test before any 16-player claim.
- The partner's controller and action setup is shared by both bodies, and the game's own locomotion, action and gun systems drive it.
- The partner is driven by the remote player's real controller input, fed into those systems. Position is not overwritten each frame. Rates and facing are tuned to match the remote player.
- Each PC runs its own full game. Only positions, routes, kills, alerts, Fultons, time and weather are shared. Guard brains still run on each PC.
- The mod's runtime data file is built on each player's own PC from their own game files plus two small embedded controller packages. The file is never shipped.

## Where it uses Dynamite
- Two controller packages are derived from Dynamite's controller definition, at a named revision, under GPLv3 with Commons Clause (per its notices).
- Several native patches are adapted from Dynamite (soldier, trap, respawn, combat-role, result, teammate marker). Their notices name the revision and licence.
- The project's own README does not name Dynamite. The credit is in THIRD_PARTY_NOTICES.md.
- The repo has no top-level LICENSE file on main at time of reading.

## Limits recorded by the authors
- Story missions, side ops and cutscenes are not co-op.
- Each PC runs its own guard brains. Crossfire kills are shared but not identical in animation.
- Patrol trucks move separately on each PC in some areas.

## What we learn
1. The engine accepts a second real player body through its own data and systems. That supports the approach in ADR 0002.
2. Driving the partner through the game's own input path avoids the 60-per-second position overwrite we found in step 03.
3. The per-copy declared count is the first limit to test for 16 players.
4. The runtime file is built locally from the player's own files, which matches our rule 1.
5. Several of its core pieces are GPL-derived from Dynamite. Our build must come from our own probes, not from its code.

## Licence and our rule
Mixed. Dynamite-derived files: GPLv3 with Commons Clause. Project code: no stated licence. Treat Dynamite-derived code as read only. Code Taylor wrote may be reused with his permission, given 2026-12-13 ([ADR 0040](../../Lexicon/decisions/0040-ddt-reuse-with-authors-permission.md)); the lead accepted his message of 2026-12-13 as sufficient, and Dynamite-derived parts stay excluded.

## Source-level follow-up

The source-level mechanism and its limits are now documented separately in [Diamond Dogs Together: native second-player implementation audit](diamond-dogs-together-implementation-audit.md). That audit covers Player2 instance 1, guarded remote-input injection, job deferral, local input isolation, the Link/world-sync model, experimental four-player allocation and the clean-room/licensing boundary for JO.
