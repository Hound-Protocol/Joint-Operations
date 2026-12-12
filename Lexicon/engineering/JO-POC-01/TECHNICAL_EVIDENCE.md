# JO-POC-01 — Technical Evidence Register

**Target:** Retail MGSV PC 1.0.15.4  
**Purpose:** Separate available research evidence from implementation assumptions.  
**Rule:** Revalidate static-analysis addresses and object layouts against the exact local executable before using them.

## 1. Native Player2 subsystem

**CONFIRMED in supplied static-analysis reports:** retail executable symbols/classes include:

- `Player2Utility`
- `Player2Impl`
- `Player2GameObjectImpl`
- `Player2BlockController`
- `Player2InstanceSettings`
- `TppPlayer2Parameter`
- `TppPlayer2LocatorParameter`
- `Player2GlobalSettings`
- `Player2PadOperatorController`
- `Player2PadOperatorControllerImpl`
- `Player2CameraParameterSystem`
- `TppPlayer2ModelController`
- `TppPlayer2ActionCommandHandler`

Reported call-chain evidence includes Player2 block creation, resource loading, global settings assignment, model/parts setup, camera setup and creation of a Player2 pad-operator controller.

These symbols demonstrate that a native Player2 subsystem exists. They do not prove that the subsystem can be activated in arbitrary open-free-roam contexts.

### Address caution

Previously reported addresses include:

| Function | Reported address |
|---|---:|
| `Player2BlockController::RequestToCreateInstance` | `0x1409B59D0` |
| `BlockControllerImpl::RequestToCreateInstance` | `0x1409B5810` |
| `BlockControllerImpl::CreateNewInstanceNew` | `0x1409B1630` |
| `Player2PadOperatorController::Create` | `0x140AFC770` |

Treat these as research leads only. Revalidate symbol identity, function boundaries, callers, signatures and executable-relative addressing before implementation. Do not copy an address into a hook solely because it appears in a report.

## 2. Retail two-player FOX2 resources

Retail package paths:

```
Assets/tpp/pack/player/game_object/
    single_player_game_obj.fpkd
    two_players_game_obj.fpkd
```

The extracted FOX2 variants are distinct and have 12 differing byte offsets. Two reported offsets contain `0x01` in the single-player variant and `0x02` in the two-player variant.

**UNKNOWN:** exact semantic mapping of those bytes to FOX2 properties. Do not assign them to `totalCount`, `realizedCount`, ownership or instance capacity without structural decode.

Required next evidence:

1. Parse both FOX2 files with a validated tool.
2. Export comparable structured representations.
3. Map each differing byte to its owning property/field.
4. Trace which package/configuration the free-roam runtime actually loads.
5. Verify whether resource selection alone is sufficient or whether native initialization is also required.

## 3. Player2 input interface

Static-analysis reports reconstruct this relationship:

```
Player2GameObjectImpl::AllocResourcesImpl
  -> obtains Quark interface descriptor 0xff962577096f
  -> stores interface pointer at Player2GameObjectImpl +0xD0
  -> creates Player2PadOperatorController

Player2PadOperatorControllerImpl
  -> resolves owner-associated interface
  -> reads axes/button state through virtual methods
  -> updates Player2 movement status
```

The supplied FoxRE hash database identifies descriptor `0xff962577096f` as `TppPlayerPad`.

**CONFIRMED within the supplied static trace:** Player2's controller reads through an owner-associated TppPlayerPad interface.

**UNKNOWN:**
- Whether the underlying input stream is independently selectable per Player2.
- Whether the Quark interface is unique or shared.
- How pad/device selection is performed below the interface.
- Whether a synthetic or network-fed adapter can be substituted safely.
- Whether input is sampled from a global device state.
- Whether update scheduling permits safe injection.

An object-owned interface pointer is not proof of independent input.

## 4. Player identity risk

The reported Player2 allocation path calls:

```
PlayerInfoService::SetLocalPlayerId(*(uint *)(this + 0x224))
```

The storage duration and scope of the value written by this function have not been established.

**Risk hypothesis:** multiple Player2 allocation paths could overwrite a shared local-player identity.

Required trace:

