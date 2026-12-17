# Multiplayer Gameplay Patch — Engineering Work Order

**Date:** 2026-12-16  
**Status:** Research / implementation gate; no gameplay code changed  
**Base:** `main` at `e54f6a4170367f5882d7b9b3e2a3e29e0bca64d3`  
**Branch:** `research/patch-execution-2026-12-16`

## 1. Objective

Prepare one coordinated multiplayer patch that closes the reported gameplay replication gaps without replacing working systems, weakening ownership checks, or creating duplicate world outcomes.

Reported by Aaron:

1. Mortar, machine-gun and anti-air emplacement operation is not synchronized; NPC damage outcomes are an exception.
2. Fulton extraction is not synchronized for targets other than vehicles and soldiers. Soldier extraction has a noticeable delay.
3. CQC and carrying are not synchronized between host and guest.

Other known open work:

- Host/client weapon slot and equipment-context disagreement in the supplied logs.
- Remote player bullets, hitscan and damage are intentionally suppressed by the current native fire filter.
- Mission 30010 equipment resource-group preflight remains unresolved.
- Ammo/reload parity needs fresh two-PC validation.

This work order distinguishes **implemented**, **partially implemented**, **missing**, and **not yet proven**. A feature is not accepted because an animation or log line appears; the resulting state and ownership must agree on both copies.

## 2. Baseline and evidence

The repository baseline inspected for this work order is the current `main` commit above. The user-provided weapon logs were from build `0.15.4+623af1a`; they do not prove that later merged source fixes are present in that binary.

Relevant existing source:

- `ddt/docs/world-sync-protocol.md`
- `ddt/docs/world-sync-design.md`
- `ddt/docs/native-puppet.md`
- `ddt/docs/anim-round1-actions.md`
- `ddt/lua/coop/world_enemy.lua`
- `ddt/lua/coop/world_snap.lua`
- `ddt/lua/coop/world_vehicle.lua`
- `ddt/native/world_wire.cpp`
- `ddt/native/partner_melee.cpp`
- `ddt/native/coop_carry.cpp`
- `ddt/tools/worker/scenarios/enemy-integ-carry.txt`
- `ddt/tools/worker/scenarios/enemy-gaps-5-carry.txt`
- `ddt/tools/worker/scenarios/r1101-fulton-play.txt`
- `ddt/tools/worker/scenarios/melee-partner-play.txt`

### 2.1 Fulton: confirmed scope gap

World protocol op `0x46 FULTON` is a reliable bidirectional world event with only two legal kinds:

- kind 1: soldier, matched by entity hash;
- kind 2: vehicle, matched by vehicle type and sender pose.

The current schema validates `kind` in the range 1..2. The receiver's soldier path uses `RequestForceFulton`; the vehicle path uses the vehicle-loss/Fulton logic. Therefore the protocol is not a general Fulton-target protocol.

The game-side Lua reference provides further target taxonomy:

- `TppDefine.FULTONABLE_GIMMICK_TYPE` includes Gatling gun, mortar and machine gun.
- `TppPlayer.gmpForFultonedObject` includes Walker Gear, Common Walker Gear, Battle Gear, Vehicle, Fultonable Container, Gatling Gun, Mortar and Machine Gun.
- The player Fulton callback receives a game object ID and resolves its type with `GameObject.GetTypeIndex`.

This confirms that at least several Fultonable object classes exist beyond the current two protocol kinds. It does **not** prove that their instance IDs are stable between two game copies or that the current receiver can trigger their native extraction safely.

Existing vehicle early-lift logic has a known one-sided-removal risk if a balloon fails after `FultonInfo`. Do not generalize that early path to new targets until the failure/cancel lifecycle is understood.

### 2.2 Enemy carrying: current implementation is only a resting-body correction

The existing `soldier_body` / M6 path does not stream an NPC continuously while it is being carried.

- `world_snap.lua` observes lying bodies (sleep through dead), waits for a body to be at rest, and sends a placement after it has moved more than 1.5 m.
- The receiver applies a correction when its own body is more than 1 m away.
- `enemy-gaps-5-carry.txt` explicitly records the known limitation: the body is not hidden while carried; it moves once dropped and at rest.
- `world_enemy.lua` synchronizes enemy life outcomes, but this is not a carried-target attachment stream.
- `native/coop_carry.cpp` is a separate teammate-carry implementation: its comments and wire events describe the local player carrying the teammate and the remote replica carrying the local body.

Therefore do not claim that generic enemy/hostage carrying already works. The current NPC body path is a delayed dropped-body correction, not full carry replication.

### 2.3 CQC: current implementation is a narrow partner-melee solution

`partner_melee.cpp` handles a local CQC strike against the other player:

- observes acts 113/114;
- performs attacker-side range, height and facing checks;
- queues one friendly hit for the victim's own copy to apply;
- waits for the stock `CQC_CONTINUOUS` status to avoid treating a strike against a soldier/staff member as a hit on the partner.

The native-puppet documentation explicitly says the following are not done:

- the attack animation is not drawn on the victim's screen;
- CQC grabs and throws of the other player are not synchronized;
- a soldier punched next to the other player is unchanged by the partner-melee path.

The action census identifies CQC pad bit `0x8000` as a world bit that is not passed to body 1. It must not be blindly enabled: the same input groups contain unrelated or unsafe effects and the remote action must be represented semantically.

### 2.4 Emplacements: no runtime replication path found

Initial repository searches found no emplacement occupancy/firing subsystem or emplacement world op. The state inventory lists destroyed mortars and gun emplacements as desired shared world state, but that is a design inventory, not an implementation.

The game-side reference names the relevant permanent-gimmick parameter classes:

- `TppPermanentGimmickMortarParameter`
- `TppPermanentGimmickMachineGunParameter`
- `TppPermanentGimmickGatlingGunParameter`

The binary string census also contains emplacement-related data and neutralization causes (including `ANTI_AIR` and `MORTAR`). These are leads for reverse engineering, not proof of a usable Lua command or a known runtime state layout.

The emplacement report must be split into:
1. operator/occupancy;
2. aim and traverse;
3. trigger/firing event;
4. projectile or hitscan creation;
5. ammo/reload/cooldown;
6. damage and destruction;
7. dismount, interruption and disconnect cleanup.

