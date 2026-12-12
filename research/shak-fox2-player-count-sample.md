# Shak's player-count samples (2026-12-12)

Source: two small scene-data exports (XML form) and one vehicle table, sent by Shak. Not stored here: they carry game asset paths (hard rule 1). This note is our own words. Labels: OBSERVED, INFERRED, UNKNOWN.

## The two scene-data samples
- OBSERVED: they are the same file twice, one saved with one player and one with two. Same four entity kinds: a data set, one `TppPlayer2` game object, its parameter block, and an empty texture-pack conditioner.
- OBSERVED: the only meaningful difference is the game object's `totalCount` and `realizedCount`: 1 and 1, versus 2 and 2. Everything else (life, respawn, fire interval, empty parts type, empty motion graph) is the same. Memory addresses and ids differ only because each export was made separately.
- INFERRED: this agrees with our static finding (JO-INV-13): player count is scene data, not code. Raising both counts is the whole data-side change for a second body.
- INFERRED: it supports the data route in ADR 0035 as a fallback and scaling route. A scene file with higher counts is small, readable and easy to check by hash.
- UNKNOWN: whether the game builds a working second body from these counts alone. The slot, the package pair and manager bit 13 are separate conditions (see the second-body work order). The test is rung E3/E4, not this sample.
- UNKNOWN: whether counts above 2 are accepted. Our model says realized bodies are clamped to 4 and the total can be 16; only live tests settle it.

## The vehicle table
- OBSERVED: a Lua table of 10 vehicle definitions (jeeps, trucks, two kinds of armoured carrier, tanks). Each holds body data, effects, engine, wheels and weapon settings. No player, session or network content.
- INFERRED: it shows that game objects can be described as plain Lua tables that map onto engine entity fields. That is a small point in favour of the Lua route (ADR 0033), nothing more.
- UNKNOWN: where it comes from. If it comes from another mod, our clean-room rule (HP-POL-003) says we do not copy it. Ask Shak before anyone reads it again for ideas.

## What we do with this
1. No change to the loader or the plan. The 23:30 observer run still comes first.
2. When the observer logs show which scene files load, compare their player counts with these two samples.
3. Keep the files out of the repository and Discord; keep only this note.
