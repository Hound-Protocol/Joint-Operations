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
