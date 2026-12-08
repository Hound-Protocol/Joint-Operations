research/partner-player-findings
# Prior art: Diamond Dogs Sandbox (0.9.7.x beta)

Author: TrueMan, with Claude (AI agent) · Date: 2026-12-07 · Method: public Nexus page, the author's source-release README and design docs (read only, no code copied, no code paraphrased). Credit: the mod is by BFort2026 (https://www.nexusmods.com/metalgearsolidvtpp/mods/2693). The author's terms ask for credit and a report of improvements.

## What it is
Free-roam mod that puts the player's own Mother Base soldiers into the field. Squads fly in by helicopter or walk in, fight with the game's soldier AI, and can take and hold enemy bases. Beta, offline only, Steam 1.0.15.4 English exe.

## Requirements (its own list)
Infinite Heaven r267+, IHHook r25+, V Framework 1.7.2+, SnakeBite 0.9.2.5.

## How it creates soldiers (as its docs describe it)
- Soldiers are not created from nothing. It uses a pre-declared reserve: Infinite Heaven's pool of 40 spare soldiers per free-roam map, plus a quest command-post reserve. The mod switches reserve slots on, then moves the soldier with the game's own soldier-warp call.
- Lua has no soldier teleport, so the warp is called from native code.
- Soldiers are assigned to command posts at map load. Spawning more than the fixed slots is not possible in its tests (a 250-body test crashed).
- Vehicles: a truck can be spawned at a locator, but only where the level has one.

## Limits recorded by the author
- Spare pool of 40 drops to about 9 free when enemy vehicle patrols are on, so that option is off by default.
- Soldiers far from the player may stop being simulated and must be forced to load.
- Crash when the warp read a position table through the soldier system (fixed in code).

## Why it matters to us
- It confirms that a soldier can be moved into place at run time by native code, using the game's own call.
- It confirms the reserve-slot limit that matches the 2016 forum findings (soldier caps).
- Its "partial success" pattern (fallback when a route fails) is a process lesson for our probes.

## Licence and our rule
Source is published with a request for credit, not with a stated licence. Treat as all rights reserved. Learn the mechanism; do not copy code.
# Prior art: Diamond Dogs Sandbox (BFort2026)

Status: study notes, read for understanding only. No code copied. Written 2026-12-07 from the author's source release, version 0.9.7.1 beta.
## What it is
A free-roam mod for MGSV 1.0.15.x that adds Diamond Dogs soldier squads, bases, skirmishes and a chain of command. It is built on Infinite Heaven (for the spare soldier pool and menus), IHHook, V Framework and SnakeBite, plus its own native module (`DDWar`, C++ on MinHook).

## Licence and credit
- The source zip has no licence file. Its README asks for credit to BFort2026 and a link to the Nexus page, and asks for reports of improvements.
- Under HP-POL-003 section 3, source without a licence is read for understanding only. We copy nothing.
- Credit BFort2026 wherever we cite this work.

## How it gets soldiers into the world (in our words)
1. **Spare pool.** Infinite Heaven keeps 40 soldiers per free-roam map, named in a fixed numbered series. The mod takes the free ones first. Soldiers already used by the mission's own enemy definitions are skipped. A second, smaller reserve series is used only when the pool is missing.
2. **Own post.** Taken soldiers are placed in a separate command post, so an alert at a base cannot turn them on the player. One squad, one post.
3. **Reset before placing.** The game resets a soldier to his start position when he is switched off and on. The mod switches each soldier off, then on after a short delay, to clear and refresh him.
4. **Warp.** A native call moves each soldier to the player's side. The warp cannot run until the soldier has acted, so the mod retries for up to 45 seconds. A soldier counts as placed only once he is really there.
5. **Follow and orders.** Placed soldiers follow the player. Orders (follow, hold, regroup) are sent through commands.

## Facts we can use for our own plan
- A soldier can be placed beside the player from a reserve of 40 without building a new soldier from scratch.
- The reserve needs a delay and a retry. A placement can fail silently, so it must be checked by position, not assumed.
- Soldiers from the reserve end up in their own post. We would need the same separation.
- Limit: 40 per map, about 6 to 8 squads. This matters for the 16-player target.

## What we do not use
- Their native hook addresses, their warp call and their hook layout. Our own research has to find our own addresses and calls.
- Their dependence on Infinite Heaven. We cannot ship or depend on it (see the research note on the mod stack).
- Their soldier-versus-soldier targeting. We have not studied it for code.

## Open questions for our own probes
- Can we read the 40-soldier reserve list without Infinite Heaven?
- Does a placed soldier stay under our control after the warp?
- How many soldiers can we place at once before loading or frame time suffers?
- Does the reset-before-placing step have a cheaper alternative?

## Version notes
- The author's design doc targets Infinite Heaven r264 and the mod code requires r267 or newer. Check the exact versions before any test.
- Native addresses in the source are for a specific exe build. Our build is 1.0.15.4. Do not reuse addresses without our own check.
main