NPC damage already syncing does not prove that the weapon operation or projectile is synchronized.

### 2.5 Weapons and damage

The native fire filter intentionally removes remote player projectile and hitscan requests while retaining visual firing effects. The filter protects ownership and prevents unqualified remote damage. Do not remove it or widen it to emplacement owners without a separate ownership analysis.

The supplied logs show host/client disagreement in remote slot/equipment context and asymmetric fire input. Those logs predate the current source baseline and need reproduction with the same newly built binary on both PCs.

PR #337's equipment readiness and diagnostic changes are source-side work already merged. Mission 30010's precise resource-group refusal remains a separate investigation.

## 3. Patch architecture principles

1. **Keep the host authoritative for shared world outcomes** unless a feature has a proven symmetric ownership contract.
2. **Separate intent, presentation and outcome.** A remote animation is not proof of a successful interaction; a projectile effect is not proof of damage.
3. **Use stable target identity.** Never assume a GameObject pool index is equal between copies. Prefer a stable entity hash or a validated locator/type identity. If only type+pose matching is possible, make the ambiguity and refusal explicit.
4. **Use reliable events for lifecycle transitions** (start, accepted, completed, cancelled, released) and bounded unreliable state for continuous pose/aim where required.
5. **Add idempotency and stale-event protection:** session/mission epoch, actor role, per-actor sequence, target identity, target generation where available, and bounded timeouts.
6. **Never apply a world effect twice.** The owner performs the canonical action; the receiver mirrors presentation/state without duplicating resource awards, damage, Fulton credit or AI consequences.
7. **Fail closed.** If the target cannot be identified, is not realized, is in a conflicting state, or ownership cannot be proven, refuse the mirror and log the reason.
8. **Do not force remote pad bits** for ACTION, CQC or emplacement operation until the native input semantics and side effects are fully qualified.
9. **Feature flags stay opt-in until two-PC acceptance passes.**
10. **Do not merge or publish until the release gate passes and the project lead approves.**

## 4. Workstreams and implementation gates

### W0 — Reproduction baseline and telemetry

**Purpose:** ensure every later result is attributable to a known source build.

Tasks:
- Build current `main` from a clean Release configuration.
- Record source SHA, package SHA, launcher version, game executable version and enabled feature flags.
- Install the exact same package on host and guest.
- Reproduce all Aaron reports in both directions.
- Capture both `script-observer.log` files and video/frame evidence.
- Record mission, location, target class, player role, distance, latency and exact action.

Acceptance:
- A reproducible baseline per issue.
- No mixing of the old `0.15.4+623af1a` logs with a new binary's behaviour.

### W1 — Weapon context and ammo/reload

Likely code: equipment writer/readiness, native weapon driver, input hook, weapon context resolver, magazine mirror and fire filter.

Tasks:
- Trace `remote_slot` / `remote_equip` from input packet decode through body-context resolution.
- Establish exact semantics for slots 0, 1, 2 and 3 on both instances.
- Determine why the slot follower does not converge and why the client reports unsupported slot 3 / slot 0.
- Verify manifest alias/base mapping and the exact binary's readiness fallbacks.
- Verify reload start/completion and magazine row parity independently of telemetry sentinels.
- Preserve the native fire ownership filter until a safe projectile path is proven.

Acceptance:
- Host and guest agree on selected slot and resolved stock equipment.
- No mismatched context is silently forced to match.
- Both directions pass weapon switch, aim, fire visual, reload and ammo tests.
- No accidental firing on a stale or wrong weapon.

### W2 — Fulton target coverage

Likely code: `world_wire.cpp`, world protocol schema, `world_enemy.lua`, `world_vehicle.lua`, new focused Fulton Lua module or an extension with isolated handlers.

Research before implementation:
- Census every message emitted for `Fulton`, `FultonInfo`, `FultonFailed`, `PlayerFulton`, `FultonRecovered` and any target-specific completion.
- Record argument types for soldier, hostage/prisoner, animal, container, Walker Gear, Gatling gun, mortar, machine gun and vehicle.
- Determine whether each target has a stable locator/entity identity, and whether its object ID/pool index differs between copies.
- Identify a receiver-side native operation for each target class. Do not assume `RequestForceFulton` works for non-soldier objects.
- Determine exactly when a lift can be safely mirrored and how a later `FultonFailed` cancels it.
- Determine which copy owns the staff/resource/GMP credit and how to prevent duplicate awards.
- Preserve existing soldier and vehicle paths as regression baselines.

Implementation preference:
- Keep existing soldier/vehicle wire behaviour stable.
- Add a separately versioned/capability-gated object-Fulton event if the existing fixed schema cannot represent new target identities safely.
- For object matching, prefer a stable locator key + object type. Use type+pose only as a constrained fallback with uniqueness and distance checks.
- Do not use the current early vehicle-lift strategy for new target types until cancellation is proven.

Acceptance:
- Each supported target is extracted once and only once.
- Both screens show consistent attachment/lift/removal.
- No target is removed on one copy after a failed Fulton.
- No duplicate staff, resource, GMP or mission effects.
- Unknown/ambiguous targets fail closed and remain in-world on both copies.

### W3 — Emplacement operation

Likely research surfaces:
- Player input/action census and the native body action state.
- GameObject message observers for permanent gimmick classes.
- `TppPermanentGimmickMortarParameter`, `TppPermanentGimmickMachineGunParameter`, `TppPermanentGimmickGatlingGunParameter`.
- FOX2/locator identity and object IDs in the relevant mission datasets.
- Native weapon/shot request ownership and projectile builders.

Probe sequence:
1. Find the exact GameObject ID/type and stable locator for one mortar, one machine gun and one anti-air/gatling emplacement.
2. Observe-only: record occupancy start/end, local player action, aim/traverse values, firing messages, ammo/cooldown and object state before/after firing.
3. Repeat with host operating and guest observing, then guest operating and host observing.
4. Determine whether the game already creates a local projectile on both copies or only on the operator's copy.
5. Determine whether NPC damage sync is caused by existing enemy outcome replication, an emplacement-specific damage event, or both.
6. Inspect how the emplacement behaves when the operator exits, is interrupted, dies, disconnects or changes mission.

