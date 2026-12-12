# More than two players: a theory and how to test it

Author: Joint Operations research (Claude, AI agent, write-up) · Date: 2026-12-12 · Status: theory, nothing built or run · Related: [native-player2-architecture.md](native-player2-architecture.md), [mgo-vs-tpp-player-systems.md](mgo-vs-tpp-player-systems.md), [DDT lessons](prior-art/ddt-lessons.md) section 4, ADR 0034 and ADR 0035

Labels: **CONFIRMED**, **OBSERVED**, **INFERRED**, **UNKNOWN**, **HYPOTHESIS**.

## Starting facts
- CONFIRMED (configuration level): the player count is scene data. One-player and two-player exports of the player game object differ only in `totalCount` and `realizedCount`.
- OBSERVED (static): an extra instance is realized only if the total matches, manager bit 13 is set and its slot exists. The built-body count is clamped to 4; the total can be up to 16.
- OBSERVED (static): the Lua parts-block call has no once-only guard; the extra-slot creator runs once per extra slot; the warp function takes an instance index.
- CONFIRMED: DDT stayed at two players. Their four-slot experiment loaded a scene without four playable bodies.

## Theory in five layers
| Layer | Idea | Confidence |
|---|---|---|
| 1. Declare | Raise total and realized counts to N, by a scene data override or a hook on the count | Medium |
| 2. Slots | Create slots 2 and 3 the way slot 1 is made; call the parts-loading Lua call once per slot | Medium-low |
| 3. Drive | Each remote body is a puppet: warp by instance index from Packline poses; local input only on body 0 | Medium |
| 4. Past four bodies | Recycle bodies: a body shows one of the nearest remote players; the rest are HUD markers. 16 in the roster, about 3 puppets on screen | HYPOTHESIS |
| 5. Network | One aggregated host packet per tick, about 40 bytes per player, fits 16 players in 1,200 bytes | Medium, measure it |

Recycling moves the question from "can the engine hold 16 bodies" to "which three players are near enough to matter".

## Test ladder (each rung is its own plan, switch, record and lead's go)
1. **E3** body 1 appears in free roam (bit 13), the same as for two players.
2. **E3b** total 3 and a third slot. Check no crash and no reads past arrays.
3. **E3c** four bodies. Measure memory and frame time at 2, 3 and 4.
4. **E4** recycle puppets between players by distance, on one PC over loopback.
5. Silver tier (three or more players) goes on a two-PC test.

## Risks
- UNKNOWN: memory per extra body (parts load, possibly tens of MB).
- INFERRED: loops may index past the four-entry arrays if realized exceeds 4.
- UNKNOWN: late slot creation after the scene has loaded.
- UNKNOWN: input leaking from the shared pad to puppet bodies.
- Expect scene-specific bugs: DDT's first two-PC test found about eight.

## What decides it
The observer logs show which scene data loads and when. They answer whether layer 1 can be done by data (cleaner) or needs a hook (ADR 0034).
