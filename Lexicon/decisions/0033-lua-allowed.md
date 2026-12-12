# 0033: A Lua layer is allowed
Status: Accepted · Date: 2026-12-12 · Deciders: project lead

## Context
[ADR 0027](0027-bronze-scope-and-native-build.md) point 4 said "Native build, no Lua layer in Bronze". The reason was cost: a Lua layer is a second runtime and a second way to debug, and we had no need for it yet.

Two findings change that:
- The static report JO-INV-13 part 5 found that the engine's "avatar resource borrow" switches (`SetDoesAvatarResourceBorrow`, `SetDoesCreateAvatarResourceBeforeMissionStart`) have **no native caller**. They are meant to be called from Lua.
- Prior art ([DDT audit](../../research/prior-art/diamond-dogs-together-implementation-audit.md)) drives the engine's own second-player switches (for example `Player.SetAllInstanceActiveMode`) from Lua. Calling the engine's own function is a lighter touch than writing its bits by hand.

## Decision
1. **Lua is allowed** wherever it is the most reliable way to make something work. This replaces point 4 of ADR 0027. The rest of ADR 0027 stands (free roam first, Packline, own packages).
2. **Guiding principle (the lead's words, shortened):** use any tool that makes it work, as long as it is respectful and takes other developers into account. In practice that means:
   - licences and attribution are kept ([HP-POL-003](../guides/HP-POL-003-clean-room-and-ip.md));
   - no code is copied, ported or mechanically translated from other mods; ideas and behaviour are described in our own words with credit;
   - our own Lua is written by us.
3. **Order of preference** when we need to change engine state: (a) call the engine's own function natively; (b) call it from our own Lua; (c) write bytes directly, only as a last resort.
4. **Game-derived scripts stay local.** If a game script has to be patched or read to load our Lua, that is built on the player's PC from their own copy (ADR 0025). Nothing derived from the game is committed or hosted.
5. **This ADR does not lift any other gate.** The hard rules stay: nothing touches Konami's online services, the loader never sets `S_IS_ONLINE`, no secrets pass through an agent. Any call or write that changes game state still needs the lead's explicit "go" for that step (S5), after a reviewed plan.

## Consequences
- The second-player work can use the engine's own switches without a raw memory write.
- We need a way to load our Lua (a script-load hook). Its design is a separate piece of work, with a plan first.
- We carry a second runtime and a second debugging path. Logs from Lua go to the same `JointOps` log files.
- **16 players is not claimed here.** The long-term goal stays 16. The Player2 manager showed a cap of at most 4 realized players in our probe, so Silver needs its own plan and evidence.

## Alternatives considered
- **Stay native only (ADR 0027 as written):** keeps one runtime, but leaves switches with no native caller reachable only by raw writes. Rejected.
- **Lua for everything:** adds runtime cost where native code already works (Packline, HUD, logs). Rejected; Lua is for the places where it is the best tool.
