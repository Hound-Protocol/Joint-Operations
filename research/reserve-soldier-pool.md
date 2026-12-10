# MGSV reserve-soldier pool: Infinite Heaven findings

Author: Joint Operations research · Date: 2026-12-09 · Game build: Infinite Heaven archive and retail TPP references; vanilla resource verification open · Status: IH source/archive analysis complete; clean-retail reserve census unproven

Evidence labels: **CONFIRMED IN IH ARCHIVE** describes what the inspected mod archive contains; **CONFIRMED IN BASE-GAME LIBRARY** describes a finding in extracted base-game Lua; **INFERRED** is a supported interpretation; **UNKNOWN** requires clean-retail or runtime verification.

## Question

How does Infinite Heaven (IH) construct and use its reserve-soldier pool, what does the 40/40/140 count actually mean, and can this mechanism be treated as a vanilla source of extra multiplayer characters?

## Short answer

IH declares reserve locator counts of 40 for mission IDs 30010 and 30020, and 140 for mission ID 30050. It ships matching locator FOX2 resources, generates names such as `sol_ih_0000`, checks whether matching `TppSoldier2` GameObjects already resolve, and edits mission soldier/command-post definitions so those names can be assigned into the enemy setup.

This is an Infinite Heaven expansion mechanism. The inspected archive does **not** prove that clean vanilla TPP contains the same 40/140 reserve objects. The object-pool helper validates existing GameObject IDs; it does not instantiate missing soldiers. The examined reserve initialization path also exits early for online missions. This is not a multiplayer player-spawn or replication system.

## 1. Source scope

Primary source archive: supplied `InfiniteHeaven-master.zip`, a manually assembled archive of development/release snapshots and extracted/modified TPP Lua/resources. It is not equivalent to a clean retail game installation. The archive's own documentation identifies version history and gaps; duplicate development/release paths should not be assumed byte-identical.

Key files:

- `InfMainTpp.lua` — TPP-specific reserve count table and mission initialization.
- `InfMain.lua` — lifecycle orchestration, online-mission classification and command-post pools.
- `InfSoldier.lua` — LRRP soldier additions, reserve assignment, wildcards, route setup and Mother Base asset changes.
- `InfTppUtil.lua` — GameObject pool validation, iteration and warp helpers.
- `TppEnemy.lua` — underlying game enemy setup and soldier-definition support.
- `TppRevenge.lua` — reinforcement/CP soldier locator behavior.
- IH FPKD/FOX2 packages containing reserve locator resources.

The detailed source dossier reports 6,111 files, including 3,052 Lua files, and a static index of 50,563 named function declarations/assignments. These are archive inventory figures, not counts of runtime game objects.

## 2. Declared reserve counts

The inspected `InfMainTpp.lua` table is:

```lua
this.reserveSoldierCounts = {
    [30010] = 40,
    [30020] = 40,
    [30050] = 140,
}
```

| Mission ID | IH count | Context in the inspected code |
|---|---:|---|
| `30010` | 40 | Free-roam reserve allocation |
| `30020` | 40 | Free-roam reserve allocation |
| `30050` | 140 | Mother Base / `MTBS_FREE` context |

The code comment describes these as counts of soldier locators in FOX2 files. They are not player slots, not a network member count, and not proof of vanilla reserve capacity.

## 3. Locator resources

IH ships these FOX2 locator resources:

| Resource | Names found | Count |
|---|---|---:|
| `ih_soldier_loc_free.fox2` | `sol_ih_0000` through `sol_ih_0039` | 40 |
| `ih_soldier_loc_mb.fox2` | `sol_ih_0000` through `sol_ih_0139` | 140 |

Copies occur in both development and release package trees. The counts were verified by finding embedded `sol_ih_####` strings in the FOX2 payloads; this is string-level verification, not a full structural FOX2 decode.

**Important:** these locator definitions are supplied by IH. Their presence in the IH archive does not prove equivalent names or locator objects exist in unmodified retail data.

## 4. How the IH reserve pool is prepared

During `InfMainTpp.OnInitializeTop`, for eligible offline mission initialization, IH:

1. Checks that the mission's `missionTable.enemy.soldierDefine` exists.
2. Skips the reserve setup when continuing from a checkpoint.
3. Reads the count for the current mission from `reserveSoldierCounts`.
4. Generates the name list with `InfUtil.GenerateNameList("sol_ih_%04d", count)`.
5. Calls `InfTppUtil.ResetObjectPool("TppSoldier2", names)`.
6. Builds a pool of eligible empty command-post definitions.
7. Calls mission-table modification functions to assign reserve names into LRRP and other enemy definitions.

The order matters: IH edits the mission enemy definition tables before normal enemy initialization proceeds. It is not simply turning on a generic pool of hidden soldiers at an arbitrary point.

### 4.1 `ResetObjectPool` validates; it does not spawn

The helper loops over generated names and calls:

```lua
GameObject.GetGameObjectId("TppSoldier2", objectName)
```

If the result is `NULL_ID`, it logs and drops the name. If the ID resolves, it retains the name in the pool.

**CONFIRMED IN IH SOURCE:** this helper filters/validates resolvable GameObject IDs. It does not create missing GameObjects. The FOX2 locator/resource declarations are required for those names to resolve in the IH setup.

This distinction is central to the research: generating `sol_ih_0000` does not mean the engine has created a soldier with that name.

## 5. Empty LRRP command-post reuse

`InfMain.BuildEmptyCpPool(soldierDefine)` scans mission command-post definitions and accepts an entry only when:

- The `TppCommandPost2` GameObject resolves.
- The soldier definition is empty.
- The CP name contains `_lrrp`.
- Neither `lrrpVehicle` nor `travelPlan` is already set.

The source comment explicitly says the empty `_lrrp` CPs are being repurposed.

This is a pool of eligible command-post definitions / placement anchors. It is not a pool of player spawn points and does not prove the CPs were designed to host Player2.

## 6. Mission-table modification sequence

The inspected `InfMainTpp.OnInitializeTop` path follows this broad order:

1. Check whether the mission is online; return immediately if so.
2. Verify `missionTable.enemy.soldierDefine` is available.
3. Generate and validate the reserve `TppSoldier2` name pool for a fresh mission start.
4. Build the empty CP pool and reset LRRP state.
5. Call `InfSoldier.ModMissionTableTop`.
6. Modify vehicle patrol definitions through `InfVehicle.ModifyVehiclePatrol`.
7. Initialize missing enemy metadata tables (types, subtypes, power settings and personal abilities).
8. Call `InfSoldier.AddLrrps`, `InfWalkerGear.AddLrrpWalkers`, `InfSoldier.ModifyLrrpSoldiers`, `InfSoldier.AddWildCards` and `InfSoldier.ModMissionTableBottom`.

These functions manage how soldier names are assigned to CP definitions and how soldier types, subtypes, power/ability tables and travel plans are maintained.

## 7. Enabling, routing and placement

`InfSoldier.WarpSetRoute` is a helper for a named soldier. The inspected behavior resolves the GameObject, disables it with `SetEnabled=false` (using `noAssignRoute=true`), applies route/warp setup, then enables it again.

`InfTppUtil.Warp` supports selected GameObject types and sends type-specific commands such as `WarpAndWaitBlock`, `SetPosition` or `Warp`.

These helpers reveal useful lifecycle operations, but they are not a generic multiplayer spawn API. A complete native soldier lifecycle still needs to be traced against the clean retail executable and resources:

- How the soldier GameObject and locator are declared/loaded.
- How the object becomes realized/active.
- Which mission-table and CP data are required.
- How type/subtype/equipment/route state is assigned.
- Whether disable/enable and warp operations preserve a valid AI state.
- How reset, death, checkpoint restore, mission transition and cleanup work.

The archive also contains a separate `InfSoldier.ModifyEnemyAssetTable` Mother Base path. It uses the 30050 reserve-name family to populate platform/cluster staff asset lists. This is distinct from the free-roam LRRP mission-table path.

## 8. Online guard and multiplayer relevance

