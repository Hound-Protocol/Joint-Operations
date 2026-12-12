# JO-INV-12 — FOX2 structure, Player2 configuration and load path

Author: Joint Operations research · Date: 2026-12-11 · Target: retail Steam TPP PC 1.0.15.4 · Status: count-field mapping confirmed in two supplied export pairs; runtime semantics and load trace OPEN

**Evidence update:** The 2026-12-11 [FOX2 count-evidence addendum](fox2-player2-count-evidence-addendum.md) records two separate file pairs. FoxKit exports confirm that `totalCount` and `realizedCount` change 1 → 2 in both pairs. Do not conflate their sizes, hashes or bookkeeping differences. This confirms the property mapping, but not the engine semantics or runtime creation of two actors.

## Question

What do the retail single-player and two-player GameObject FOX2 resources actually configure, how are their fields serialized, and how does the selected resource reach native Player2 construction in an ordinary free-roam runtime?

## Executive finding

Retail TPP contains two distinct packaged GameObject configurations:

- `single_player_game_obj.fox2` in `PKG_0288`
- `two_players_game_obj.fox2` in `PKG_0290`

The files are each 2,224 bytes, have distinct SHA-256 hashes, and differ at exactly 12 byte offsets. The two-player file changes two bytes from `0x01` to `0x02` at offsets `0x220` and `0x250`.

This original comparison is now supplemented by the 2026-12-11 FoxKit evidence: the two count value locations are mapped to `totalCount` and `realizedCount` for both supplied pairs. The full FOX2 schema and runtime semantics are still not decoded. Do not treat either property as a proven runtime maximum or proof of a spawned instance.

## 1. Provenance: keep evidence sources separate

### Retail evidence

Package paths:

```
Assets/tpp/pack/player/game_object/single_player_game_obj.fpkd
Assets/tpp/pack/player/game_object/two_players_game_obj.fpkd
```

Embedded FOX2 paths:

```
Assets/tpp/level_asset/chara/player/game_object/single_player_game_obj.fox2
Assets/tpp/level_asset/chara/player/game_object/two_players_game_obj.fox2
```

SHA-256:

| File | SHA-256 |
|---|---|
| single_player_game_obj.fox2 | `ce69d9f9edfbccee541fe5385cc21f437d091dd0934aaaae14a9d0e73415b921` |
| two_players_game_obj.fox2 | `a3d6b12dc2bcb30e2e3a46966200fb7ca20ea1fadff4f5496f8b73add56b2876` |

Both begin with `f2 62 6f 78 35` (`box5`). Exact differing decimal offsets: 50, 51, 248, 249, 274, 275, 544, 592, 674, 675, 1242, 1243. Offsets 544 (`0x220`) and 592 (`0x250`) are `0x01` in the single-player file and `0x02` in the two-player file.

Readable identifiers include `TppPlayer2`, `TppPlayer2Parameter`, `PlayerGameObject`, `motionGraphFile`, `realizedCount`, `totalCount`, `partsType`, `owner` and `parameters`. String presence does not map a byte offset to a field.

The inspected FPKD manifest exports list the corresponding FOX2 as the package entry and show empty `References` collections. This is not a complete runtime dependency graph and does not identify which mission/mode requests the package.

### Third-party supplementation — do not conflate with retail

The separate Dynamite source audit found an additional mod-side FOX2 XML definition named `two_player2_instances.fox2.xml`, which defines a `TppPlayer2BlockControllerData` object and references the retail-named `two_players_game_obj.fpk` package path. Dynamite also supplies additional Player2-related resources/configuration in its own mod implementation.

This is evidence that Dynamite supplemented its implementation with mod-side configuration. It is **not** evidence that the retail FOX2 files were themselves sourced from Dynamite, nor that JO must reproduce Dynamite's exact resource layout. Keep the retail extraction, Dynamite audit and DDT audit as three separate evidence classes. See [Dynamite prior-art note](prior-art/dynamite.md) and [DDT implementation audit](prior-art/diamond-dogs-together-implementation-audit.md).