1. Inspect setter implementation and actual storage.
2. Find every writer and reader.
3. Establish global, thread-local, session-level or object-level scope.
4. Observe identity values during a controlled Player2 creation test.
5. Determine whether any change affects ordinary Snake or Player2 ownership.

Do not patch around this until the storage model is understood.

## 5. DDT prior-art observations

The JO DDT audit reports that Diamond Dogs Together uses a native Player2 partner actor and drives its update path with remote input. Its implementation contains strict two-instance/local-index assumptions in the audited path.

Use this as architectural prior art only. Its limits are implementation guards, not proof of the engine's maximum capacity.

No third-party source may be copied, ported or mechanically translated into JO. See the existing prior-art audit and clean-room policy.

## 6. Camera and actor lifecycle

Player2-related camera setup and camera-selector registration appear in static analysis. This does not prove independent local camera ownership or guarantee that creating Player2 will leave Snake's camera unchanged.

Runtime tests must observe:

- Local camera continuity.
- Player2 camera registration side effects.
- Actor visibility and animation.
- Resource allocation and release.
- Despawn/recreate behaviour.
- Free-roam area loading and transitions.

## 7. Evidence sources in this repository

- [Native Player2 architecture](../../../research/native-player2-architecture.md)
- [Player2 input and identity](../../../research/player2-input-and-identity.md)
- [Diamond Dogs Together implementation audit](../../../research/prior-art/diamond-dogs-together-implementation-audit.md)
- [ADR 0027 — Bronze 1 scope and native build](../../decisions/0027-bronze-scope-and-native-build.md)
- [Packline networking design](../../packline.md)
- [ADR 0025 — local game-derived build policy](../../decisions/0025-ddt-style-local-build.md)

## 8. Evidence change log

Update this file when new evidence changes a claim. Record the task ID, game build, evidence artifact and status. Do not silently promote an inference to confirmed.


## 9. FOX2 and package evidence — JO-INV-12

FoxKit exports now confirm that the `PlayerGameObject` entity is type `TppPlayer2`, `groupId` 0, with `totalCount` and `realizedCount` changing from 1 to 2 in the two-player variant. The linked `TppPlayer2Parameter` values recorded in the supplied exports remain unchanged. Two distinct pairs are documented: a 2,128-byte pair with six changed bytes and a 2,224-byte pair described in the PDF/report with 12 changed bytes. Their hashes, bookkeeping changes and provenance must remain separate.

**Confirmed:** property-level mapping of the two count fields in the supplied FoxKit evidence. **Unknown:** what the engine does with each field, which package free roam loads, whether two live actors are created, and whether their identities/input are independent. This is not proof of a runtime second player. See [JO-INV-12](../../../research/fox2-player2-structural-investigation.md) and the [count-evidence addendum](../../../research/fox2-player2-count-evidence-addendum.md).

The wiki documents FOX2 conversion tooling and `Fox.ExportSerializeInfo()`. These remain investigation methods. The Dynamite `two_player2_instances.fox2.xml` is a separate mod-side definition and must not be presented as a retail file.

## 10. Quark and TppPlayerPad — JO-INV-13

The static trace identifies descriptor `0xff962577096f` as `TppPlayerPad` and records its pointer at Player2GameObjectImpl +0xD0. The public Quark reference describes a global subsystem registry. Neither fact proves whether the returned interface is unique per Player2.

Before adapter implementation, the team must identify the concrete implementation, creator/collector lifetime, device-selection path, update context and PlayerInfo identity storage scope. See [JO-INV-13](../../../research/quark-player2-ownership.md).

## 11. Runtime resource and creation chain still open

The public wiki's level-data creation description is a lead. The 1.0.15.4 runtime path must be traced from the actual free-roam package request through FOX2 deserialization, block-controller data, Player2 request, instance construction, resource allocation, activation and teardown. A static editor callback caller is not sufficient proof of runtime invocation.

## 12. Wiki-derived constraints

- Wiki function addresses target 1.0.15.3 and must not be reused directly.
- Wiki Quark offsets are examples and must not be transplanted.
- FOB synchronizer behavior is not automatically available in free roam.
- `Fox.ExportSerializeInfo()` is a local research aid, not a Bronze runtime dependency.
- Use function-body matching, vtable/cross-reference corroboration and runtime stack evidence where available.