Do not implement synthetic firing until the actual owner stamp, projectile path and receiver operation are known.

Candidate protocol shape (not yet approved): reliable claim/release and discrete firing events, plus a bounded unreliable aim state while occupied. The authoritative owner should be explicit. Continuous state must be keyed by emplacement identity and operator generation. Projectile/damage consequences must not be duplicated.

Acceptance:
- Both copies identify the same emplacement and operator.
- Occupancy, aim and firing presentation agree.
- One firing action creates at most one canonical projectile/damage outcome.
- Exit/interruption/disconnect clears occupancy.
- Mortar, machine-gun and anti-air/gatling are each tested; success on one type does not imply support for the others.

### W4 — CQC interaction replication

Likely code: `partner_melee.cpp`, action census/mask, overlay driver, world enemy outcomes, and new interaction event only if required.

Split into three distinct requirements:
1. player-vs-player strike presentation and outcome;
2. player-vs-enemy CQC takedown/hold/release;
3. enemy interaction consequences on the other copy.

Tasks:
- Reproduce Aaron's exact CQC case and identify whether he means enemy CQC, partner CQC or both.
- Capture local act edges, CQC status, target GameObject ID/hash, target life/stance, attacker identity and resulting `Neutralize`/life-state messages.
- Audit existing enemy outcome sync to determine which state changes are already replicated and which CQC-specific transitions are missing.
- Determine whether stock CQC can be invoked safely on the receiver against its local copy of the same target. If not, research a target-specific state transition; do not merely play an animation.
- For player-vs-player CQC, extend the existing melee contract only after attack animation and grab/throw states are understood.
- Keep CQC bit `0x8000` masked until each side effect of the input is qualified.

Acceptance:
- The same target is selected on both copies.
- Start, hold, takedown, throw/release and interruption resolve once.
- Enemy outcome and attribution agree.
- No phantom takedown, duplicate damage, wrong target or stuck CQC state.
- Player-vs-player and player-vs-enemy tests are reported separately.

### W5 — NPC/hostage carrying

Likely code: `world_snap.lua`, `world_enemy.lua`, world protocol, `coop_carry.cpp` only if a proven native attachment primitive is shared.

Current known limitation:
- M6 sends body position only after the body rests and moves sufficiently far.
- It does not hide the body while carried or stream a live carried transform.
- The teammate-carry native module is not a generic NPC carry implementation.

Research:
- Identify the native carried flag/state and the exact message(s) for carry start/end.
- Determine whether the target remains a soldier, transitions to a hostage/body class, or is represented through a separate carried-hostage record.
- Find the carrier-to-target attachment transform and the native receiver-side attachment primitive.
- Determine how to mirror the carry animation on the remote puppet without enabling unsafe global input bits.
- Handle carry of living unconscious soldiers, dead bodies and hostages as separate cases if their engine state differs.
- Test loading a carried body onto D-Horse separately; existing horse cargo is its own subsystem.

Implementation preference:
- Send reliable START/STOP with stable target identity and carrier role.
- Stream bounded carrier-relative transform at a measured rate only while the carry is active.
- Apply the target to a validated local counterpart; do not continuously teleport a body that the local engine still owns or animates.
- On drop, stop the stream and hand back to the existing M6 resting-body correction.
- Add watchdog release on stale stream, unpair, target removal and mission transition.

Acceptance:
- Target is visibly attached to the correct carrier on both screens.
- Both copies agree on carry start/end and final drop position.
- No duplicate carry owner or stuck carried flag.
- Existing corpse-resting correction, horse cargo and teammate carry continue to pass.

### W6 — Projectile and damage ownership

Tasks:
- Map player bullets, emplacement projectiles, mortar shells, hitscan and explosive damage to their actual request builders and owner stamps.
- Establish which side is authoritative for each projectile class.
- Determine whether the existing filter sees all relevant builder paths; projectile weapons are already documented as an open risk.
- Keep enemy outcome sync as the canonical NPC life-state result where applicable.
- Prevent the same shot from being applied by both native simulation and a mirrored result.

Acceptance:
- Every shot has one owner and one canonical outcome.
- Correct attribution is retained.
- No duplicated NPC damage, duplicate projectile, or false hit.
- Disconnection and late packets cannot replay a stale shot.

### W7 — Mission 30010 and equipment readiness

Tasks:
- Use PR #337's detailed refusal reasons to identify the exact 30010 resource-group/service check.
- Capture the raw snapshot and pointer/owner/capacity details for the first refusal.
- Compare 30010 with a known-good 30020/30050 case.
- Do not relax global ownership, cache-in-use, service-vtable or resource bounds.
- Run the 30050 fallback scenario on the exact new binary on both PCs.

Acceptance:
- 30010 either passes the exact preflight or produces a precise intentional refusal with no unsafe write.
- 30050 fallback still works and weapon readiness is verified in-game.

## 5. Protocol design review checklist

Before adding any wire operation:

- Check every assigned op ID in `world_wire.cpp`; do not assume the next numeric value is free.
- Decide whether the operation is control, reliable world event or unreliable state.
- Set direction and minimum protocol level.
- Define fixed field lengths and strict ranges.
- Add epoch, sequence and identity/generation fields.
- Decide old-peer behaviour. Unknown ops are skipped by length, but an existing op with an expanded schema is rejected as a bad op by old clients.
- Add parser/encoder fixtures, direction tests, malformed packet tests, stale-sequence tests and epoch-reset tests.
- Ensure queues are bounded and event storms cannot starve existing world outcomes.
- Add capability negotiation or an explicit minimum-build gate where compatibility requires it.

## 6. Required two-PC acceptance matrix

Run each test with Aaron as host and as guest (role reversal), using the exact same package on both PCs.

| System | Required cases |
|---|---|
| Weapons | slot 0/1/2/3 census; stock and alias equipment; switch; aim; fire; reload; empty magazine |
| Emplacements | mortar, machine gun, anti-air/gatling; claim; aim; fire; exit; interrupted operator |
| Fulton | soldier; vehicle; each supported gimmick; container; hostage/prisoner; animal; failure/cancel; both wormhole settings |
| CQC | punch partner; CQC soldier; CQC hostage; hold/grab; throw/release; interrupted action |
| Carry | unconscious soldier; dead body; hostage; walk/turn; drop; horse load/unload; disconnect while carrying |
| Damage | player firearm; emplacement firearm; mortar; explosion; same NPC hit from both sides |
| Reliability | normal latency; impaired latency; packet loss; reconnect; mission transition; stale packet; target not realized |

