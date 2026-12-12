# JO-INV-12 Addendum — FOX2 count-field confirmation and evidence reconciliation

Author: Joint Operations research · Date: 2026-12-11 · Target: retail TPP PC 1.0.15.4 · Status: structural count mapping confirmed for two supplied exports; runtime meaning and activation remain open

## Purpose

This addendum records the additional evidence supplied on 2026-12-11. It supplements, and does not silently replace, the original JO-INV-11/12 comparison. Two distinct FOX2 file pairs are now represented in the evidence set. Keep their sizes, hashes, offsets and provenance separate.

## 1. Evidence received

The supplied material comprised:

- `asset.zip`: two 2,128-byte FOX2 files and matching FoxKit `.asset` exports.
- `JO-INV-12_OUTPUT.zip`: a standalone binary-analysis report and changed-byte CSV for a separate 2,224-byte pair.
- `MGSV FOX2 Report Single Player vs Two Players.pdf`: a report for the 2,224-byte pair, including FoxKit Entity-window property confirmation (PDF pages 2–3).

No game-derived binary, FoxKit export, XML, executable, dump or extracted asset is stored in this repository. Only metadata and findings are recorded.

## 2. Pair A — 2,128-byte files supplied in asset.zip

SHA-256:

| File | Size | SHA-256 |
|---|---:|---|
| `single_player_game_obj.fox2` | 2,128 | `42e57e6dc04b072d96b58838cc0a5b4127a6a09ce178562f050a0b31eee5dc24` |
| `two_players_game_obj.fox2` | 2,128 | `1b18e67b131ac2efdee6dd89fcc44794294db4e7f3232a81f76bfa9e5d944d3c` |

A direct byte comparison of the two supplied files found exactly six differing bytes:

| Offset | Single | Two-player | Interpretation |
|---|---:|---:|---|
| `0x0F8` | `00` | `50` | Low byte of pointer to entity 4 |
| `0x0F9` | `74` | `75` | Next byte of pointer to entity 4 |
| `0x220` | `01` | `02` | `totalCount` value area |
| `0x250` | `01` | `02` | `realizedCount` value area |
| `0x4CA` | `00` | `50` | Low byte of entity 4 address |
| `0x4CB` | `74` | `75` | Next byte of entity 4 address |

The pointer/address values represented by those two pairs change from `0x03177400` to `0x03177550`. The DataSet pointer and entity 4's own address agree within each file. No other bytes differ. In particular, entity IDs are unchanged in Pair A.

### FoxKit property confirmation

The matching supplied FoxKit `.asset` exports expose the `PlayerGameObject` GameObject entity with:

| Property | Single-player export | Two-player export |
|---|---:|---:|
| `typeName` | `TppPlayer2` | `TppPlayer2` |
| `groupId` | 0 | 0 |
| `totalCount` | 1 | 2 |
| `realizedCount` | 1 | 2 |

The linked `TppPlayer2Parameter` values shown in both exports are unchanged:

| Parameter | Both exports |
|---|---:|
| `lifeMax` | 6000 |
| `lifeRecoveryPerSecond` | 1000 |
| `respawnTime` | 10 |
| `clipCount` | 30 |
| `fireInterval` | 0.1001 |
| `lifeRecoveryCooldownTimer` | 2 |

The exports have different `DataSetGuid` values and owning dataset names (`single_player_game_obj` and `two_players_game_obj`). Treat these as dataset/export identity metadata, not player-behaviour fields.

**Confirmed for Pair A:** the FoxKit exports explicitly map the two changed value locations to `totalCount` and `realizedCount`, each changing 1 → 2. The binary comparison independently confirms the two value bytes and the separate pointer/address bookkeeping changes.

## 3. Pair B — 2,224-byte files described by JO-INV-12_OUTPUT and the PDF

The report records these SHA-256 values:

| File | Size | SHA-256 |
|---|---:|---|
| `single_player_game_obj.fox2` | 2,224 | `ce69d9f9edfbccee541fe5385cc21f437d091dd0934aaaae14a9d0e73415b921` |
| `two_players_game_obj.fox2` | 2,224 | `a3d6b12dc2bcb30e2e3a46966200fb7ca20ea1fadff4f5496f8b73add56b2876` |

The JO-INV-12 standalone report records 12 differing bytes across seven fields: three entity IDs, the entity-4 pointer and address, plus the two value locations. It records `0x220` and `0x250` changing from `01` to `02`.

The accompanying PDF's FoxKit Entity-window comparison (pages 2–3) explicitly identifies `PlayerGameObject` as type `TppPlayer2`, `groupId = 0`, `totalCount = 1 → 2` and `realizedCount = 1 → 2`. It also reports unchanged Player2 parameters. The PDF says raw-byte analysis, the standalone decoder and FoxKit agree.

