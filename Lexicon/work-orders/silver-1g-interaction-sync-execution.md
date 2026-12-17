# Silver 1-G — World interaction synchronization execution

**Status:** Research and execution plan; implementation not started  
**Prepared:** 17 December 2026  
**Repository baseline:** main at e54f6a4170367f5882d7b9b3e2a3e29e0bca64d3  
**Target:** MGSV: The Phantom Pain PC 1.0.15.4; two-player Steam co-op  
**Candidate delivery:** Silver 1-G (provisional name; do not assign a release version until the source and package are fixed)

## 1. Purpose and release intent

This work order consolidates the player-reported gaps from Aaron and the existing Joint Operations weapon-readiness and world-sync work into one coordinated engineering delivery.

The intended release should improve the actual two-player gameplay contract, not merely make remote animations appear. Each feature must have a verified owner, target identity, state transition, receiver-side application, duplicate suppression and recovery path.

The release may contain several independent implementations, but each subsystem retains its own protocol and acceptance gate. Do not force emplacement operation, Fulton, CQC, carrying and weapons into one generic event handler. Share only proven infrastructure: session/mission identity, entity identity, sequence/deduplication, epoch validation, diagnostics and reliable/unreliable transport policy.

**Release rule:** include only features that pass their individual gates. A partial implementation must remain disabled or clearly marked experimental. No merge or publication is authorized by this document.

## 2. Current baseline and package provenance

### 2.1 Repository state

The live main branch was inspected at:

- Commit: e54f6a4170367f5882d7b9b3e2a3e29e0bca64d3
- Current root README describes a playable two-player beta in Mother Base (30050), Afghanistan (30010) and Africa (30020).
- Current status document is Lexicon/current-status.md, dated 16 December 2026.
- Current source tree reports DDT-derived runtime version 0.15.5 in CMake.
- PR #337 is merged; its equipment-readiness fallback and detailed resource-group diagnostics are source-side work, not proof of inclusion in the latest public package.

### 2.2 Critical release/source distinction

The Silver 1-F release is not the current runtime source snapshot.

The import record says:
- Silver 1-A was the upstream author's exact DDT 0.15.4 package.
- Silver 1-B through Silver 1-F changed launcher/platform packaging while leaving the in-game loader unchanged.
- The current ddt source tree reports 0.15.5.
- A changed player runtime must be tied to an exact source commit, build flags, build receipt, binary hashes and package contents.

Aaron's supplied weapon logs were identified as build 0.15.4+623af1a. Do not use those logs as runtime validation of current main or the 0.15.5 candidate. First reproduce the reported issues on a single, identified candidate build installed on both PCs.

**Required baseline action:** create a clean Windows Release candidate from the current reviewed source, record its exact commit and SHA-256, install the same package on Aaron's host and guest, and collect fresh logs from both. The Silver 1-F release package is a comparison baseline only.

## 3. Evidence ledger — what the repository already proves

The following distinctions are mandatory in implementation reviews.

### 3.1 Weapon/equipment state

Confirmed source work:
- PR #337 improves equipment readiness diagnostics and selected safe fallback cases.
- Slot/equipment context is separately observed through partner weapon context telemetry.
- The previous Aaron logs show host/client disagreement between remote slot/equipment and local body slot/equipment.
- Native fire is intentionally constrained by ownership and visual-fire gates.

Not yet proven:
- That the 0.15.5 source resolves Aaron's exact slot mismatch.
- That the latest candidate correctly handles every slot transition, including unknown/transient slot values.
- That the native engine accepts a shot, consumes ammunition and produces one authoritative hit.
- That reload state and ammunition parity are correct in a real two-PC session.

Do not force remote slot values into local body slots and do not weaken mismatch refusals.

### 3.2 Fulton — existing support is deliberately narrow

The current world-sync protocol defines reliable operation 0x46 FULTON with exactly two kinds:
- kind 1: soldier, identified by the Fultoner's game-object ID and a soldier entity hash;
- kind 2: vehicle, identified by the Fultoner's local ID plus vehicle type and position.

The receiver path is also type-specific:
- Soldier extraction uses the existing W1 enemy outcome path and RequestForceFulton on the receiver's local soldier copy.
- Vehicle extraction is handled through VEHICLE_GONE / world_vehicle_rules and the receiver's own vehicle Fulton path, with matching and fallback rules.
- The sender's local Fulton attach animation is mirrored onto the partner puppet through the Fulton act map.