For every test capture:
- source commit and package hash;
- mission and target identity;
- host and guest logs;
- frame/video evidence from both copies;
- event sequence and timestamps;
- damage/resource/staff deltas;
- explicit pass/fail/refusal reason.

## 7. Release gate

A feature is included in the release candidate only if:

1. Source build and all CI tests pass.
2. The same package is installed on both PCs.
3. Both host/guest directions pass its acceptance cases.
4. Existing regression scenarios pass.
5. No ownership, duplicate-effect, stale-event or cleanup issue remains.
6. The release artifact is built from the exact reviewed commit and its hash is recorded.

A feature that is not ready remains disabled and is documented as unsupported. Do not silently include experimental behaviour in the default profile.

## 8. Current research walls / required local evidence

The following cannot be responsibly solved from source text alone:

- Native emplacement operator/aim/fire state and safe receiver-side operation.
- Stable cross-copy identity and receiver-side lift operation for non-soldier/non-vehicle Fulton targets.
- Native carried-NPC attachment primitive and carried-state lifecycle.
- Full enemy CQC invocation and target attribution on the receiver.
- Exact host/client weapon-context mismatch root cause in a current-build reproduction.

These require the matching 1.0.15.4 executable and local Ghidra/FOX2 research, plus a two-PC runtime probe. Until those observations exist, writing a synthetic implementation would be guesswork.

## 9. Execution order

1. Build and reproduce the current baseline.
2. Complete W0 telemetry and source/build receipt.
3. Run focused observe-only probes for W2–W5 in parallel, each with its own evidence record.
4. Complete W1 weapon context and W7 resource-group diagnosis (more contained source-side work).
5. Implement one subsystem at a time behind a feature flag; start with the narrowest proven receiver operation.
6. Run its unit/protocol tests before proceeding to the next subsystem.
7. Integrate W2–W6 only after their independent tests pass.
8. Perform the complete two-PC acceptance matrix.
9. Prepare one coordinated patch/release candidate; publish only after project lead approval.

**Current conclusion:** the best first-shot strategy is not a broad generic interaction synchronizer. It is to preserve the existing specialized world systems, add only the missing lifecycle/state channels, and qualify each native receiver operation before sending it over the network.


## 10. Additional source research — permanent-gimmick identity and Fulton taxonomy

External game-side reference reviewed: `TinManTex/mgsv-deminified-lua` (deminified MGSV Lua; useful reference, not a substitute for the target executable/runtime).

### 10.1 Stable permanent-gimmick identity candidate

`TppGimmick.lua` provides:

- `TppGimmick.SetUpIdentifierTable(identifierTable)`: builds `mvars.gim_identifierTable` keyed by game-object type, `StrCode32(locatorName)` and `Fox.PathFileNameCode32(dataSetName)`, mapping to the mission's stable gimmick identifier.
- `TppGimmick.GetGimmickID(gameId, locatorNameHash, dataSetNameHash)`: resolves that stable identifier from the three-part identity.
- `TppGimmick.GetGameObjectId(gimmickId)`: resolves the local copy's GameObject ID from the stable identifier and local identifier parameter table.
- `TppGimmick.IsBroken` / `ResetGimmick` / visibility helpers: show that the Lua layer can resolve and query some permanent-gimmick state by identifier, but do not expose an established general-purpose emplacement operator/aim/fire API.

**Implementation consequence:** for permanent gimmicks, the first identity experiment should be the stable mission identifier, not raw pool index or nearest-by-position. Check that the identifier table includes each relevant Fultonable emplacement/container in each target mission and that `GetGameObjectId` resolves it on both copies. Only if the table does not cover a target should type+pose matching be considered, with a uniqueness check and explicit refusal on ambiguity.

### 10.2 Anti-air terminology must be disambiguated

The deminified `TppGimmick.GIMMICK_TYPE` table has distinct values for `MORTAR`, `ANTIAIR` and `AACR` (anti-air radar). The game object taxonomy separately includes `GATLINGGUN`, `MORTAR` and `MACHINEGUN`. Do not assume Aaron's “anti-air emplacement” means the anti-air radar object. Probe and record the actual GameObject type, permanent-gimmick type and locator for the exact object he operates.

### 10.3 Confirmed Fultonable game-object taxonomy

`TppDefine.FULTONABLE_GIMMICK_TYPE` explicitly includes Gatling gun, mortar and machine gun. `TppPlayer.gmpForFultonedObject` includes Walker Gear, Common Walker Gear, Battle Gear, Vehicle, Fultonable Container, Gatling Gun, Mortar and Machine Gun. The `PlayerFulton` callback receives `playerIndex, gameId`, resolves `GameObject.GetTypeIndex(gameId)`, and updates Fulton GMP cost only when the callback belongs to the local player.

This provides a concrete minimum target-class census for W2 and W3. It does not establish that all animal/hostage Fultons use the same event, identity or completion path. Those must be probed separately.

**Accounting hazard:** do not synthesize the local `PlayerFulton` callback on the receiver without proving the player-index and GMP/save side effects. Existing Fulton work already has a separate credit policy; new target classes need an explicit exactly-once reward policy.

### 10.4 Native interaction API remains unqualified

The deminified `TppGimmick.lua` does not provide a generic command to claim, aim, fire or release a permanent mortar/machine-gun/gatling emplacement. The available permanent-gimmick parameter classes and object identifiers are discovery leads only. W3 still requires observe-only message/input/state probes and native reverse engineering before a receiver-side operation can be implemented safely.


## 11. Additional source audit — weapon slot telemetry must be interpreted by lane

A further read of `partner_slots.hpp/.cpp`, `partner_input.hpp`, `partner_input_hook.cpp` and `anim-round1-weapons.md` prevents a false-positive weapon fix:

- The v5 `inv_slot` is the sender's live equipment-row slot.
- The native gun follower is deliberately limited to slots 0, 1 and 2: hip primary, back primary and secondary.
- Slot 3 is the support/thrown/placed lane, slot 4 is item, and slot 6 is attack arm. They have separate support/placed/arm paths.
- ChangeEquip types 12/13 map to support slot 3; type 14 maps to hand/arm slot 6; type 17 maps to item slot 4.
- The weapon gate intentionally reports `unsupported` for unsupported slot/type combinations and strips HOLD/FIRE/RELOAD as documented. A remote support item must not be made to pass as a firearm.

Therefore, a log line such as `remote_slot=3; type=12` is expected support/thrown-lane refusal, not evidence that the gun slot follower is broken. `remote_slot=255` can mean the v5 gun group was invalid/unreadable for that sample; the source already contains a sender-hold fallback for that one-frame read failure.

**Required log triage:** classify each record by `remote_slot`, equipment type, lane, `remote_v5` freshness/validity, `body_slot`, `body_equip`, and the corresponding support/arm/placed telemetry. Do not combine `partner_native_gun`'s slot field with `partner_weapon_ctx`'s remote slot as if they were the same field.

**W1 implementation gate:** first reproduce the reported mismatch with a primary firearm in slots 0/1/2, a valid v5 sample, and a known stock/base equipment mapping. If the only mismatch is a slot-3 type-12 throw, preserve the current refusal and investigate the separate support/throw mirror instead. Do not broaden the firearm follower beyond 0..2 without a new native-call contract and dedicated tests.


## 12. Fulton delay — source-level root cause identified

The soldier delay is not merely an unexplained network lag. The current implementation deliberately waits for the Fultoner's terminal recovery state before starting the receiver's native extraction:

1. `world_sync.lua W.observe` sees GameObject message `Fulton`; `world_enemy.lua E.observe` records `fpend/fmsg` and returns. It does not transmit a start event.
2. `FultonInfo` is the message passed to `W.fulton.observe`. The sender transmits the existing FULTON kind 1 for soldiers or kind 2 for vehicles at this stage.
3. On the receiver, FULTON kind 1 only stores a note. It does **not** call `RequestForceFulton`.
4. The soldier's world outcome is committed only after `E.localState` observes `IsRecovered` / the recovered action. The receiver then calls `RequestForceFulton` in `E.applyOne`, after the terminal state arrives.
5. The receiver polls the soldier's recovered state every 250 ms, up to 20 s, with one retry at 5 s if no Fulton message was seen.

Vehicles differ: the received FULTON kind 2 invokes `V.early`, which can start the receiver's own vehicle lift before the later `VEHICLE_GONE` confirmation. No equivalent early soldier-lift path exists.

**Best first experiment (no new wire operation):**
- Add an opt-in `fulton_early_soldier` behaviour at the existing receiver FULTON kind-1 handler. At the point the FULTON packet arrives (currently after `FultonInfo`), resolve the local soldier from the stable entity hash and call the already-used native `RequestForceFulton` path.
- Record an idempotent `FU.started[h]` state. When the later authoritative `IsRecovered` outcome reaches `E.applyOne`, do not issue a second native request for a target already started.
- Keep the existing `fulton_one_save` option independent. It controls whether the receiver's terminal callback/save credit is skipped; it is not inherently required to prevent a duplicate native request. Do not change its default or reward policy.
- Observe `FultonFailed` after `FultonInfo`. If the receiver has already started a lift, determine whether the native action can be cancelled or rolled back. If it cannot, the early path must remain disabled until a stage that is proven failure-safe.
- Measure the timing improvement against the current receiver wait, and test both wormhole settings, failure cases, disconnection, and both host/guest directions.

The raw `Fulton` start metadata is now captured by `fulton_probe` for correlation and future cancellation identity. A separate start wire event is a later option only if the existing FULTON kind-1 receive is too late. This is a high-confidence, contained experiment, but it is not yet a safe default fix because failure/cancellation semantics are unproven.

## 13. Fulton start metadata — a stronger identity path found

The demified `TppTerminal.lua` establishes the exact two-message lifecycle:

- GameObject `Fulton` calls `OnFultonMessage(gameId, gimmickInstanceOrAnimalId, gimmickDataSet, staffOrResourceId)`. The terminal stores these four values keyed by `gameId`.
- GameObject `FultonInfo` calls `OnFultonInfoMessage(gameId, playerIndex, reduceThisContainer)`. The terminal retrieves the cached start metadata and calls `OnFulton(..., playerIndex, reduceThisContainer)`.
- `OnFulton` marks the target recovered and dispatches by type: soldier, Volgin, hostage, vehicle, Fulton container, Fultonable gimmick, enemy Walker Gear, animal, Quiet, parasite squad or buddy.
- The container callback explicitly uses `TppGimmick.GetGimmickID(gameId, locatorNameHash, dataSetNameHash)`, confirming that the second and third `Fulton` arguments are the stable locator/dataset identity inputs for that target class.
- `TppTerminal.GIMMICK_RESOURCE_ID_TABLE` includes emplacement resource classes for east/west emplacement guns, mortar, and east/west anti-air Gatling guns.

**Major implementation improvement:** capture the full `Fulton` start message arguments in the existing observer before they are lost. At `FultonInfo`, pair them with the success/actor data. For permanent gimmicks and containers, derive the stable gimmick identifier with `GetGimmickID` and resolve the receiving copy with `GetGameObjectId`. For animals, use the animal ID/database identity; for vehicles, retain the existing vehicle identity/pose logic; for soldiers and hostages, use the stable enemy entity identity.

This is better than nearest-by-position matching for authored permanent gimmicks and should be the primary candidate for W2. It also avoids relying on the sender's raw GameObject pool index.

**Remaining wall:** the receiver-side native extraction command still needs qualification per class. `TppTerminal` proves classification and reward processing, not that `RequestForceFulton` works for containers, gimmicks, animals, Walker Gear or buddies. The sender's start/success/failure lifecycle also needs an exactly-once reward policy and cancellation tests.


## 14. Emplacement and carry event probes — stock Player messages found

The deminified `TppTutorial.lua` registers these messages under the `Player` message class:

- `OnPlayerMachineGun` → machine-gun tutorial.
- `OnPlayerMortar` → mortar tutorial.
- `OnPlayerGatling` → anti-aircraft tutorial.
- `StartCarryIdle` → carry tutorial.
  
