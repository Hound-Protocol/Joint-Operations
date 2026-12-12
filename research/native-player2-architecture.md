# Native Player2 architecture in retail TPP

Author: Joint Operations research · Date: 2026-12-09 · Game build: retail PC TPP 1.0.15.4 (`mgsvtpp.exe`) · Status: Static analysis consolidated; runtime proof open

Evidence labels: **CONFIRMED** means directly present in the stated source, binary, or report; **OBSERVED** means a tool result exists but has not been independently validated; **INFERRED** means a supported interpretation; **UNKNOWN** means the available evidence does not answer the question. A finding is only confirmed within its stated scope.

## Question

What native player-object architecture does retail MGSV: The Phantom Pain expose, and how far does the evidence support using it for independently controlled additional players in ordinary missions and free roam?

## Short answer

Retail TPP contains a substantial native `TppPlayer2` subsystem and a distinct packaged `two_players_game_obj.fox2` resource alongside the single-player variant. The executable contains Player2 construction, resource, parts, animation, input-adapter and camera-related code. This is a strong basis for further investigation.

It does **not** yet prove that ordinary free roam loads the two-player configuration, that a second instance can be created there, that separate physical controllers can drive separate instances, or that more than two (let alone 16) Player2 instances are supported. The project target remains 16 total participants; the current proof milestone is two independently represented and controlled players.

## 1. Scope and provenance

Primary target: retail Steam PC `mgsvtpp.exe`, version 1.0.15.4. Do not mix these findings with `mgsvmgo.exe`, MGO3 data, Infinite Heaven's modified archive, or third-party mod source.

The current evidence set includes:

- Ghidra 12.1.3 static-analysis reports from the retail TPP executable: `scan-report.txt`, `class-report.txt`, `who-calls-report.txt`, `instance-data-report.txt`, `player2-control-scan.txt`, and `player2-control-trace.txt`.
- Four FoxRE hash-dump archives; the newest supplied `mgsv-hashdump.zip` contains 78,971 hash entries and targets TPP PC 1.0.15.4.
- SHAK's JO-INV-10 extraction results from retail `chunk0.dat`.
- JO-INV-11 byte-level comparison of the two retail FOX2 resources.
- Earlier Infinite Heaven archive inspection and a separate third-party prior-art source audit.

The original executable and extracted game assets are not stored in this repository. Addresses and hashes below are transcribed from the reports; re-verify against the pinned local build before using them in code. No game binaries or extracted assets are committed here, in keeping with [HP-POL-003](../Lexicon/guides/HP-POL-003-clean-room-and-ip.md) and [ADR 0023](../Lexicon/decisions/0023-code-analysis-with-ghidra.md).

## 2. Script and resource evidence

### 2.1 Existing Player2 script pathway

**CONFIRMED IN THE INSPECTED GAME-LUA ARCHIVE:**

- `TppPlayer2InitializeScript.lua` exists under the TPP player GameObject resources.
- `start2nd.lua` loads that initialization script.
- The initialization script registers callback functions through `Player.RegisterScriptFunc(...)`.
- Story mission `s10010` addresses a `TppPlayer2` GameObject using both indexed and named forms, including `{ type = "TppPlayer2", index = 0 }` and `GameObject.GetGameObjectId("TppPlayer2", "Player")`.
- The mission sends a `Warp` command to that object.

This confirms a real Player2 script/GameObject path in the inspected game context. It does not establish a general-purpose free-roam spawn API or arbitrary instance capacity.

### 2.2 Retail single-player and two-player resource packages

JO-INV-10 located two separate retail packages:

| Package | Retail package path |
|---|---|
| `PKG_0288` | `Assets/tpp/pack/player/game_object/single_player_game_obj.fpkd` |
| `PKG_0290` | `Assets/tpp/pack/player/game_object/two_players_game_obj.fpkd` |

Their embedded FOX2 paths are:

- `Assets/tpp/level_asset/chara/player/game_object/single_player_game_obj.fox2`
- `Assets/tpp/level_asset/chara/player/game_object/two_players_game_obj.fox2`

Both files are 2,224 bytes and begin with `f2 62 6f 78 35` (`box5`).