## 2. What the MGSV Modding Wiki adds

The public wiki documents:
- FOX2 as binary Fox Engine entity data, with FoxTool/FoxKit conversion to XML and back.
- FPK/FPKD package roles and package manifests.
- `Fox.ExportSerializeInfo()`, which can export serialized type metadata to `tmp/Tpp_edb_win64.xml` when invoked from Lua with a `tmp` directory present. The wiki says this helper requires no executable patch.
- The wiki's `Fox.ExportSymbols` method is debug-flag gated and documented against 1.0.15.3; it is not required for this investigation.

Source: https://mgsvmodding.wiki/Export_Symbols/ and https://mgsvmodding.wiki/File_Formats/. This is public reference material, not proof that the exported EDB contains every FOX2 schema field or that a given type name maps to a particular binary offset.

## 3. Required structural decode procedure

Perform all extraction locally from the tester's own retail 1.0.15.4 installation. Do not commit raw game files, extracted FOX2, generated game-derived XML, or proprietary binaries.

1. Record executable version/hash, package path, extraction tool and version, and original file SHA-256.
2. Preserve untouched copies of both FOX2 files and their package manifests outside the repository.
3. Convert each FOX2 with a validated FoxTool/FoxKit version to XML. Record tool version and command/UI steps. If conversion fails, capture the exact error and do not hand-edit binary data.
4. Export serialization metadata with `Fox.ExportSerializeInfo()` only if a safe, already-approved Lua route is available. Bronze itself has no JO Lua runtime dependency; this is a local research helper, not a proposed runtime dependency.
5. Produce a normalized structural diff of the two XML outputs: entity type, property name, serialized type, value, array/collection size, nested object, resource reference and ordering.
6. Map each of the 12 binary offsets to a field only by correlating parser output/format structure and controlled single-field changes. Keep offset-to-field mapping UNKNOWN if the parser does not expose a defensible correspondence.
7. Record whether XML round-trip (decode then encode) is byte-identical. If not, document normalization differences and prove the re-encoded resource is accepted by the game before considering it usable.
8. Compare the two-player FOX2 against Dynamite's XML definition as a separate reference. Report shared names/structure and differences; do not copy code or assets.
9. Keep an evidence table with offset, old byte, new byte, candidate field, mapping method, confidence, and independent reviewer.

## 4. Runtime resource-load trace

The structural decode is only half the task. Trace the selected package from runtime request to object creation.

Known retail Player2 path leads from the current Ghidra reports:

- `Player2BlockController::RequestToCreateInstance` — reported address `0x1409B59D0`
- `BlockControllerImpl::RequestToCreateInstance` — reported address `0x1409B5810`
- `BlockControllerImpl::CreateNewInstanceNew` — reported address `0x1409B1630`
- `Player2GlobalSettings::SetGlobalSettingsAtIndex` — reported address `0x1409B95B0`
- `Player2InstanceSettings::RegisterSubEntity` — reported address `0x1409B92B0`

Addresses are leads from the 1.0.15.4 research reports, not hook-ready addresses. Revalidate each function boundary, signature, caller and executable build in the local Ghidra project.

The public wiki describes GameObject construction from level data through `GameObjectDataBody::SetUpGameObject` and `fox::gm::CreateGameObject`, followed by `Player2GameObjectImpl::AllocResources`. Treat this as a call-chain hypothesis to verify in 1.0.15.4, not a substitute for our trace.

Trace and document:
- Who requests the relevant package/configuration in free roam.
- Whether the two-player package is loaded at all in free roam.
- How FOX2 data becomes the relevant block-controller data object.
- Which code calls the Player2 request wrapper at runtime (not only editor/data-modified callers).
- Whether the request is gated by mode, level, block state, ownership or index.
- How FPK path lookup, global settings, index assignment, allocation, realizer, camera and pad controller setup are connected.
- Whether teardown releases every allocation and permits safe recreation.

