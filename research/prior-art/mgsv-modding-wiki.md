# Prior art: the MGSV Modding Wiki (technical pages)

Author: TrueMan, with Claude (AI agent) · Date: 2026-12-05 · Method: reading public wiki pages ([ADR 0023](../../docs/decisions/0023-code-analysis-with-ghidra.md): public facts allowed). Facts only, in our own words; no code was copied.

**Version warning:** the wiki's addresses are for **1.0.15.3** (md5 `7cc5f282…`). We pin **1.0.15.4**, so the addresses below will be off; the names, structure and order still guide where to look. Many names on the wiki come from research with a debug version of the game; we use them as public facts and never use that build ourselves.

## The frame loop and the player (Ghidra tips, Marker)
- The game's main loop runs through the engine's core framework (`fox::CoreFramework::Run`), which runs jobs from a job pool. The player is a game object, `tpp::gm::player::impl::Player2GameObjectImpl`; its per-frame work is `ExecuteSerially`, called by the game-object level's job.
- Player subsystems hang off that object: a UI controller, a sight manager (sets markers), a damage controller.
- The main camera has a global instance: `fox::gk::CameraSelector::s_mainInstance`. A direct lead for the camera (and the partner marker).
- Short text messages are identified by 32-bit hashes ("StrCode32"); for example the message "PlayerDamaged" is the value `45fdf281`. Searching for such values finds the code that sends or handles them.

## How players are created (Network)
- Game objects are created from level data: a data body sets up each game object (`fox::gm::CreateGameObject` through `GameObjectDataBody::SetUpGameObject`), as blocks of a level are processed. The player allocates its resources (`Player2GameObjectImpl::AllocResources`) at that point.
- This matches the other co-op mod's finding: a second player needs a second player entry in the mission's level data before the mission loads.

## How the game's own multiplayer (FOB) works (Network)
- **Session:** one network session class (`fox::nt::impl::SessionImpl2`), created when the host picks a landing zone and when the client accepts deployment. Steam is the transport ("FirstPartyP2pConnectionManager"); data goes through a Steam UDP socket implementation. The host only accepts a connection after a script call enables it.
- **Game sockets:** each kind of data has a numbered socket; data is tagged with the socket number so the other side can route it.
- **Synchronizers:** at least 12 kinds keep game state in step between two players: player, soldier, hostage, vehicle, walker gear, UAV, security camera, cardboard box, corpse, gimmick containers, ladders, plus one example. The **player synchronizer** is created when the player object allocates its resources. Its update interval is one frame (`SEC_PER_FRAME`, 0.016683 s, so the game's base rate is 59.94 frames a second).
- **Session updates** every 2 seconds; mission variables ("svars") are sent when the client starts the mission.
- **Limits:** the game tracks dropped packets and ping and enters a "limit state" above set limits; one message carries at most about **1024 bytes**.

## Markers (Marker)
- The game keeps 128 marker slots. Up to 5 user markers (A–Z labels); their positions are game variables (`vars.userMarkerPosX/Y/Z`), readable from Lua.
- Head markers depend on the object's type; they last 15 seconds by default. Partner markers in a co-op setting need that timeout changed and a buddy-style icon.

## Debug helpers left in the exe (Export Symbols)
- `Fox.ExportSerializeInfo()` from Lua writes an XML of serialized type information (no patch needed, needs a `tmp` folder). `Fox.ExportSymbols` exists but is locked behind a debug flag.

## Debugging under Proton (Ghidra tips)
- x64dbg (a free Windows debugger) runs inside the game's Proton prefix with `protontricks-launch --appid=287700 <path to x64dbg.exe>`. A breakpoint and a stack trace show who calls a function: the fastest way to place a function in the frame loop.

## What this means for us
1. **Camera:** look for the main camera instance first (partner marker, then facing).
2. **Player object:** from our position address, the writer should sit in or under `Player2GameObjectImpl::ExecuteSerially`.
3. **Packets:** the game's own player sync runs every frame; our link already does 25 a second, and a frame-rate stream fits well under the 1024-byte message size.
4. **Second player:** creation goes through level data, so the work is making a mission's level data hold a second player entry, at runtime, without shipping game files.

## Sources
- [Network](https://mgsvmodding.wiki/Network/), [Ghidra tips](https://mgsvmodding.wiki/Ghidra_tips/), [Marker](https://mgsvmodding.wiki/Marker/), [Export Symbols](https://mgsvmodding.wiki/Export_Symbols/) (MGSV Modding Wiki)