| Resource | SHA-256 |
|---|---|
| `single_player_game_obj.fox2` | `ce69d9f9edfbccee541fe5385cc21f437d091dd0934aaaae14a9d0e73415b921` |
| `two_players_game_obj.fox2` | `a3d6b12dc2bcb30e2e3a46966200fb7ca20ea1fadff4f5496f8b73add56b2876` |

**CONFIRMED:** the original 2,224-byte pair is distinct and differs at 12 byte positions. The supplied 2026-12-11 FoxKit report confirms the `PlayerGameObject` Entity properties: `typeName=TppPlayer2`, `groupId=0`, `totalCount=1/2` and `realizedCount=1/2`. The linked player parameter values shown in that report are identical. Its raw-byte/decoder/FoxKit agreement is documented in [the JO-INV-12 structural investigation](fox2-player2-structural-investigation.md#8-evidence-update--2026-12-11-parser-backed-count-confirmation).

A second, separately supplied 2,128-byte pair includes FoxKit `.asset` exports that directly show the same named property values. Its hashes and six differing byte offsets are recorded in the JO-INV-12 update. Do not mix the 2,128-byte pair's hashes/offsets with the 2,224-byte retail pair.

**CONFIRMED AT CONFIGURATION LEVEL:** both supplied pairs configure one serialized `PlayerGameObject` of type `TppPlayer2`, with `totalCount` and `realizedCount` changing from 1 to 2. The listed player parameters remain unchanged.

**INFERRED:** the two-player variant asks the GameObject system to realize two instances from the same `TppPlayer2` definition. This remains a configuration interpretation, not proof of engine runtime behavior.

**UNKNOWN:** what the two count fields cause in the engine, which mode loads the two-player package, whether ordinary free roam uses it, whether two live instances are created, valid index range/maximum count, and whether identity, input, camera, HUD and lifecycle are independent. The 2,128-byte and 2,224-byte pairs are separate export/evidence sets; provenance for the additional 2,128-byte pair relative to the retail package pair is not established here.

The two FPKD manifests each list their corresponding FOX2 file as the package entry and have empty `References` collections in the inspected manifest export. That does not identify which mission or mode loads either package.

### 2.3 Other relevant retail resources

JO-INV-10 also located:

| Package | Relevant contents |
|---|---|
| `PKG_0299` | `TppPlayer2Facial.mtar` |
| `PKG_0309` | `TppPlayer2_layers.mog`, `player2_camera_anim.caar`, `player2_resident.mtar` |
| `PKG_0579` | `Soldier2_layers.mog`, `Soldier_common.mtar`, `npc_human_common.mtar` |
| `PKG_0580` | `Soldier2Motion2.fox2`, `tpp_speech.fox2` |

These establish that Player2 and Soldier2 have dedicated resource families. Resource presence is not runtime activation proof.

JO-INV-10 scan limitations must remain attached to its results: the scanner undercounted FOX2 files because its first counter ran before archive extraction; 36 packages were marked as missing output despite GzsTool exit code zero; and FOX2 contents were string-scanned, not structurally decoded. The scan covered 2,494 post-unpack files from the selected candidate packages, not every game resource.

## 3. Native Player2 subsystem in retail executable

The retail executable contains a substantial native Player2 implementation. Identified types include:

- `Player2Utility`, `Player2Impl`, `Player2GameObjectImpl`
- `Player2BlockController`, `Player2InstanceSettings`
- `TppPlayer2Parameter`, `TppPlayer2LocatorParameter`
- `Player2GlobalSettings`, `Player2PadOperatorController`, `Player2PadOperatorControllerImpl`
- `Player2CameraParameterSystem`, `TppPlayer2ModelController`, `TppPlayer2ActionCommandHandler`

The broad static scan reported 139,191 functions and 266,479 call-graph edges. A Player2-focused scan covered 1,646 functions. These are analysis inventory figures, not object counts or runtime capacity.

### 3.1 GameObject lifecycle and setup

The class report identifies 107 methods on `Player2GameObjectImpl`. Relevant methods include:

- `AllocResourcesImpl`
- `InitializeWithoutParts`
- `ExecuteSerially`
- `ProcessSignal`
- `UpdatePartsStatus`
- `SetupCamera`

The inspected `AllocResourcesImpl` path performs resource setup, obtains the Player2 input interface, creates the pad-operator controller, and invokes realizer/camera-related setup. `Player2Impl::InitializeWithoutParts` creates animation-controller/plugin state; `SetUpParts` loads character parts and associated resources. `ExecuteSerially` contains per-frame/update work.

This establishes that Player2 is a substantial native engine subsystem, not merely a Lua name. It does not establish that its lifecycle is callable as a general free-roam spawn operation.

### 3.2 Block-controller creation path

Reported retail addresses:

| Function | Address | Size | Current interpretation |
|---|---:|---:|---|
| `Player2BlockController::RequestToCreateInstance` | `0x1409B59D0` | 50 B | Wrapper/request entry |
| `BlockControllerImpl::RequestToCreateInstance` | `0x1409B5810` | 434 B | Resolves package/configuration and global settings |
| `BlockControllerImpl::CreateNewInstanceNew` | `0x1409B1630` | 786 B | Native instance construction path |
| `Player2GlobalSettings::SetGlobalSettingsAtIndex` | `0x1409B95B0` | 21 B | Per-index settings write |

The inspected request path calls `GetFpkPathFromTable` and `Player2GlobalSettings::SetGlobalSettingsAtIndex`. The wrapper's reported direct caller includes `BlockControllerDataBody::DataWasModifiedInEditor`, which raises an editor/data-configuration possibility. The runtime call graph, vtable dispatch and serialized FOX2 activation path have not been fully traced.

`Player2InstanceSettings::RegisterSubEntity` exists at `0x1409B92B0`; it appears related to property/configuration registration. It is not evidence of a maximum instance count.

### 3.3 Instance identity and limits

`Player2GameObjectImpl` fields at offsets `+0x224`, `+0x228`, `+0x22c` and `+0x230` are read or written in the reports, but their semantics are not fully established. The allocation path writes the `+0x224` value and calls `PlayerInfoService::SetLocalPlayerId` with it; see [Player2 input and identity](player2-input-and-identity.md).

A generic error string mentions an instance index exceeding `maxInstanceCount`, but the reported callers are Quiet2-related classes, not proven Player2 callers. `SessionImpl2::GetMaxMemberCount` is a separate session method and has not been shown to return the Player2 instance cap.

**UNKNOWN:** maximum live Player2 count, valid index range, behavior for index 2+, and teardown/reuse semantics.

## 4. Synchronization and session foundations

Retail TPP contains native session and synchronization symbols, including:

- `SessionImpl2::PrepareP2pConnection`, `UpdateClientConnectP2p`, `InitAcceptedMember`, `GetMemberCount`, `GetMaxMemberCount`, `IsHost`
- `TransceiverManagerImpl::Peer::Send`, `UdpMux::OnEventSteam`
- `tpp::gm::player::impl::SynchronizerImpl` methods for initialization, spawn condition, damage, event logs and member-index updates
- server synchronization methods for server, Mother Base and soldier-bin state

This confirms that retail TPP contains native online/session/synchronization infrastructure. It does not prove that the FOB-oriented pathways can be enabled in ordinary free roam, that they support JO's intended player model, or that they can support 16 Player2 instances.

The Ghidra report for the Lua session library found that `StartNetSynchronizer`, `SyncedExecute` and `EnableMultiPlaySession` resolve to a shared three-byte do-nothing function in this build. This is a finding about those Lua entry points, not proof that all native synchronization is absent: the game's own online modes can use native paths that are not exposed through those Lua stubs. See [Exe analysis](exe-analysis.md).

## 5. Camera and HUD

`Player2GameObjectImpl::SetupCamera` creates a camera animation player and registers a callback with the global `CameraSelector`. This confirms Player2 camera participation.

It does **not** establish multiple independently owned camera instances, split-screen support, or per-player HUD contexts. Camera selection may still be globally singular. Pause, inventory, iDroid, menus, cutscenes and other UI systems may also assume one local player.

**UNKNOWN:** camera ownership, concurrent camera selection, and whether a remote Player2 can avoid local-camera activation.

## 6. Prior-art runtime observations

The inspected third-party prior-art material reported:

- A two-`TppPlayer2` test in a minimally populated, geometry-focused single-player mission after adding a second Player2 entry to the FOX2 configuration.
- Attempts to start more than two players failed during startup; the exact failure cause was not established.
- The sparse test was not ordinary free roam and did not prove broad mission compatibility.
- The implementation supplemented existing game online/FOB behavior with its own networking layer for selected data.

These are attributed third-party observations, not independently reproduced JO results. They make two Player2 instances a credible test target; they do not prove a general engine capacity of two, a hard limit of two, or a path to 16.

The prior-art source audit also reported free-roam incompatibilities such as trigger/client crashes, unique hostage-dialogue problems, decoy/animal failures, and host/client mission-script branches. Treat these as reported test limitations, not a complete census of all missions.

## 7. Keep MGO3 and Survive evidence separate

### MGO3

MGO3 is a separate executable and game mode. The supplied `mgsvmgo-*.tsv` export contains useful string leads such as `GAME_OBJECT_TYPE_PLAYER2`, `GetPlayerBySessionIndex`, `GetPlayerByInstanceIndex`, `max_player_num` and `player_count`. However, the export is materially contaminated by debug/metadata sections: most function records and string references point into `.debug$P` or `.tls$`, not verified executable function bodies.

**Conclusion:** MGO3 shares FOX Engine lineage and related naming concepts, but the current TSV export does not establish its call paths or prove that TPP supports MGO3's player capacity. A valid comparison requires executable-section analysis and verified code references.

### Metal Gear Survive

Survive is a potentially useful FOX Engine comparison because its shipped online mode supports four-player co-op. The reviewed public research found modding/tooling support but no confirmed public executable-level reverse-engineering of its player/session architecture. It remains a future comparison target, not evidence that TPP can inherit a four-player implementation.

## 8. Helicopter and non-Snake character compatibility

The prior-art audit found a Lua `RideHelicopter` handler that delegates to `Player.SetHeliToInsideParam`, passing a mission-clear parameter. Story scripts also contain `RideHelicopter` and `RideHelicopterWithHuman` variants.

This establishes a Lua-side helicopter entry path in the inspected source. It does not reveal the full engine seat attachment, door exit, jump, animation or camera state machine. Dedicated Player2 motion resources do not prove that arbitrary recruited staff or Soldier2 models have compatible boarding/exit animations.

**UNKNOWN:** whether non-Snake Player2/Soldier2 models can board, remain seated, and exit/jump reliably. This requires a controlled runtime test with Snake and at least one recruited staff character.

## 9. Current evidence assessment

| Question | Finding | Status |
|---|---|---|
| Does retail TPP contain a native Player2 subsystem? | Yes; native classes, methods and resource families are present. | CONFIRMED |
| Does retail TPP contain a separately packaged two-player FOX2 variant? | Yes; distinct package and byte-level differences verified. | CONFIRMED |
| Do the changed FOX2 bytes encode instance counts? | Plausible, not structurally mapped. | UNKNOWN |
| Is the native creation path understood end-to-end? | Important functions identified; runtime loader/activation path incomplete. | PARTIAL |
| Can two Player2 objects coexist in a sparse mission? | Reported by third-party prior art; not independently reproduced here. | OBSERVED / NOT REPRODUCED |
| Does ordinary free roam load and support a second Player2? | Not established. | UNKNOWN |
| Can each Player2 use an independent controller? | Adapter chain found; independent source assignment not proven. | UNKNOWN |
| Are camera and HUD independently owned? | Camera registration exists; ownership remains unknown. | UNKNOWN |
| Does TPP support 3–16 Player2 instances? | No evidence establishes this. | UNKNOWN |
| Does MGO3 prove TPP's 16-player capacity? | No; separate executable and weak current MGO static export. | NOT ESTABLISHED |

## 10. Next investigations

1. **Complete JO-INV-12:** export both retail FOX2 resources to structural XML with FoxKit, preserve untouched exports, and map every changed field. The planned script alone is not a completed decode.
2. **Trace the loader:** connect FOX2 deserialization, `TppPlayer2BlockControllerDataBody`, `Player2InstanceSettings`, `RequestToCreateInstance` and `CreateNewInstanceNew`; distinguish editor-only paths from runtime mission loading.
3. **Find package consumers:** search retail manifests and mission/mode configuration for `two_players_game_obj` and identify which mode loads it.
4. **Prove offline creation:** controlled test that observes object creation, index assignment, activation, model/animation and cleanup in a minimal mission before attempting free roam.
5. **Resolve input identity:** determine whether each Player2 receives a separate input stream and whether `SetLocalPlayerId` is process-global.
6. **Resolve camera/HUD ownership:** trace `CameraSelector` and UI assumptions.
7. **Scale only after proof:** test 3, then 4, 8 and 16; do not infer capacity from session symbols or FOX2 names.
8. **Compare Soldier2 as an alternative:** establish whether a Soldier2 can be driven as a deterministic remote puppet with AI/action logic suppressed.
9. **Test helicopter behavior:** separate boarding, seated idle, takeoff/landing, door opening, exit/jump and camera outcomes.
10. **Measure performance:** per-character frame time, memory/VRAM and network bandwidth only after a stable runtime character exists.

## Sources and related notes

- [Exe analysis](exe-analysis.md) — retail TPP 1.0.15.4 Ghidra findings.
- [Launch and second player](launch-and-second-player.md) — launch/session context and original R2/R3 framing.
- [MGO3 and FOB network facts](mgo-and-fob-network.md) — separate executable and online-mode research.
- [Prior-art study: Dynamite](prior-art/dynamite.md) — third-party behavior and limitations, kept separate from JO implementation.
- [DDT implementation audit](prior-art/diamond-dogs-together-implementation-audit.md) — native partner-puppet architecture, input isolation and limits of its experimental multi-slot work.
- [Reserve-soldier system](reserve-soldier-pool.md) — IH reserve object pool and its limits.
- [Player2 input and identity](player2-input-and-identity.md) — Quark/TppPlayerPad chain and unresolved ownership.
- Internal evidence artifacts reviewed: JO-INV-03 through JO-INV-07, JO-INV-10, JO-INV-11, FoxRE hash dumps, and the 2026-12-09 research handoff. No raw game binary or extracted asset is included in this repository.


## 11. FOX2 decode status and next evidence (JO-INV-12)

The retail two-player FOX2 has **not** yet been structurally decoded in the reviewed repository evidence. The 12 byte differences are established, but no offset-to-property mapping is established. The readable strings `realizedCount` and `totalCount` do not prove that offsets 0x220 or 0x250 represent those fields.

The public wiki adds two useful leads: FoxTool/FoxKit conversion of FOX2 to XML, and `Fox.ExportSerializeInfo()` for serialized type metadata. See [JO-INV-12](fox2-player2-structural-investigation.md). Its required output is a normalized property-level diff, explicit mapping/confidence for all 12 offsets, and a runtime package-selection trace. No raw extracted asset or generated game-derived XML belongs in Git.

The Dynamite audit's `two_player2_instances.fox2.xml` is mod-side supplementation referencing the retail-named two-player package. Keep it separate from the two retail FOX2 files; it is prior art, not proof of retail provenance or a required JO implementation.

## 12. Quark ownership status (JO-INV-13)

The wiki describes Quark as a global registry initialized during game startup. JO's Player2 trace obtains a `TppPlayerPad` interface through a Quark descriptor and stores the pointer on the Player2 GameObject. This does not resolve interface ownership. See [JO-INV-13](quark-player2-ownership.md) for the concrete implementation/vtable trace and runtime isolation plan.

## 13. Engineering handoff

For the current two-player Bronze gate, the immediate critical path is:
1. Read-only baseline and exact executable pin.
2. FOX2 structural decode and package dependency audit.
3. Runtime package-selection and native creation call-chain trace.
4. Only then, a reversible local Player2 activation experiment under the existing approval gate.
5. Actor visibility/lifecycle.
6. Quark/TppPlayerPad ownership and synthetic input isolation.
7. Only after these pass, connect the already host-tested Packline path to the native actor.

The project is not blocked on more general desk research. It is blocked on specific structural and runtime proof. Do not start remote input or networking ahead of these gates.