This is not generic Fulton replication. The current wire schema has no target class or payload for containers, animals, prisoners that are not in the enemy map, or other extractable objects. The implementation must inventory actual stock target classes before extending the protocol.

Evidence and limits:
- The r1101 worker scenario covers soldiers in both directions and a guest-to-host vehicle case; it is a hidden worker scenario, not a fresh human two-PC acceptance receipt.
- The default-play scenario documents that some vehicle directionality and option combinations remain unproven.
- The protocol's one-save option changes the default reward policy and must not be enabled without an explicit project decision.
- Object pool IDs are local to each game. A received local ID must never be assumed to identify the same object on the other PC.

### 3.3 CQC — player-on-player is not enemy CQC replication

The repository has a partner melee module. It observes the local player's CQC strike acts (113/114), checks reach and facing against the remote player body, then queues one friendly hit so the victim's own game applies the stock player sleep/downed state.

This is a specific player-versus-player behaviour. It is not a general CQC system for enemy soldiers, staff, holds, throws, interrogation or carry transitions.

The remote pad contract explicitly excludes:
- CQC bit 0x8000;
- ACTION bit 0x20, which aliases MOVE_ACTION, JUMP, RIDE_ON/OFF and CQC_KNIFE_KILL.

The exclusion is intentional: blindly replaying these bits against body 1 can trigger actions against the receiver's local world or the wrong target. Do not simply add either bit to the remote input mask.

The existing partner melee logic also detects when the local CQC is targeting a soldier/staff member and suppresses a false player hit. The stock CQC target signal is therefore useful evidence for a future semantic event, but it does not by itself replicate the interaction.

### 3.4 Carry — current native module is teammate carry

The native coop_carry module and its protocol are specific to the two player bodies:
- Body position access is explicitly limited to player body IDs 0 and 1.
- The carry state exposes two BodyCarry records.
- The 20-byte carry message contains start, drop and readiness events, plus mission, epoch, sequence and sender/victim player generations.
- The teammate pickup worker scenario downs the guest, grants carryability, has the host pick up the guest, move and put them down, then wakes them.

This is not a general enemy/soldier carry protocol. It has no target soldier entity ID, no target class, no enemy attachment identity and no soldier lifecycle semantics. Reusing the teammate protocol for enemy carrying would be a category error.

### 3.5 Emplacements — no operation replication implementation located

The repository searches for mortar, machine-gun emplacement, anti-air and turret did not identify a dedicated emplacement operation module or an emplacement operation protocol.

The research state inventory lists destroyed comms, anti-air radar, generators, mortars and gun emplacements as host-owned reliable mission events. That is a proposed/destruction-state category, not proof of occupant, aiming, firing, ammunition or projectile synchronization.

The world-sync design also leaves open whether a soldier at a gun emplacement responds correctly to the existing soldier-placement command. That is not an emplacement replication implementation.

Treat the following as separate unknowns:
- interaction and occupancy;
- operator identity;
- weapon orientation / elevation;
- trigger and firing cadence;
- ammunition and reload;
- projectile ownership and trajectory;
- impact and damage outcomes;
- exit, interruption and death;
- destroyed/disabled state.

### 3.6 Damage wording must be clarified

The old world-sync design explicitly says generic Damage messages do not synchronize numeric HP. The W1 enemy outcome layer synchronizes discrete life outcomes such as neutralized, unconscious, dying, dead and Fulton-recovered.

Aaron's statement that damage to NPCs is the exception must therefore be reproduced and classified:
- Does the remote see a numeric HP change?
- Does the remote only see the NPC enter a terminal/condition state?
- Is it the same NPC entity on both copies?
- Does it happen for player weapons, emplacements, explosions or only one category?

Do not describe outcome-state synchronization as full health/damage replication.

## 4. Root-cause hypotheses and best implementation strategy

Hypotheses below are investigation targets, not confirmed causes.

### 4.1 Emplacement operation

**Likely gap:** player input and native operation state are not being represented by the current partner-player input contract. The remote action bits required to enter/operate some world objects are intentionally excluded, and there is no emplacement-specific state/event module in the current source search.

**Do not try first:** pass raw ACTION/CQC/vehicle input bits through the puppet pad, or mirror only the remote player's animation. This risks executing a local interaction against the wrong object and does not synchronize the emplacement's actual operating state.