`TppPlayer.lua` also registers `EndCarryAction`. The tutorial callbacks ignore their arguments, so the exact argument payload and whether it includes the active target GameObject ID are not yet established.

**Probe opportunity:** the current branch now adds a read-only Player-message census for these five events. It records the message name, role, mission and raw argument types/values, with a 128-event cap. It does not yet record local player act/status, position or timestamp; those require a separately qualified read-only accessor and should be added only after the first runtime sample confirms the message payload.

For emplacement target identity, correlate the Player event with:
- local player position/act and any mounted/operated status;
- the nearest live permanent-gimmick identifiers from `TppGimmick`'s identifier table;
- GameObject messages from the candidate emplacement;
- its type-specific parameter/state readout.

Do not infer that the event alone identifies which emplacement is active. The target must be independently resolved.

For carry, correlate `StartCarryIdle` and `EndCarryAction` with the target soldier/hostage's GameObject messages, life state, `F_CARRIED` state/flag if accessible, and body transform. The existing `soldier_body` stream only corrects resting bodies, so the missing state is the live carrier-target relationship and attachment lifecycle.

**CQC:** no equivalent generic Player CQC message has yet been confirmed in the deminified source. Continue with the native act/status census and enemy target messages; do not invent a Player message name or assume CQC bit `0x8000` is safe to pass through.


## 15. Diagnostic implementation on the research branch

The branch now contains a small, read-only extension to `world_sync.lua` and regression coverage in `tests/world_sync_lua_check.lua`:

- `event=player_probe`: captures `OnPlayerMachineGun`, `OnPlayerMortar`, `OnPlayerGatling`, `StartCarryIdle` and `EndCarryAction`, with role, mission and raw arguments.
- `event=fulton_probe`: captures `Fulton`, `FultonInfo` and `FultonFailed`, including GameObject type index and all raw message arguments. This preserves the `Fulton` start identity tuple needed to match the later `FultonInfo` result.
- Each census is capped at 128 records per mission.
- The observer runs after the original message callback and does not send network operations, alter game state, or call a receiver-side action.
- The Lua fixture tests cover message-class filtering, argument preservation, caps and absence of world TX.

**Validation status:** source and fixture changes are committed on this research branch and included in PR #353. The DDT Windows CI run is pending. No game runtime / two-PC result exists yet. The instrumentation is not a gameplay fix and is not merged into `main`.

The first runtime run should collect one mortar, machine-gun, anti-air/gatling, NPC carry start/drop, and each available Fulton target class from both host and guest. Do not enable any new gameplay replication from these observations alone.


## 16. Fulton reward ownership — callback audit

The deminified `TppTerminal.OnFulton` does more than presentation. Before target-type dispatch it calls:

1. `TppEnemy.SetRecovered(gameId)`;
2. `TppEnemy.ExecuteOnRecoveredCallback(gameId, gimmickInstanceOrAnimalId, gimmickDataSet, staffOrResourceId, ...)`;
3. `TppEnemy._OnFulton(...)` only when `Tpp.IsLocalPlayer(playerIndex)`;
4. the target-type handler selected by `DoFuncByFultonTypeSwitch`.

The type handlers have different reward guards:

- Soldier/hostage handlers have local-player-specific counters and rescue records, but can still add temporary staff.
- Container, common gimmick, buddy and animal handlers use `mvars.trm_isSkipAddResourceToTempBuffer` to skip resource/buddy/animal-buffer effects.
- Enemy Walker Gear has a skip-buffer check with a mission-specific invasion bypass.
- Vehicle and other special target handlers must be audited separately before assuming the same rule.

The existing `fulton_one_save` wrapper skips the entire receiver-side `TppTerminal.OnFulton` callback once when the partner's soldier lift is confirmed. It is not simply a local-player-index check.

**Consequence for general Fulton:** do not assume passing the remote `playerIndex` prevents duplicate rewards. For a general object-Fulton implementation, define a per-target-type exactly-once policy and prove whether the receiver must:
- run the stock native lift and skip the full terminal callback;
- run the stock callback with a narrowly scoped reward-suppression flag;
- or apply a state-only mirror without invoking terminal accounting.

Do not globally set `trm_isSkipAddResourceToTempBuffer` without testing every target type and restoring the original value even on errors. The receiver must still reach the correct local world state, and the Fultoner must receive exactly one intended reward. This is a release-blocking semantic decision, not a cosmetic setting.


### 16.1 `TppEnemy.SetRecovered` is not a generic receiver-side Fulton command

The deminified `TppEnemy.lua` shows that `SetRecovered(gameId)` only sets `svars.ene_isRecovered[index]` when `mvars.ene_recoverdStateIndexByGameObjectId[gameId]` contains that ID. `ExecuteOnRecoveredCallback` uses the same mapping and only calls the mission's `OnRecovered` callback when the mission state permits it.

Therefore these functions are bookkeeping/callback dispatch for registered recoverable targets. They are **not** a generic command that starts a container, permanent-gimmick, animal or emplacement Fulton lift. Do not use them as a substitute for the missing receiver-side native operation.


## 17. CQC source audit — final outcome is not the interaction

The current enemy observer confirms the distinction:

- `E.observe` receives `Neutralize`, `Unconscious`, `Dying`, `Damage`, `Holdup` and `Conscious` as separate GameObject messages.
- It reduces them to generic world-state causes (for example, `Neutralize` becomes cause 2) and later commits the target's life state.
- It preserves an attack ID only for the `Dead` event. The current outcome packet does not preserve the full CQC action type/phase or the target's CQC interaction animation.
- `partner_melee.cpp` is a separate player-vs-player strike path; it does not implement enemy CQC holds, throws or takedowns.

The game-side reference has multiple distinct CQC outcomes and damage types: CQC punch/finish, choke, throw, hold-throw, wall throw, behind throw and ladder throw; the result system also records `NeutralizeCause.CQC`. The stock `Pad.lua` maps both `PL_CQC` and `PL_KNOCK` to the same R1 button. Therefore a single boolean “CQC pressed” is not a sufficient protocol.

