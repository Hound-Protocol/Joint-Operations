# JO-POC-02 — Remote Actor Bridge Prototype

**Status:** ENGINE-INDEPENDENT PROTOTYPE — NOT CONNECTED TO FOX ENGINE  
**Target:** Retail MGSV TPP PC 1.0.15.4  
**Milestone:** Convert a Packline remote participant into a lifecycle-managed remote actor through a verified engine adapter.

## Result

This prototype adds the missing software seam between JO's network/session layer and a future game-character backend:

- `native/loader/jo_remote_actor_bridge.h` — actor lifecycle bridge and `ActorPort` contract.
- `native/loader/test/remote_actor_bridge_test.cpp` — deterministic tests with a fake in-memory backend.

It validates: wait for JOIN and a valid pose, spawn once, update, preserve the actor through a short movement-data gap, remove on LEAVE, retry a failed spawn, recover from an invalid actor handle, and clear at shutdown.

**It does not spawn a character in MGSV.** No production `TppPlayer2` backend exists. There are no game addresses, hooks, patches, process-memory writes, or input injection.

## Current pipeline traced

1. `jo_link.h` supplies the Steam Networking Messages connection to one partner. Packline uses channel 11.
2. `jo_packline.h` implements HELLO/WELCOME, slots, 30 Hz movement snapshots, smoothing, and a reliable JOIN/LEAVE event lane.
3. `pk::Node` owns one session, one event lane, and a roster capable of representing slots 1–16.
4. `jo_pkglue.h::pkMessageIn()` routes handshake/events to `pk::Node`; movement goes to `pk::PartnerTrack`.
5. `partnerDrawPos()` and the overlay render the partner as a marker. The current glue does not create, update, or destroy a FOX Engine GameObject.

Thus JO has a participant identity and position stream, but no matching in-world character. The new bridge connects pose + roster + local slot to an abstract `ActorPort`.

**Capacity distinction:** slots 1–16 in a roster do not mean 16-player transport. Current `JoLink`/ `pk::Node` is one local process connected to one partner. Sixteen players need multi-member transport, fan-out/relay and authoritative slot assignment. Synthetic multi-slot bridge tests do not prove that the current transport can deliver 16 participants.

## Retail Player2 trace

The supplied retail executable reports identify a substantial native Player2 subsystem: `Player2Factory::CreateGameObject`, `Player2GameObjectImpl::AllocResources/Activate/ExecuteSerially/FreeResources`, `Player2Impl::Realize`, and `Player2BlockController`. That confirms a native character lifecycle exists; it does not provide a safe free-roam spawn call.

The known direct-caller chain for `Player2BlockController::RequestToCreateInstance` runs through `BlockControllerDataBody::DataWasModifiedInEditor`. Its known provenance is editor/data configuration, not a proven free-roam creation route. The runtime deserializer/data-body path, package selection and realizer activation still need to be traced on the pinned 1.0.15.4 build. `Player2InstanceBlock`, `Player2NewInstanceBlock`, `TppPlayer2InstanceSettings`, `instancePackagePath`, and `instanceBlockSize` are leads, not instructions to write memory.

Normal non-MGO startup registers Player2 resident motion/parts resources; `start2nd.lua` loads Player2 initialization callbacks. Story-mission Lua addresses a `TppPlayer2` GameObject and sends commands such as `Warp`. This proves that the resource family and object are used in single-player mission contexts, not that Lua exposes a generic free-roam spawn command.

Retail also contains separate `single_player_game_obj.fox2` and `two_players_game_obj.fox2` files. They are 2,224 bytes and differ at 12 byte offsets; two values change from `0x01` to `0x02`. The string table includes `totalCount` and `realizedCount`, but no structural decode has mapped those serialized bytes to those properties. The mode which loads the two-player file is also unknown.

Input is another independent blocker. The static trace identifies the Quark descriptor `0xff962577096f` as `TppPlayerPad` and links Player2 allocation to a `Player2PadOperatorController`. Per-player ownership, physical-device selection, update context and the scope of `PlayerInfoService::SetLocalPlayerId` are not proven. Remote/synthetic input must remain disabled.

## Prototype contract

~~~text
Packline movement packet
  -> existing decoder / PartnerTrack interpolation
  -> jo::actorbridge::Pose (already-smoothed world pose)

Packline JOIN/LEAVE
  -> pk::Node / pk::Roster
  -> roster bitmask (bit 0 = slot 1)

Pose + roster + local slot
  -> RemoteActorBridge
  -> ActorPort interface
  -> [future, verified FOX Engine backend]
~~~

The bridge accepts only slots 1–16 and finite pose data; excludes the local slot; buffers a brief pose-before-JOIN race; requires roster membership plus a fresh pose before spawn; updates active actors; keeps them frozen during a brief movement gap; destroys once the roster removes them; retries failed spawns; and offers an idempotent shutdown clear.

`ActorPort::spawn/update/destroy` is only an interface. The eventual backend may use native `TppPlayer2`, a proven alternate representation, or a separately approved proxy. No backend has been invented.

## Build and test

From the repository root:

~~~bash
g++ -std=c++17 -O2 -Wall -Wextra -Wpedantic \
  native/loader/test/remote_actor_bridge_test.cpp \
  -o /tmp/jo_remote_actor_bridge_test
/tmp/jo_remote_actor_bridge_test
~~~

Expected output:

~~~text
remote actor bridge tests: 33 passed, 0 failed
~~~

The tests prove only the bridge's control flow using a fake backend. They do not prove a FOX Engine actor can be created or that the Windows loader is wired to it.

## Next trace sequence

1. Structurally decode both FOX2 files; map all 12 changed bytes to their object/property paths or mark them unknown.
2. In retail 1.0.15.4 Ghidra, trace `Player2Factory::CreateGameObject`, `BlockControllerData::Create/CreateDataBody`, `BlockControllerDataBody::Activate`, the realizer, and consumers of `Player2InstanceBlock` / `Player2NewInstanceBlock`. Find the free-roam caller and package selection; isolate editor-only paths.
3. Prove one additional local actor in a controlled offline mission, including object ID/index, realized/active state, stable placement and removal.
4. Prove it can be positioned/animated without the primary player overwriting its transform; check camera/HUD side effects.
5. Trace pad ownership, physical device selection, identity storage/readers and update/job context. Keep synthetic input disabled.
6. Connect this bridge to a proven actor backend and the existing Packline stream; retain fake-backend tests.
7. Pass two-PC acceptance for visibility, movement, JOIN/LEAVE, reconnect, transition, death/respawn and teardown.
8. Scale to 3, 4, 8 and 16 only after those gates pass.

## Conclusion

**We can build our own multiplayer layer; the project already has a two-peer session/movement/event foundation.** The current blocker is not the packet format. It is the missing native character-realization adapter, plus later input identity and multi-peer transport work. Retail Player2 evidence makes the route credible, but no successful free-roam spawn has been demonstrated.

No executable patch, memory write, vtable hook, resource overwrite or synthetic pad input is part of this POC. Any later runtime test must use a clean rollback baseline and explicit approval before its first write.

Evidence source artifacts include `JO-INV-11_RETAIL_PLAYER2_FOX2_COMPARISON.md`, `JO_CLAUDE_STORAGE_v1.0.md`, `who-calls-report.txt`, `instance-limit-report.txt`, and the Quark/input identity investigations. Current code paths: `native/loader/jo_packline.h`, `jo_pkglue.h`, `jo_link.h`, and `loader.cpp`.