**Preferred strategy: semantic emplacement session**
1. Identify each emplacement's stock object class, local game-object ID, stable mission identity and interaction path.
2. Observe the local player action and the target object selected by the stock game. Record read-only traces before hooking or writing.
3. Prove the native occupancy/exit transition and whether the local engine maintains an operator reference.
4. Define a typed session event: begin, update, fire, reload/state change, end, abort. Include a stable emplacement identity, operator identity, session generation, epoch and monotonically increasing sequence.
5. The interaction owner is the only publisher of high-rate aim/firing state for that session. Host validates admission and commits mission-critical outcomes.
6. Send reliable begin/end and discrete transitions; send bounded unreliable aim/firing snapshots at a measured rate. Do not send every frame if the engine only needs change-based state.
7. For the receiver, prefer the stock engine's own operation/attachment path when a verified safe entry point exists. If it does not, use a dedicated remote presentation state and a separately proven fire/outcome path. Never make a remote visual puppet become a second gameplay owner.
8. Keep destruction/disabled state on the existing host-authoritative world outcome path, with one writer and echo suppression.

**Native probe order:**
- mortar;
- fixed machine-gun emplacement;
- anti-air emplacement.

For each type, capture the same action sequence on host and guest: approach, interact, occupy, rotate, fire a short burst, reload if applicable, stop firing, exit, then have the other player repeat. Repeat with both players attempting the same emplacement.

Do not assume the three emplacement types share a native class or handler. A shared protocol is acceptable only after their local state machines are shown to be equivalent.

### 4.2 Fulton of non-soldier/non-vehicle targets

**Likely gap:** current operation 0x46 only models soldier and vehicle kinds. Generic world object extraction is not represented.

**Do not try first:** send the local game-object ID and call a generic Fulton function on the receiver. Pool IDs can differ, object classes have different stock completion paths, and an unqualified call could remove the wrong object or duplicate rewards.

**Preferred strategy: target-class inventory, then typed adapters**
1. Enumerate every Fulton-capable target class from the clean retail Lua scripts and controlled runtime traces. Record the stock observer message, target class, identity fields, native/lua completion path and reward side effects.
2. Build a class matrix: soldiers/staff, vehicles, prisoners, animals, containers/resources and any other observed class. Mark absent or unsupported classes explicitly; do not infer support from a UI prompt.
3. For each class, prove a stable cross-copy identity. Prefer mission placement/hash or a deterministic class/model/spawn identity plus validated position and uniqueness. Local pool index is only a local lookup hint.
4. Capture the full extraction lifecycle: eligibility, attach start, ascent, success/failure, interruption, target terminal state and reward commit.
5. Define one host-authoritative extraction transaction with request ID, target identity, actor, class, epoch, session generation and idempotency key.
6. Receiver resolves the matching local target, validates class/state/range/mission and executes a class-specific stock path. Read back the terminal state.
7. Reward/credit is a separate policy from visual removal. Decide whether both saves receive credit before implementation; do not silently change the existing soldier/vehicle rules.
8. Use a pending ledger for targets that are not streamed/realized, with bounded retries and expiry. Never retry a non-idempotent reward call blindly.
9. Add interruption and failure handling. A failed balloon, target destroyed during ascent, disconnect or mission transition must not leave a phantom target or double-credit.

**First implementation target:** one non-soldier, non-vehicle target class with clear stock identity and a deterministic completion path. Do not generalize to all objects until one typed adapter passes both directions.

### 4.3 CQC synchronization

**Likely gap:** the current design only synchronizes the specific player-versus-player knockdown. Enemy CQC actions are not transported as semantic interaction transactions. Raw CQC/ACTION input is intentionally blocked.

**Do not try first:** add 0x8000 or 0x20 to the partner pad mask, replay act 113/114 on the receiver, or call a target-independent sleep/neutralize command for every CQC. Those approaches lose target selection and action semantics and can affect the wrong local entity.

**Preferred strategy: semantic CQC intent and authoritative target outcome**
1. Instrument stock CQC start, target acquisition, target ID, action variant and completion on the initiating copy. Read-only first.
2. Distinguish at least: player strike, soldier takedown, choke/hold, throw, interrogation/hold-up, and any target-specific CQC variant actually observed in game.
3. Record the target's stable entity identity and the stock target-selection result. The current PlayerStatus CQC_CONTINUOUS signal is evidence of a target interaction, not sufficient target identity on its own.
4. Publish an interaction intent with actor, target, variant, phase, sequence, epoch and source action ID. The host validates that the target exists, is eligible, is not already owned by another interaction and is within plausible range.
5. The authoritative side commits the outcome once. The receiver mirrors the corresponding stock action/animation against its matching target copy, or applies the verified life-state transition if full paired animation cannot safely be invoked.
6. Use explicit begin/hold/finish/cancel semantics for multi-stage interactions. A single “sleep” event is not enough to represent a held target, throw or interrogation.
7. Preserve the current player-versus-player friendly-hit path as a separate interaction kind. Regression-test it so enemy CQC work cannot break partner knockdown/revive.