The reserve initialization callback contains an explicit online-mission early return:

```lua
if InfMain.IsOnlineMission(vars.missionCode) then
    return
end
```

The inspected classifier treats TPP mission codes whose first digit is 5 as online/FOB-style missions. Other IH orchestration paths have similar guards.

**CONFIRMED IN IH SOURCE:** this reserve preparation path is intentionally bypassed in online missions.

**NOT ESTABLISHED:** removing the guard would make the system network-safe. The archive does not show a complete client/server object creation protocol, authority model, replication of soldier state/routes, or join-in-progress behavior for these reserve soldiers.

For multiplayer, the unresolved engineering work is to determine which peer creates and owns each soldier, how object identity/state is replicated, how AI and route authority are maintained, and how object/locator limits behave.

## 9. What the base-game Lua establishes

The inspected base-game `TppEnemy.lua` contains a reserve-table enum:

```lua
this.SOLDIER_DEFINE_RESERVE_TABLE_NAME =
    Tpp.Enum { "lrrpTravelPlan", "lrrpVehicle" }
```

This confirms that the base-game enemy library recognizes LRRP travel-plan and vehicle reserve-definition categories.

It does **not** establish that any particular mission has 40 or 140 vanilla reserve soldiers, nor that vanilla contains IH's `sol_ih_####` locators.

## 10. Evidence assessment

| Claim | Status |
|---|---|
| IH declares 40/40/140 for missions 30010/30020/30050. | CONFIRMED IN IH ARCHIVE |
| IH ships 40 free-roam and 140 Mother Base locator names. | CONFIRMED IN IH ARCHIVE |
| Names use the `sol_ih_%04d` family. | CONFIRMED IN IH ARCHIVE |
| `ResetObjectPool` resolves `TppSoldier2` IDs and filters missing names. | CONFIRMED IN IH SOURCE |
| `ResetObjectPool` creates missing soldier GameObjects. | FALSE; it does not instantiate them |
| IH reuses empty `_lrrp` CP definitions. | CONFIRMED IN IH SOURCE |
| The inspected reserve setup is skipped for online missions. | CONFIRMED IN IH SOURCE |
| Base-game Lua recognizes LRRP reserve-table categories. | CONFIRMED IN BASE-GAME LIBRARY |
| Clean retail TPP contains the same 40/140 locator objects. | UNKNOWN |
| Clean retail free roam has a vanilla 40/140 reserve pool. | UNKNOWN |
| Native soldier creation/activation/reset/placement sequence is fully understood. | UNKNOWN |
| Reserve soldiers can be safely driven as network puppets. | UNKNOWN |

Do not publish the claim that "vanilla free roam has 40/140 reserve soldiers" unless a clean retail resource census proves it.

## 11. Recommended next research

1. Compare clean retail `chunk0.dat` resources against IH's locator FOX2 packages and record exact matching/non-matching names.
2. Inspect vanilla mission `soldierDefine` tables for empty `_lrrp` CPs, existing LRRP travel plans and soldier counts.
3. Trace native `TppSoldier2` allocation/realization limits and compare them with locator counts.
4. Trace all relevant call sites and command payloads for `SetEnabled`, `SetPosition`, route assignment, `SetUpSoldiers`, `DefineSoldiers` and `RestoreFromSVars`.
5. Run a controlled offline test with one additional soldier before any multiplayer test.
6. If the object is to be used as a remote puppet, test AI suppression, deterministic transform/animation control, ownership, death and cleanup on two peers.

## Sources and related notes

- Supplied `InfiniteHeaven-master.zip`; source paths listed above.
- Internal archive dossier: `InfiniteHeaven_Archive_Technical_Dossier.docx`.
- Internal handoff: `MGSV_Multiplayer_Reverse_Engineering_Handoff.docx`.
- [Native Player2 architecture](native-player2-architecture.md) — distinct player-object path; not the same thing as a reserve soldier.
- [Enemy AI](ai-system.md) — AI behavior and multi-player implications.
- [File formats and tools](file-formats-and-tools.md) — archive and FOX2 tooling context.