**Evidence limitation:** the 2,224-byte raw FOX2 pair itself was not included in the newly uploaded ZIPs. Its hashes and byte findings are therefore recorded from the supplied report/PDF, not independently recomputed in this addendum. The PDF provides the FoxKit property confirmation for this pair.

## 4. Reconciliation — do not merge the pairs

The two pairs are not the same files:

| Detail | Pair A: asset.zip | Pair B: report/PDF |
|---|---:|---:|
| File size | 2,128 bytes | 2,224 bytes |
| Differing bytes | 6 | 12 |
| Count value changes | 2 | 2 |
| Entity ID changes | None | Three reported |
| Pointer/address bookkeeping | 4 bytes | 4 bytes |
| FoxKit property mapping | Supplied `.asset` exports | PDF Entity-window screenshots/table |

Both pairs support the same property-level result: `totalCount` and `realizedCount` change from 1 to 2. Their bookkeeping differences differ and must remain pair-specific. The current evidence does not establish why the file sizes and serialized layouts differ; likely export/package revision or provenance differences must be investigated, not assumed.

## 5. What this establishes — and what it does not

**CONFIRMED within the supplied FOX2/FoxKit evidence:**

1. The serialized GameObject definition is named `PlayerGameObject` and has type `TppPlayer2`.
2. `groupId` remains 0 in the compared FoxKit views.
3. `totalCount` and `realizedCount` each change from 1 to 2 in the two-player variant.
4. The listed Player2 parameter values are identical between the compared exports.
5. The two-player variant is expressed as a count change on the same named GameObject definition; the supplied exports do not show a second separately named PlayerGameObject definition.

**INFERRED, not yet established:**

- The fields likely configure the number of registered/realized instances of the same GameObject type.
- A shared parameter definition may be used for multiple instances. This does not imply shared runtime state.
- The two-player configuration may provide a simpler native route than authoring a second distinct GameObject definition.

**UNKNOWN:**

- The exact engine semantics of `totalCount` versus `realizedCount` (allocation ceiling, requested count, immediate realization, or another lifecycle role).
- Whether the engine actually creates two live instances from this configuration.
- Which mission/mode loads either package, and whether ordinary free roam loads Pair A or Pair B.
- Whether a second instance gets a distinct runtime identity, pad interface, physical input source, camera ownership and teardown path.
- Whether the mechanism supports more than two instances or any particular maximum.
- Whether a modified resource is accepted by the game.

A FOX2 count of two is configuration evidence, not proof of two simultaneous live, independently controlled characters.

## 6. Next investigation

The next static investigation should trace the two decoded properties through the retail 1.0.15.4 executable:

1. Start at the previously identified `Player2InstanceSettings::RegisterSubEntity` lead, revalidating its function boundary and callers in the pinned executable.
2. Find every reader of the serialized `totalCount` and `realizedCount` fields after FOX2 deserialization.
3. Determine whether each field controls allocation, registration, realization or a separate limit.
4. Follow the resulting count through GameObject/block-controller creation and instance registration.
5. Establish how each instance receives its index/identity and whether global PlayerInfo state is overwritten.
6. Connect this path to the concrete `TppPlayerPad`/Quark ownership investigation already tracked as JO-INV-13.
7. Keep free-roam package selection and runtime invocation as separate proof requirements.

This is static investigation only. Do not patch the FOX2, write to game memory, or begin a runtime modification test without the existing route-scan review and explicit lead approval.

## 6a. Third sample set from Shak (2026-12-12)

- **OBSERVED:** a further one-player and two-player pair of exports from Shak matches the structure above: same four entity kinds, same parameter block, and only `totalCount` and `realizedCount` change (1 and 1, then 2 and 2). Addresses and ids differ because the exports were made separately. It adds no new field.
- **Also sent: a vehicle table** (a Lua file of 10 vehicle definitions: jeeps, trucks, two kinds of armoured carrier, tanks). **OBSERVED:** it holds body, effect, engine, wheel and weapon settings and nothing about players, sessions or networking. **UNKNOWN:** its origin. If it comes from another mod, HP-POL-003 forbids copying it; ask Shak before anyone uses it for ideas. Neither file is stored in the repository (hard rule 1).
- **INFERRED:** the table shows that game objects can be described as plain Lua tables mapped to engine fields, a small point for the Lua route (ADR 0033).

## 7. Related records

- [JO-INV-12 main investigation](fox2-player2-structural-investigation.md)
- [Native Player2 architecture](native-player2-architecture.md)
- [JO-INV-13 — Quark ownership and Player2 input isolation](quark-player2-ownership.md)
- [JO-POC-01 technical evidence](../Lexicon/engineering/JO-POC-01/TECHNICAL_EVIDENCE.md)
- [Architecture proof gates](../Lexicon/architecture.md)