**First implementation target:** one reproducible stock soldier takedown in both directions, including target identity and both-screen animation/outcome. Add further CQC variants only after that contract is stable.

### 4.4 Enemy/soldier carrying

**Likely gap:** existing carry wire and native hooks represent player body 0/1 only. Enemy carry needs an entity-aware attachment model.

**Do not try first:** continuously teleport a carried soldier to the carrier, freeze all AI, or extend the two-player body ID into an arbitrary entity index. That can fight native animation/physics, break collision and leave enemies permanently attached after interruptions.

**Preferred strategy: authoritative attachment lease**
1. Observe the stock carrier's target selection, enemy carry action, attach point, offset, target transform, release and interruption paths.
2. Determine whether the game already provides a stock attach/parent relationship on the carrier's machine and whether that relationship can be safely mirrored on the receiver.
3. Use a stable enemy entity identity already present in the world roster/outcome map. Do not create a second unrelated object identity system.
4. Begin event creates a bounded attachment lease: carrier, target, attach mode/offset, epoch, generation, start sequence and owner.
5. Carrier's machine publishes low-rate attachment pose/transform state only while the lease is active. The host validates the lease and rejects conflicting carriers.
6. Receiver attaches its matching enemy copy using the stock path if proven; otherwise use a tightly bounded visual transform adapter that does not alter enemy life/AI ownership. Keep visual presentation separate from authoritative enemy condition.
7. End event detaches with a readback. Handle put-down, throw, death, CQC interruption, Fulton, target despawn, carrier disconnect, mission change and link loss.
8. The target's own world outcome remains governed by the existing W1 ledger. Carrying must not create duplicate kill, sleep, Fulton or reward events.

**First implementation target:** sleeping soldier pickup, short carry, put-down and wake in both directions. Add awake/body-drag and CQC carry variants later.

### 4.5 Weapon, projectile and damage track

Keep Aaron's weapon-context mismatch as a separate issue. The current evidence shows a disagreement between remote equipment/slot context and the receiver's local body/equipment context. Do not conflate this with emplacement replication.

The projectile/damage filter remains an ownership safety boundary. Do not remove it. First prove a single-owner fire path, native acceptance, ammo decrement, hit attribution and receiver presentation. Emplacement shots must use the same ownership principles but need not share the exact same native implementation.

### 4.6 Mission 30010 and 30050 equipment reliability

Keep these independent from world-interaction replication:
- 30010 resource-group preflight: use PR #337's detailed diagnostics to identify the exact refusing group/service/owner/bounds check. Correct only the verified failing invariant.
- 30050 fallback: validate the stock 46 / 9 substitutions, A1 readiness refusal and tier-C fallback on the current candidate.
- Ammo/reload: compare actual magazine store, native reload start/exit and post-switch capacity on both copies. Sentinel values such as 65535 must not be interpreted as real ammunition.

## 5. Shared protocol and safety contract

Before adding an operation code, audit the complete current world op table, reserved values, parser, generator, contract tests, queue limits and mixed-version behavior. Do not choose an opcode based on an old document excerpt.

Every new reliable interaction message must carry or be bound to:
- protocol version;
- mission code;
- session/mission epoch;
- local and peer generation or equivalent authenticated identity;
- stable target identity and explicit target class;
- actor identity;
- monotonically increasing sequence / request ID;
- interaction kind and phase;
- bounded payload with strict validation.

Required protocol behaviour:
- reject stale epoch/session messages;
- deduplicate repeated reliable events;
- suppress echoes from receiver-side stock callbacks;
- reject unknown target classes and ambiguous entity matches;
- bound queues and retry budgets;
- expire incomplete interaction leases;
- refuse conflicting owners;
- clear state at mission end, restart, continue, disconnect and re-pair;
- expose a precise refusal reason in logs;
- do not let an old peer silently run a new operation with a different meaning.

Reliable channel:
- begin/end, target terminal transitions, reward commit, ownership handoff and other correctness-critical facts.

Unreliable channel:
- aim, pose, firing cadence/visual state and attachment transforms while an interaction is active. Use measured rates and stale-state expiry.

