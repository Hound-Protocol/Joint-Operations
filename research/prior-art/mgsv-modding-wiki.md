# Prior art: the MGSV Modding Wiki (technical pages)

Author: TrueMan, with Claude (AI agent) · Date: 2026-12-05 · Method: reading public wiki pages ([ADR 0023](../../Lexicon/decisions/0023-code-analysis-with-ghidra.md): public facts allowed). Facts only, in our own words; no code was copied.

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


## Quark subsystem registry (Quark System)

The wiki describes Quark as a global subsystem registry populated during startup by `tpp::gm::QuarkInitialize` and `tpp::gm::GameCoreModule::Init`. Its documented build reports 1,505 entries. The example registration flow obtains a creator by a hashed subsystem name, constructs an instance, stores it through a collector and initializes it. Later callers retrieve subsystem interfaces from the global QuarkSystemTable.

**Relevance to JO:** our 1.0.15.4 Player2 trace obtains descriptor `0xff962577096f`, identified by our supplied FoxRE hash database as `TppPlayerPad`, and stores the returned interface pointer at Player2GameObjectImpl +0xD0. The wiki explains the registry model, but it does not prove whether this particular interface is singleton, per-player, per-controller or a proxy. See [JO-INV-13](../quark-player2-ownership.md).

Do not transplant the wiki's illustrative structure offsets or example vtable offsets into 1.0.15.4. The wiki itself notes that some structure offsets and creator keys are undocumented.

Source: https://mgsvmodding.wiki/Quark_System/

## FOX serialization metadata

The wiki documents `Fox.ExportSerializeInfo()` as a Lua-callable helper that writes serialized type metadata to `tmp/Tpp_edb_win64.xml` when a `tmp` directory exists beside the executable. It is documented as not requiring the executable patch used by `Fox.ExportSymbols`.

**Relevance to JO:** this is a research-only opportunity to discover registered serialized types/properties that may help interpret the retail FOX2 variants. It is not proof that the XML maps every FOX2 binary offset, nor a runtime requirement for Bronze. Use only a safe, approved local research route; Bronze remains native C++ with no JO Lua dependency.

The wiki's `Fox.ExportSymbols` patch instructions target 1.0.15.3 and must not be applied to our pinned 1.0.15.4 executable without separate verification and approval.

Source: https://mgsvmodding.wiki/Export_Symbols/

## Evidence and version discipline

The wiki's public EXE index links to Ghidra tips, version tracking, network, Quark, GameObject types, memory tags and export helpers. Its Ghidra guide recommends matching function bodies using instruction patterns, then corroborating with vtable positions and cross-references; it warns that names/addresses and vtable ordering can differ between production/debug builds. JO should retain the same discipline: identify equivalent 1.0.15.4 code by verified body and call relationships, not by copying 1.0.15.3 addresses.

Sources: https://mgsvmodding.wiki/EXE/ · https://mgsvmodding.wiki/Ghidra_tips/ · https://mgsvmodding.wiki/Ghidra_version_tracking/

## FOX2 and package format implications

The wiki's file-format reference identifies FOX2 as Fox Engine entity data, FPKD as associated package data, and describes FoxTool/FoxKit as relevant conversion tooling. This supports a property-level decode workflow for our two retail player GameObject resources. It does not replace a validated parser run or establish meanings for our 12 differing offsets.

Source: https://mgsvmodding.wiki/File_Formats/

## Corrections to interpretation

- The wiki's statement that game objects are created from level data is a useful creation-path lead. It does not by itself prove that simply adding a second level-data entry is sufficient for ordinary free roam.
- The wiki's FOB synchronizer descriptions are evidence about the game's documented FOB path, not proof that the same path is available or suitable in ordinary free roam.
- The wiki's 1.0.15.3 function addresses and any debug-build symbol mappings are research clues only. Our pinned 1.0.15.4 Ghidra project remains authoritative for implementation.