**Implementation consequence:** preserve the existing enemy life-state outcome channel, but add a separate semantic interaction record only after target identity and action phase are observable. It must distinguish target, attacker, action family and phase (start/hold/finish/throw/release), and be idempotent. Do not send the raw CQC pad bit to every remote body. The receiver should only attempt the stock action when the target copy is resolved, in a compatible state and within the validated interaction envelope; otherwise it should refuse the animation mirror while still accepting the authoritative final outcome.

The current Player-message probe does not capture CQC because no generic Player CQC message has been confirmed. The next useful read-only probe is the raw argument tuple for enemy `Neutralize` / `Unconscious` / `Dying` / `Damage` messages correlated with local native act 91–96 and 113–114. This is the next diagnostic extension if the first runtime logs do not reveal the CQC target/cause.


## 18. Prior Ghidra report recovered — concrete emplacement factory targets

The user's Library contains `instance-limit-report.txt`, a Ghidra call-graph export. This is stronger than the initial string-only evidence:

- `AllGimmickRegisterEntity` registers `TppPermanentGimmickGatlingGunParameter`, `TppPermanentGimmickMachineGunParameter`, `TppPermanentGimmickMortarParameter` and `TppPermanentGimmickFultonableContainerParameter`.
- Machine-gun and mortar parameter registration calls FOX entity registration, `DefPropertyValue`, `ExportProperty` and `DefPropertyFilePtr`. The report proves the FOX2 entity classes are registered, but does not include their property names/values.
- Dedicated game-object factories are present:
  - Gatling gun: `TppPermanentGimmickGatlingGunGmObjectFactory::CreateGameObject` allocates from the block heap then calls `thunk_FUN_145e17040`.
  - Machine gun: `TppPermanentGimmickMachineGunGmObjectFactory::CreateGameObject` allocates then calls `thunk_FUN_145e73a50`.
  - Mortar: `TppPermanentGimmickMortarGmObjectFactory::CreateGameObject` allocates then calls `thunk_FUN_145e8bb00`.
  - Fultonable container: `TppPermanentGimmickFultonableContainerGmObjectFactory::CreateGameObject` allocates then calls `thunk_FUN_145de2210`.

These are factory allocation targets, not yet identified as constructors or interaction handlers. Do not name them as such until the thunk and target function are decompiled.

**Next Ghidra pass (high-value, exact targets):**
1. Resolve each thunk address in the exact game executable and follow it to the concrete constructor/initializer.
2. Recover the vtable and enumerate virtual slots for each GameObject class.
3. Identify the message/command dispatch entry, tick/update, and any player-occupancy or interaction state methods.
4. Trace aim/traverse, trigger, ammo/cooldown and projectile creation separately.
5. Compare the three emplacement classes to identify shared base behaviour, then compare the FultonableContainer class for a common extraction mechanism.
6. Inspect the FOX2 parameter registration function's string references to recover property names; the current report only shows registration/export calls.

This is now the primary native reverse-engineering route for W3 and the container part of W2. It replaces speculative searches for a generic Lua emplacement API.


## 19. Ghidra field map — shared Player interaction controller

The same `instance-limit-report.txt` contains a field-access map for `tpp::gm::player::impl::Player2PadOperatorControllerImpl`. This is a high-value shared entry point: one controller contains distinct update/search state for Fulton containers, Fulton targets, Gatling guns, mortars and machine-gun emplacements.

### 19.1 Emplacement controller blocks

All offsets below are **relative to the `Player2PadOperatorControllerImpl` object**, not absolute addresses. The field map is from `instance-limit-report.txt`; do not combine it with dev-build offsets until the executable/build mapping is verified:

| Interaction | State block | Accessing methods in report |
|---|---:|---|
| Gatling gun | `0x22B0–0x22C4` | `UpdateGatlinggun`, `SearchGatlinggun`, `RemakeSearchGatlinggun`, `SearchEludeGimmick`, `UpdateGimmickSearch` |
| Mortar | `0x2650–0x2664` | `UpdateMortar`, `SearchMortar`, `RemakeSearchMortar`, `UpdateMoveStatus`, `UpdateGimmickSearch` |
| Machine gun | `0x29F0–0x2A04` | `UpdateMachinegun`, `SearchMachinegun`, `RemakeSearchMachinegun`, `SearchEludeGimmick`, `UpdateGimmickSearch` |

Each block contains three float fields, a 32-bit field, a shared float used by `UpdateGimmickSearch`, and a byte/uint search-state field. This strongly suggests per-interaction search/update state, but the report alone does not establish which fields are target pointers, timers, aim values or state flags.

### 19.2 Fulton controller blocks

- Fultonable container: `UpdateFultonContainar` uses `0x1B70–0x1B84`; the state is also read by `SearchFultonContainar`, `RemakeSearchFultonContainar`, `IsConatainarIsNuke`, `OnUpdateShowActionIcon` and `UpdateExecActionCompleted`.
- General Fulton: `UpdateFulton` uses `0x3C10–0x3C24`; `SearchFulton` and `RemakeSearchFulton` share its state.
- Fulton percentage/target/signal: `UpdateFultonPercentage` uses `0x3C30`; `GetCurrentFultonTargetId` reads `0x3C38`; `UpdateFultonSignalReciver` uses `0x3C3C–0x3C42`; `SetCalcFultonSignal` and `SetFultonSignalRecive` also touch `0x3C42`.

This is a direct native route to identify how the game selects the active Fulton target and exposes the current target ID. Decompile these methods before designing a new target locator. The native current-target ID may be a more direct identity input than a mission-table scan, but its cross-copy stability must still be verified.

### 19.3 CQC and carry caution

`StartCqcActionIcon` is a method on this same controller, but the field map does not reveal a dedicated CQC state block. Treat it as an action-icon/interaction entry point, not proof of CQC execution or target control.

The report's `SearchTrashboxCarry`, `SearchTrashboxForceIn`, `SearchTrashboxUnLoadCarry`, `SearchToiletCarry` and `SearchToiletUnLoadCarry` methods refer to container/toilet interactions. Do not confuse these with carrying a soldier or hostage on the player's shoulder. A separate body-carry implementation still needs to be found.

### 19.4 Recommended Ghidra order

Decompile the controller methods first, because they share target-search state:

1. `UpdateGimmickSearch` and `UpdateMoveStatus`.
2. `SearchGatlinggun` / `RemakeSearchGatlinggun` / `UpdateGatlinggun`.
3. `SearchMortar` / `RemakeSearchMortar` / `UpdateMortar`.
4. `SearchMachinegun` / `RemakeSearchMachinegun` / `UpdateMachinegun`.
5. `SearchFulton` / `RemakeSearchFulton` / `UpdateFulton` / `GetCurrentFultonTargetId`.
6. `SearchFultonContainar` / `RemakeSearchFultonContainar` / `UpdateFultonContainar`.
7. `StartCqcActionIcon` and its callers.

Also inspect `ExecuteRegisterActionButton`, `MakeExecActionButtonWithKeyType`, `ExecActionButtonWithKeyType`, `OnUpdateShowActionIcon`, `UpdateExecActionCompleted` and `GetShowIconUniqId`; these are the action-button/target-selection path around `StartCqcActionIcon`. Compare `GetCurrentFultonTargetId` (a 16-bit field at `this+0x3C38`) with the GameObject ID and the `Fulton` message identity tuple; do not assume they are the same identifier.

The separate `JO-INV-04_FOX-PAD-INPUT-CHAIN.txt` contains dev-build decompilation bodies for the same symbols. In that dev mapping, `UpdateGatlinggun` calls `SearchGimmickId` with type index `0x50`, `UpdateMortar` uses `0x51`, and `UpdateMachinegun` uses `0x52`; all search within a 5.0 m interaction radius and update breakable-gimmick state. Their retail/build-1 addresses are respectively `0x140B05DA0`, `0x140B06810` and `0x140B065C0`; the dev decompilation addresses are `0x140A5C0D0`, `0x140A5CAC0` and `0x140A5C890`. The dev bodies use different `this+` offsets from the retail field map. Use the matching executable's addresses and offsets only.

The same report shows `ExecuteRegisterActionButton` at retail `0x140AFCCE0` dispatching through `MakeExecActionButtonWithKeyType`, `ExecActionButtonWithKeyType`, `UpdateActionIconInput` and `UpdateExecActionCompleted`. `StartCqcActionIcon` at retail `0x140B03900` calls HUD `CommonDataManager::StartCqcActionIcon`; this is an action-icon/UI call, **not** the CQC execution function. Treat `GetCurrentFultonTargetId` as a candidate target index for the controller's current UI/interaction context, not a proven cross-instance GameObject ID.

For each method, record the absolute function address from the exact executable, its callees, object-ID fields, GameObject commands, input masks, action-state transitions and any message sends. The current report provides member offsets and method names, not the retail method bodies. Its carry methods are specifically trashbox/toilet carry interactions; it does not identify a general soldier-body carry implementation.


## 20. Build-mapping warning — retail and dev bodies must not be mixed

The recovered `JO-INV-04` and `JO-INV-05` reports explicitly contain separate build-1 retail and dev address mappings. For the emplacement search methods:

| Method | Retail/build-1 address | Dev address |
|---|---:|---:|
| `UpdateGatlinggun` | `0x140B05DA0` | `0x140A5C0D0` |
| `UpdateMachinegun` | `0x140B065C0` | `0x140A5C890` |
| `UpdateMortar` | `0x140B06810` | `0x140A5CAC0` |

The decompiled bodies available in `JO-INV-04` are at the dev addresses. The field offsets in `instance-limit-report.txt` are from a different address mapping and do not match those dev bodies. The algorithmic clues (type IDs 0x50/0x51/0x52 and 5 m search radius) are useful, but the dev `this+` offsets must not be copied into a retail patch.

Before any native hook or memory access is implemented:
1. Identify the exact executable SHA/version used by both PCs.
2. Select the corresponding build mapping in the Ghidra database.
3. Decompile the retail/build-1 method bodies at the retail addresses if that is the runtime executable.
4. Reconcile class size, vtable, member offsets and function addresses against that exact binary.

This build distinction is a hard safety gate. A correct algorithm with offsets from the wrong executable can still corrupt the controller or target object.


## 21. Highest-priority cross-system hypothesis — global local-player identity overwrite

The recovered Ghidra source exposes a potentially shared cause for interaction failures:

- `PlayerInfoImpl::SetLocalPlayerId` is a static setter whose body is simply `g_localPlayerIndex = param_1`.
- `Player2GameObjectImpl::AllocResourcesImpl` computes a per-object value at `this+0x224`, writes it to the object and a `Player2BlockController` static field, then calls `PlayerInfoService::SetLocalPlayerId(*(uint *)(this+0x224))` **unconditionally**.
- The same `AllocResourcesImpl` subsequently creates a `Player2PadOperatorController` for that Player2 object.
- The controller's action-button path reads an interface pointer through its parent Player2 object (`parent+0xB0` in the dev decompilation). The exact interface/vtable identity still needs resolving.
- The game also has a process-level `PadMapping` singleton with logical-to-physical pad getters/setters for pads 0–3. This proves a pad mapping layer exists; it does not yet prove that each mirrored Player2 object receives an independent pad.

**Why this matters:** if creating the remote mirror Player2 executes the same `AllocResourcesImpl` path with player index 1 after the local actor was initialized with index 0, the global `g_localPlayerIndex` could be overwritten. Systems that consult `PlayerInfo.GetLocalPlayerIndex` could then classify the wrong actor as local. This could affect CQC, carrying, Fulton, emplacement action selection and other interaction systems together, rather than requiring four unrelated fixes.

**Status: high-priority hypothesis, not a confirmed root cause.** The current report does not prove that the mirror actor executes this exact allocation path or what value its `this+0x224` contains. Do not patch `SetLocalPlayerId` yet.

The Player-message diagnostic now records `PlayerInfo.GetLocalPlayerIndex()` as `local_index` at each emplacement/carry event. On the first two-PC run:
1. Record the value immediately after partner spawn and at each interaction.
2. Compare it with the actual local actor index on that PC.
3. Compare host and guest results.
4. If the value changes to the mirror's index, trace which actor's `AllocResourcesImpl` performed the last write and whether the mirror flag should suppress it.
5. Only then consider guarding/restoring `SetLocalPlayerId` for mirror actors, with regression tests for local death, respawn, vehicle ownership, camera, CQC, Fulton and action-button input.

This is the most promising shared-root-cause check to perform before implementing separate interaction replication protocols.
