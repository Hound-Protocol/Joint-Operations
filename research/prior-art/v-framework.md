# Prior art: V Framework (Yazed0071)

Author: TrueMan, with Claude (AI agent) · Date: 2026-12-07 · Method: public GitHub repo and the MGSV Modding Wiki page (read only).

## What it is
A DLL that loads into the running game, installs function-entry hooks with MinHook, and exposes hooked behaviour to game Lua as global tables. Loads as an Infinite Heaven module. MIT licence. Small repo (11 stars at time of reading).

## What it covers
UI, sound, soldier faces, factions (soldiers in different factions fight each other, still needs work), VIP soldier behaviour, name tags, voice pitch, route events, equipment and missions, loading-screen textures.

## What it does not cover
It does not create soldiers, players or vehicles at run time. Its soldier features act on soldiers that already exist. No multiplayer or networking features are documented.

## Why it matters to us
- Diamond Dogs Sandbox uses it for soldier-vs-soldier fighting, so it is part of that stack.
- It shows the game addresses every object by an ID and accepts commands by ID through one call. That channel is a candidate for controlling a partner body without memory writes. To be tested in a probe.

## Licence
MIT, so reuse with attribution would be allowed. We have not copied anything and have no plan to.