Use Ghidra static xrefs and decompiler first. Use runtime debugger breakpoints/traces only after a read-only baseline and approved test plan. Distinguish editor-only paths from retail runtime paths.

## 5. Questions that must remain open until evidence exists

The 2026-12-11 FoxKit evidence update resolves the named count-property mapping for both supplied pairs. The following questions remain open:

- Which level/mode requests the two-player package?
- Can the two-player package be loaded or its configuration instantiated in ordinary free roam?
- What do `totalCount` and `realizedCount` cause operationally in the engine (allocation, realization, startup behavior or another lifecycle stage)?
- Does the engine create two live Player2 objects from this configuration, and what are their runtime identities?
- Is a second Player2 entry in level data sufficient, or are global settings, resource registration and lifecycle prerequisites also required?
- What index values are valid? No maximum count is established.
- Are the camera and pad-controller paths safe when a second instance is allocated?
- Are the remaining ID/address/pointer changes in each export pair only serialization bookkeeping, and are both pairs accepted by the retail game?

## 6. Deliverables

- Tool/version and environment record.
- Retail file hash/provenance table (hashes may be recorded; assets themselves stay local).
- Two structural XML exports stored locally, not committed.
- Normalized property-level diff, with all unknowns labelled.
- 12-offset mapping table, even if some rows remain unresolved.
- Runtime package-selection and Player2 creation call graph for 1.0.15.4.
- Exact reproduction steps and rollback.
- A concise recommendation: usable as-is / requires local configuration / blocked / inconclusive.

## 7. Sources and related JO knowledge

