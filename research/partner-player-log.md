# Second character and 16 players: research log

Author: TrueMan, with Claude (AI agent) · Date: 2026-12-07 · Status: running log; evidence last updated 2026-12-08. The Bronze 1 route-scan implementation merged in PR #174, but the current lead-PC route-scan output is still pending review. Each entry says what is known, how sure we are, and where it came from. Nothing here is a finding from our own probes unless marked "tested".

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
| 11 | The game image (build 1.0.15.4) holds the type name TppPlayer2 in 10 places and TppPlayer in 12 (the second count includes the first). Of the two known fixed pointers, both lead to the same live object, with a valid position | tested (route scan, loader 0.18.0, one PC, 2026-12-08) | our scan, test run pending write-up |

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

## Route scan, first run (2026-12-08)
Run on one PC in free roam, build 1.0.15.4, loader 0.18.0, read only. Findings:
- The type names exist in the exe image: TppPlayer2 in 10 places, TppPlayer in 12. A name in the image shows the type exists. It does not show that a second live object can exist.
- Fixed pointers 1 (+0x2ba04a8) and 2 (+0x2ba15e0) both hold an object with a valid position and are the same object. They do not give a second body.
- Not checked in that run: the live object count and whether a mission declares a second player. These two answers decide between the game's own second player object and plan B (reserve soldiers).
- Next (loader 0.18.1, same scan, more detail): the class table of the known player object, the records that point at each exact name, the slots around those records (kinds and exe offsets only), and a heap pass that counts how many places hold the player class table (an upper bound for live objects of that class). Still read only. Needs one more run on a PC.
- Rule kept: the log holds counts, exe offsets and kinds only. No heap addresses, no values, no Steam IDs, no paths.

### Route scan, second run (2026-12-08, loader 0.18.1)
- The known player object's class table is at exe offset +0x20f08c8, in the read-only data section.
- Only one place each holds the whole names: TppPlayer2 at +0x22951e0 and TppPlayer at +0x2288798. The other nine TppPlayer2 places are parts of longer strings.
- Neither whole name is held by an 8-byte address in the exe's data, so the game does not point at its class names that way. This scan could not link a name to a class table.
- The heap holds 59 places with the player class table (1923 MB scanned, complete, about one second). It counts every reference to the table, so it is an upper bound for objects, not a count of players. It does not show a second player.
- Next (loader 0.18.2): which of those 59 look like player objects (a position at +0x60), whether any is at a different position from ours, how the names sit in their strings, and 4-byte references to the names.

### Outside source: FoxRe wiki (read for understanding only; credit)
FoxRe (https://wannabecoderluc.github.io/foxre-wiki/, runtime analysis of build 1.0.15.4, states it is clean-room) describes, in its engine core page, a singleton game object manager. We found no license on the wiki, so under HP-POL-003 we read it for understanding, copy nothing, and test every claim on our own copy. What it says, in our words, and what we have not found in it:
- The manager holds 128 type slots. Type 0 is the player type. Each slot is 72 bytes and keeps an active count at +0x40.
- An actor ID is 16 bits: type in the top 7, instance in the low 9. Instances come from a bitmap allocator. 512 is an encoding ceiling, not a proven limit.
- It gives the manager's pointer at exe offset +0x2c389a0 and its class table at +0x23073c0. These are what the next scan run tests.
- A per-type "maximum instances" value, an instance vector at slot +0x20 and an active list at +0x38 were claimed in a summary we received, but we did not find them on the pages we read. They are open questions, to be checked by the scan.

## Current gate (2026-12-10)
The loader-side S5a route scan is implemented and merged (#174), read-only and off by default. It still needs to be run on the lead's PC and its route-scan.log reviewed. The earlier scans recorded in this note do not demonstrate a second live Player2 instance. Do not start the first write experiment until that evidence has been reviewed and the lead has explicitly approved it.

## Sources
- research/prior-art/diamond-dogs-sandbox.md
- research/prior-art/diamond-dogs-together.md
- research/prior-art/v-framework.md
- research/prior-art/dynamite.md
- research/prior-art/mgsv-modding-wiki.md
- research/test-runs/2026-12-07-windows-camera-hunt.md