Authority:
- the initiating client may report an action;
- host validates and commits shared world consequences;
- the owner machine is responsible for high-rate local state while the host arbitrates conflicts and persistent outcomes;
- the receiver mirrors presentation and applies only verified local engine operations.

Do not centralize all physics or pretend the two offline game simulations are identical.

## 6. Execution sequence

### Gate 0 — freeze and reproduce the baseline

Deliverables:
- current main commit and exact build provenance;
- clean Windows Release build;
- same package on two physical PCs;
- both players' game build, launcher build, runtime build, config and SHA-256;
- paired logs and screenshots for each report;
- reproduce in both host/guest directions where applicable.

Pass condition: each symptom is either reproduced on the current candidate or classified as not reproduced / version-specific with evidence. No code change before this gate.

### Gate 1 — read-only native and Lua instrumentation

Add only diagnostics, preferably behind explicit lab settings:
- emplacement target identity, action/occupancy state, aim/firing state and local result;
- Fulton observer class, target identity, lifecycle and stock credit path;
- CQC action variant, target identity, CQC_CONTINUOUS and target outcome;
- enemy carry target identity, carrier state, attach relation, transform and release reason;
- weapon slot/equipment/body context and native fire/ammo/reload acceptance.

Do not mutate engine state in this gate. Ensure logs are rate-limited and do not contain unbounded entity dumps.

Pass condition: each interaction has a traceable local state machine and a stable identity strategy, or is documented as not safely identifiable.

### Gate 2 — pure state machines and protocol tests

Before native integration:
- design payload schemas;
- add encode/decode and invalid-input tests;
- test sequence wrap, duplicates, stale epoch, wrong mission, wrong actor, missing target, unknown class, conflicting owner and timeout;
- test interruption and reconnect state reset;
- test event ordering under delay, loss and reordering;
- verify queue capacity and worst-case packet budget.

Prefer pure portable state-machine tests for all logic that does not need the game process.

Pass condition: protocol/state-machine tests cover both expected and adversarial transitions before native writes are added.

### Gate 3 — implement one vertical slice at a time

Order:
1. Weapon-context root cause and 30010/30050 readiness reliability.
2. Soldier CQC semantic event, one takedown variant.
3. Enemy carry lease, sleeping soldier only.
4. One non-vehicle/non-soldier Fulton target adapter.
5. One emplacement type, starting with the simplest class proven by probes.
6. Remaining CQC variants, Fulton target classes and emplacement types.

Each vertical slice includes:
- source implementation;
- pure tests;
- native safety guards;
- diagnostics;
- hidden worker scenario;
- exact two-PC manual acceptance procedure;
- docs update with evidence labels.

Do not start all native hooks simultaneously. A single successful vertical slice gives a validated pattern to reuse and reduces the number of unverified engine assumptions.

### Gate 4 — integration and regression

Run:
- all DDT fast tests and repository CI;
- native Release build;
- Lua syntax and composed TppMain checks;
- generated contract checks;
- existing worker scenarios for partner movement, weapons, Fulton, carry, vehicles, world outcomes, mission travel and recovery;
- new worker scenarios for every new interaction;
- protocol impairment tests.

Existing acceptance must not regress:
- partner movement, aim, reload, stance and traversal;
- player-versus-player melee and downed recovery;
- teammate carry;
- soldier and vehicle Fulton;
- vehicle seats and world vehicle outcomes;
- W1 enemy conditions and CP phase;
- W3/W4 travel, checkpoint, continue and shared recovery;
- save isolation and one-time rewards.

### Gate 5 — two-PC acceptance

Both directions are mandatory: host acts / guest observes, then guest acts / host observes.

| System | Required cases |
|---|---|
| Weapons | slot transitions, unknown/transient slot, aim, fire, reload, empty magazine, switch during reload, one hit, damage owner |
| Mortar | enter, occupy, aim, fire, exit, death/disconnect during use |
| Machine gun | same sequence, including burst and reload if stock supports it |
| Anti-air | same sequence, including target acquisition and projectile/impact outcome |
| Fulton | every implemented class, both directions, balloon and wormhole where supported, failure/interruption, reward exactly once |
| CQC | soldier takedown, target mismatch, target already terminal, two players target same soldier, player-vs-player regression |
| Carry | sleeping soldier pickup, walk, put-down, wake; target dies/Fultons; carrier dies/disconnects; both players attempt pickup |
| Mission reliability | 30010 resource-group refusal and 30050 fallback with logs from the exact candidate |
| Recovery | packet loss, high RTT, reconnect, mission transition, continue/restart and session teardown |

