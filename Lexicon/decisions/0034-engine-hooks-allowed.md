# 0034: Engine hooks and unusual routes are allowed
Status: Accepted · Date: 2026-12-12 · Deciders: project lead

## Context
The goal is more than one player in the same game, up to 16 in the long run. [ADR 0033](0033-lua-allowed.md) allowed Lua. JO-INV-13 parts 7 to 9 then showed that Lua alone cannot make a second body in free roam: the player count and the extra parts slot are scene data, and input is one shared pad. The routes that can work involve hooks on the engine's own functions, calls into them with our values, and other unusual but respectful methods.

## Decision
1. **Any technical route is allowed** if it makes more players work: hooks on engine functions, our own calls into them, changed arguments, input swapping, lightweight stand-in bodies for far players, and anything similar. "Weird" is not a reason to say no.
2. **The guiding principle from ADR 0033 stays:** respectful, and with regard to other developers. Licences and attribution are kept, no code is copied from other projects, and ideas are written in our own words with credit.
3. **Order of preference** (extends ADR 0033): (a) call the engine's own function; (b) hook it and change its arguments or result; (c) our own Lua; (d) raw byte writes, last. Each hook gets a clear name, an off switch in `jointops.ini`, exact-match checks (exe hash and function signature) and a log line.
4. **Prove it where it is easy first.** Separate "get a second body" from "drive it". Driving can be tested in scenes where the engine already has a second body, before the harder job of creating one in free roam.
5. **This ADR does not lift any hard rule.**
   - Nothing touches Konami's online services (no MGO, no FOB, no anti-cheat, no Konami server).
   - The loader never sets `S_IS_ONLINE` and never fakes a session.
   - No game files, and nothing derived from them, in project channels (ADR 0025: game-derived data is built locally and stays on that PC).
   - No secrets pass through an agent.
   - Every call, hook or write that changes game state still needs the lead's explicit "go" for that step (S5), after a reviewed plan with a way back (backup, off switch).

## Consequences
- The design for the second body can use a hook on the player-block setup and the engine's additional-slot creator, and an input swap around the second body's update.
- Each hook adds a maintenance risk when the game changes. The exe hash check keeps it dormant on any other build.
- 16 players is still not claimed. The manager showed a cap of at most 4 realized players, so far players may need a lighter stand-in. That needs its own plan and evidence.

## Alternatives considered
- **Lua only (ADR 0033 as written):** cannot create the second body in free roam. Rejected as the only route.
- **Locally built replacement packs only:** possible, but heavy and fragile. Kept as a fallback.
