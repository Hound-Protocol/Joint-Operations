# Second character and 16 players: research log

Author: TrueMan, with Claude (AI agent) · Date: 2026-12-07 · Status: running log. Each entry says what is known, how sure we are, and where it came from. Nothing here is a finding from our own probes unless marked "tested".

## Known (confidence in brackets)
| # | Fact | Confidence | Source |
|---|---|---|---|
| 1 | Single-player missions create one player instance; FOB mission-start path creates a second "defender" player; that player must be declared in the mission's entity file to render | likely | Dynamite prior art |
| 2 | A second real player body can be driven through the game's own systems, fed by remote controller input, without overwriting position each frame | likely (their notes, not our test) | Diamond Dogs Together design notes |
| 3 | Each copy declares a buddy/player count; their notes record one per copy | likely | DDT notes |
| 4 | Player object is found about 40 s after loading; position and facing read from it; game writes position 60 times a second | tested (Probe 7-0A/7-1A) | our probes |
| 5 | Session layer supports up to 16 players; Dynamite fails to start beyond 2 | documented | Dynamite prior art |
| 6 | Soldiers come from pre-declared reserve slots; spawning beyond fixed slots not seen | likely | Diamond Dogs Sandbox docs, 2016 forum |
| 7 | Soldier warp is called natively; Lua has no soldier teleport | documented by mod author | Diamond Dogs Sandbox docs |
| 8 | Lua 5.1 is statically compiled in the game; Lua extensions must compile into a native hook | documented | IHHook / modding wiki |
| 9 | V Framework does not create soldiers or players | read in docs | V Framework docs |
| 10 | Game addresses every object by ID; commands can be sent by ID | documented | V Framework / modding wiki |

## Does this mean we use the FOB system?
Partly, and not as-is.
- Dynamite's documented route into a second player is the FOB mission-start path. DDT's documented route is a controller package that declares the partner in mission data. Both reach the same kind of body. We have not confirmed which one DDT uses.
- FOB is an online mode. Our hard rule 3 forbids touching Konami's online services. Dynamite handles this with a local replacement of the matchmaking server, which is a reimplementation, not an online call. That route needs our own design and an ADR.
- Decision needed from the lead: (a) use the FOB start path with a local stand-in for its online calls (Dynamite-style), or (b) declare the partner in mission data with no FOB path at all (DDT-style). Both must run fully offline. (b) avoids the online code entirely and is the lead's call.

## Open questions (in order)
1. How many player bodies can a copy declare, and what limits it? (blocks 16 players)
2. Can we declare a partner without a FOB path? (decides route a or b)
3. Can input fed through the game's own systems drive a partner without the per-frame position overwrite? (step 03)
4. Which ID-based command path is usable for a partner body? (V Framework lead)
5. Does the second body need a host-owned mission state to work on Linux/Proton? (untested)

## Proposed next probe: 7-2A (draft, not built)
Purpose: answer questions 1 and 2 with read-only tests first, then one lab-only attempt. All tests offline, throwaway save, lab flag off by default, never in the tester routine.
- A. Read-only count: read the player class object's instance count and limit on the tester's PC. Output numbers only.
- B. Read-only mission data: list declared player entries in the loaded mission, from the tester's own files, output counts and names only. No game files leave the PC.
- C. Lab-only: one attempt to declare a second player with the chosen route, offline. Report pass/fail and the first refusal message.
- Rules: needs an ADR for the narrow lab exception to call game code; no online services; no game files in repo or reports.
- Needs the lead's go before build (per CLAUDE.md: new feature = plan, then green light).

## Sources
- research/prior-art/diamond-dogs-sandbox.md
- research/prior-art/diamond-dogs-together.md
- research/prior-art/v-framework.md
- research/prior-art/dynamite.md
- research/prior-art/mgsv-modding-wiki.md
- research/test-runs/2026-12-07-windows-camera-hunt.md