- [Native Player2 architecture](native-player2-architecture.md)
- [Player2 input and identity](player2-input-and-identity.md)
- [File formats and tools](file-formats-and-tools.md)
- [MGSV Modding Wiki prior art](prior-art/mgsv-modding-wiki.md)
- [Dynamite prior art](prior-art/dynamite.md)
- [JO-POC-01 technical evidence](../Lexicon/engineering/JO-POC-01/TECHNICAL_EVIDENCE.md)
- [MGSV Modding Wiki — EXE](https://mgsvmodding.wiki/EXE/)
- [MGSV Modding Wiki — Export Symbols](https://mgsvmodding.wiki/Export_Symbols/)
- [MGSV Modding Wiki — File Formats](https://mgsvmodding.wiki/File_Formats/)


---

## 8. Evidence update — 2026-12-11: parser-backed count confirmation

New evidence supplied on 2026-12-11 adds a FoxKit property-level confirmation and a second, distinct FOX2 export pair. Keep the two binary pairs separate; do not combine their hashes, sizes, offsets or bookkeeping differences.

### 8.1 Original retail pair — 2,224 bytes

The accompanying *MGSV FOX2 Report: Single Player vs Two Players* (JO-INV-11/12 comparison) reports that both files were opened in FoxKit and the `PlayerGameObject` Entity window was inspected. The reported property table confirms:

| Property | Single-player | Two-player |
|---|---:|---:|
| `typeName` | `TppPlayer2` | `TppPlayer2` |
| `groupId` | 0 | 0 |
| `totalCount` | 1 | 2 |
| `realizedCount` | 1 | 2 |
| `lifeMax` | 6000 | 6000 |
| `lifeRecoveryPerSecond` | 1000 | 1000 |
| `respawnTime` | 10 | 10 |
| `clipCount` | 30 | 30 |
| `fireInterval` | 0.1001 | 0.1001 |
| `lifeRecoveryCooldownTimer` | 2 | 2 |

The PDF reports that FoxKit's Entity window merges the linked `TppPlayer2Parameter` values into the `PlayerGameObject` view. It also reports agreement between raw-byte analysis, the standalone JO-INV-12 decoder and FoxKit. See the supplied report, pages 2–3.

**Evidence correction:** the earlier statement in this document that no verified structural property mapping was available is superseded for this 2,224-byte pair by the supplied FoxKit report. The JO-INV-12 text/CSV alone still describes its own value-field mapping as positional inference and explicitly requests FoxKit confirmation. The PDF supplies that additional confirmation; preserve the distinction between the report's claims and the contents of the script output.

### 8.2 Additional uploaded pair — 2,128 bytes

The separately supplied `asset.zip` contains:

- `single_player_game_obj.fox2` — 2,128 bytes; SHA-256 `42e57e6dc04b072d96b58838cc0a5b4127a6a09ce178562f050a0b31eee5dc24`
- `two_players_game_obj.fox2` — 2,128 bytes; SHA-256 `1b18e67b131ac2efdee6dd89fcc44794294db4e7f3232a81f76bfa9e5d944d3c`
- Corresponding FoxKit `.asset` exports for both files.

The FoxKit exports directly name the properties and show the same `PlayerGameObject` configuration:

| Property | Single-player export | Two-player export |
|---|---:|---:|
| `typeName` | `TppPlayer2` | `TppPlayer2` |
| `groupId` | 0 | 0 |
| `totalCount` | 1 | 2 |
| `realizedCount` | 1 | 2 |
| `lifeMax` | 6000 | 6000 |
| `lifeRecoveryPerSecond` | 1000 | 1000 |
| `respawnTime` | 10 | 10 |
| `clipCount` | 30 | 30 |
| `fireInterval` | 0.1001 | 0.1001 |
| `lifeRecoveryCooldownTimer` | 2 | 2 |

The raw 2,128-byte pair differs at six byte offsets only:

| Offset | Single | Two-player | Interpretation |
|---|---:|---:|---|
| `0x0F8` | `00` | `50` | Pointer low byte to entity 4 |
| `0x0F9` | `74` | `75` | Pointer next byte to entity 4 |
| `0x220` | `01` | `02` | `totalCount` value |
| `0x250` | `01` | `02` | `realizedCount` value |
| `0x4CA` | `00` | `50` | Entity 4 address low byte |
| `0x4CB` | `74` | `75` | Entity 4 address next byte |

The entity IDs do not change in this pair. The DataSet pointer and entity 4 address both resolve to `0x03177400` in the single-player export and `0x03177550` in the two-player export. The FoxKit exports show different `DataSetGuid` values; treat these as export/dataset identity metadata, not player behavior.

### 8.3 Combined conclusion and limits

**CONFIRMED at the data/configuration level:** two separately supplied single-player/two-player FOX2 pairs both show a `TppPlayer2` `PlayerGameObject` whose `totalCount` and `realizedCount` values change from 1 to 2. The supplied FoxKit report confirms the named property mapping for the 2,224-byte pair; the accompanying FoxKit `.asset` exports directly show the named values for the 2,128-byte pair. Player parameter values listed above remain unchanged.

**SUPPORTED INTERPRETATION:** the two-player variant configures two instances of the same `TppPlayer2` GameObject type from one serialized GameObject definition. This is a configuration-level interpretation, not a runtime observation.

**STILL UNKNOWN:** what `totalCount` and `realizedCount` mean operationally in the engine; whether both instances are created at startup; which mission/mode loads either pair; whether free roam accepts/uses the two-player variant; valid instance indices and maximum count; independent identity, pad ownership, camera/HUD ownership, teardown and recreation; and whether a patched resource is accepted by the game.

Do not infer runtime spawn behavior or 16-player capacity from these fields.

### 8.4 Next investigation

The next static task is to trace both named properties from FOX2/GameObject deserialization into the native registration/realization path, starting with the already identified `Player2InstanceSettings::RegisterSubEntity` and its callers/readers. Also trace the package selection path to establish whether the two-player resource is requested in ordinary free roam. This is separate from the existing JO-INV-13 Quark/input-ownership investigation; do not reuse that investigation ID.

No game-memory write or resource patch is authorized by this evidence update. Preserve originals and obtain the lead's explicit go before any runtime modification.