For every pass:
- both screens recorded;
- host and guest logs collected;
- same build fingerprint recorded;
- target identity and event sequence correlated;
- no duplicate rewards, duplicate damage, orphaned attachments or stale operators;
- no crash, hang or persistent input lock.

Hidden two-process worker success is valuable evidence but does not replace the two-physical-PC gate.

### Gate 6 — release candidate

A release candidate may be cut only when:
- all included features pass their own two-PC acceptance;
- features that did not pass are disabled or omitted;
- current main is green in CI;
- Windows Release build is reproducible;
- source commit, compiler/toolchain, build flags and package manifest are recorded;
- package contents and hashes are verified;
- upgrade and rollback from Silver 1-F are tested;
- changelog and known limitations accurately distinguish supported, partial and experimental features.

No release claim is valid until the downloadable package is verified against the source commit.

## 7. Branch and review structure

Use independent branches / PRs for:
1. weapon context + equipment readiness + reload parity;
2. emplacement observer and one typed emplacement adapter;
3. Fulton target-class inventory and one typed adapter;
4. CQC semantic protocol and soldier takedown;
5. enemy carry attachment lease;
6. shared protocol hardening / tests where changes are genuinely shared.

Avoid a giant PR that changes all hooks, protocol and gameplay state at once. Integrate only after each branch has tests and evidence. If two features need a common protocol helper, land the helper separately with pure tests first.

Every PR description must contain:
- symptom and exact reproduction build;
- root cause with source locations and evidence;
- rejected alternatives and why;
- chosen implementation and safety invariants;
- tests run and tests not run;
- runtime evidence and limitations;
- rollback/feature-disable procedure.

## 8. Explicit stop conditions

Stop implementation and return to research if:
- target identity cannot be resolved uniquely on both copies;
- the stock native path cannot be called safely from the receiver's game thread;
- a receiver operation would award resources or damage twice;
- ownership is ambiguous or a remote event can affect a different local object;
- a hook requires an unverified offset/signature or modifies engine memory without a reversible ownership receipt;
- a feature depends on a mission/script path not present in the supported areas;
- the only apparent fix is to remove a safety gate or replay raw input;
- a test passes only because the worker forces an internal state not reachable in normal play.

When blocked, keep the read-only telemetry and document the missing proof. Do not turn an unknown into an implementation assumption.

## 9. Current blockers and what cannot be proven from repository inspection alone

Repository inspection is sufficient to establish the current protocol boundaries and the mismatch between existing feature scope and Aaron's requested behaviour. It is not sufficient to safely implement engine-level emplacement operation, generic Fulton targets, enemy CQC or enemy attachment.

The remaining hard research requires:
- a clean retail 1.0.15.4 game installation and extracted local scripts;
- the exact current candidate runtime build on two PCs;
- Ghidra/decompiler access to the matching executable;
- controlled live captures for each native action;
- both host and guest logs/screenshots.

Do not use third-party mod code as implementation material. External references may be used as leads only; implementation must be independently derived from the user's own game and project source under the project's clean-room rules.

## 10. Source references

- [Current project status and Priority 1 plan](../current-status.md)
- [Architecture overview](../architecture.md)
- [World-sync protocol](../../ddt/docs/world-sync-protocol.md)
- [World-sync design](../../ddt/docs/world-sync-design.md)
- [Native puppet and action/weapon/CQC research](../../ddt/docs/native-puppet.md)
- [Round-1 action census](../../ddt/docs/anim-round1-actions.md)
- [Carry native implementation](../../ddt/native/coop_carry.cpp)
- [Carry wire contract](../../ddt/native/coop_carry_wire.hpp)
- [Partner melee implementation](../../ddt/native/partner_melee.cpp)
- [Partner melee contract](../../ddt/native/include/mgscoop/partner_melee.hpp)
- [Partner pad-bit contract](../../ddt/native/include/mgscoop/partner_pad_bits.hpp)
- [Fulton worker scenario](../../ddt/tools/worker/scenarios/r1101-fulton-play.txt)
- [Fulton default worker scenario](../../ddt/tools/worker/scenarios/r1101-fulton-default-play.txt)
- [Teammate carry worker scenario](../../ddt/tools/worker/scenarios/coop-carry-probe.txt)
- [State inventory (draft/design matrix; not a current implementation receipt)](../../research/state-inventory.md)
- [DDT import and package provenance](../../ddt/IMPORT.md)
- [PR #337 — equipment readiness diagnostics and fallback](https://github.com/Hound-Protocol/Joint-Operations/pull/337)
