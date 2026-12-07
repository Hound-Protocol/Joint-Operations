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
