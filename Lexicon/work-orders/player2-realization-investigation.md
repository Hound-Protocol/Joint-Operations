# Work order: JO-INV-14 — Native Player2 Allocation and Realization

> **Status notice — 20 December 2026:** this is a pre-DDT, Bronze-era research-only work order. Its original “critical prerequisite for the Bronze 1 second-character route” is not a current blocker for the two-player Silver baseline, which now builds on DDT under [ADR 0041](../decisions/0041-continue-ddt.md). Preserve this document as historical engineering research that may inform future native player-slot/capacity investigations; do not treat it as current implementation tasking or as proof that the current DDT Player2 path is absent. It grants no permission for memory writes, executable/resource changes or live experiments. For current work, follow [CLAUDE.md](../../CLAUDE.md), [current status](../current-status.md), [handoff](../handoff.md) and the private-lab boundary in [ADR 0038](../decisions/0038-private-lab.md).

**Status:** Research-only work order  
**Priority:** Critical prerequisite for the Bronze 1 second-character route  
**Primary target:** MGSV: The Phantom Pain, PC 1.0.15.4  
**Comparative target:** Metal Gear Online (MGO), locally available Ghidra project  
**Lead approval:** This work order authorizes read-only static investigation and documentation only. It does not authorize game-memory writes, executable/resource modification, runtime experiments, implementation changes, or PR merges.

---

## 0. Mission and question

Determine exactly how MGSV's native `TppPlayer2` object is allocated, realized, initialized, registered, identified, controlled, and destroyed.

The central hypothesis is:

> The retail two-player FOX2 configuration changes `totalCount` and `realizedCount` from 1 to 2, and one or both fields may control how many `TppPlayer2` instances the engine allocates or realizes. If so, a configuration-level limit may be part of the reason a second native player is absent in ordinary free roam.

This is a hypothesis, not a finding. Do not write that either field is a maximum, loop bound, allocation count, or runtime guarantee until its use has been traced in executable code.

Use MGO as a comparative reference to help identify engine-level patterns for player-instance management, identity and input ownership. Do not assume that MGO and MGSV share identical implementations.

**Primary deliverable:** an evidence-backed answer to whether MGSV's count configuration is sufficient to request two native Player2 instances, what code consumes those settings, and what additional restrictions—if any—prevent two independently controlled player instances.

---

## 1. Read first / project boundaries

Before analysis, read:

1. `Lexicon/handoff.md`
2. `Lexicon/work-orders/bronze-1a.md`, especially sections 0, 2, 3 and 4
3. `research/fox2-player2-structural-investigation.md`
4. `research/native-player2-architecture.md`
5. The current input/Quark investigation, including JO-INV-13 if present
6. The current route evidence and `research/partner-player-log.md`

Respect the existing Bronze gates. This work order is a static research task and does not change the S5 gate.

### Hard constraints

- Read-only Ghidra analysis. Do not patch, inject, write to, or otherwise modify either executable.
- Do not modify game memory or game resources.
- Do not run runtime experiments that require a game-memory write.
- Do not commit game binaries, game files, extracted assets, memory dumps, proprietary data, or locally generated game-derived data to the repository.
- Do not copy, port, translate, or reuse MGO code. Record architectural observations and independently derived findings only.
- Do not interact with Konami online services, MGO matchmaking, FOB, anti-cheat, or Konami servers.
- Do not introduce Lua into the Bronze implementation.
- Do not change implementation, loader, Workbench, Packline, release, or route-scan code.
- Do not change accepted ADR decisions or bypass the lead's explicit approval.
- Do not merge this work order or any resulting PR. The lead reviews and approves merges.
- Do not expose secrets, account tokens, personal paths, IP addresses, or unmasked Steam IDs in reports.
- Preserve the existing repository's AI attribution and contribution conventions.

If Ghidra databases are not accessible to Claude Code, stop and report exactly what access is missing. Do not claim that a Ghidra project was inspected merely because the user has it open in a separate GUI. Use an available, explicitly configured Ghidra bridge/API, or ask the lead for exports. Do not invent a bridge or assume desktop-session access.

---

## 2. Evidence already available

Treat these as leads to verify against the cited research and supplied artifacts, not as permission to infer runtime behaviour.

### 2.1 FOX2 comparisons

Two distinct single-player/two-player FOX2 pairs have been examined. Keep them separate: they have different file sizes, layouts, hashes and offsets.

**Pair A — 2,224-byte pair**  
Documented in the FOX2 comparison PDF and JO-INV-12 output. The report states that the serialized `PlayerGameObject` has type `TppPlayer2`; `totalCount` changes 1 → 2 and `realizedCount` changes 1 → 2. The listed `TppPlayer2Parameter` values remain unchanged. The PDF reports FoxKit Entity-window confirmation of the property mapping.

**Pair B — 2,128-byte pair**  
The FoxKit `.asset` exports name the same properties. The reported raw differences include:
- `0x220`: `totalCount`, 1 → 2
- `0x250`: `realizedCount`, 1 → 2
- `0x0F8–0x0F9` and `0x4CA–0x4CB`: pointer/address bookkeeping changes

The pair's recorded hashes and byte-level details are in `research/fox2-player2-structural-investigation.md`. Do not copy offsets from one pair into the other.

### 2.2 Existing MGSV symbols / leads

Previously identified research targets:
- `Player2BlockController::RequestToCreateInstance`
- `BlockControllerImpl::RequestToCreateInstance`
- `BlockControllerImpl::CreateNewInstanceNew`
- `Player2GlobalSettings::SetGlobalSettingsAtIndex`
- `Player2InstanceSettings::RegisterSubEntity`
- `Player2PadOperatorController`
- `Player2PadOperatorControllerImpl`
- Quark interface `TppPlayerPad`
- `PlayerInfoService::SetLocalPlayerId`

These names are starting points only. Confirm that each symbol exists in the exact Ghidra program and record its actual address, namespace, signature and evidence. Do not assume names or prior interpretations are correct.

### 2.3 Existing mission-side leads

Prior research identified `TppPlayer2InitializeScript.lua`, `start2nd.lua`, and mission `s10010` references to `TppPlayer2`. These are useful leads that Player2 is not merely an unknown class name, but they do not prove ordinary free-roam support or two simultaneous live players. Do not expand this task into a Lua implementation.

---

## 3. Workstream A — Establish the Ghidra evidence base

For both MGSV and MGO:

1. Record the exact program/executable identity shown by Ghidra:
   - program name
   - executable filename, if available
   - architecture and bitness
   - image base
   - compiler/language specification
   - analysis status and symbol provenance
2. Record whether symbols are native, imported, manually applied, or inferred.
3. Identify whether function names are trustworthy symbols or analyst labels.
4. Record the exact Ghidra project/program version used where available.
5. Confirm that Claude can query functions, references, decompiler output and data types. If it cannot, stop and request the minimum exports needed.

Do not publish proprietary executable contents. Function names, addresses, short structural descriptions and analysis conclusions are sufficient.

**Output:** a compact program-identity and analysis-method section in the investigation report.

---

## 4. Workstream B — Trace FOX2 count fields into MGSV code

This is the highest-priority workstream.

### B1. Establish the data structure

For each FOX2 pair independently:

1. Identify the serialized object and its type.
2. Identify the containing structure/class and the exact fields corresponding to `totalCount` and `realizedCount`.
3. Record field offsets, widths, signedness, alignment and any relevant pointer/reference relationships.
4. Determine whether the fields are members of the same object, a referenced parameter object, or a merged editor view.
5. Follow the resource-loading/deserialization path far enough to establish how these values enter the engine's runtime structures.

Do not infer a field's semantics from its name alone.

### B2. Find every code reference

For each field, search for:
- direct reads
- writes/default initialization
- copies into runtime structures
- accessors or generated property readers
- comparisons and bounds checks
- loops or iteration limits
- allocation-size calculations
- realization/activation decisions
- fallback or error paths

For each relevant reference, record:
- function name and address
- instruction/address of the access
- field offset or accessor
- data type and width
- decompiler excerpt or concise pseudocode
- callers and callees
- why the reference matters

If Ghidra's references are incomplete because of indirect access, vtables, callbacks, reflection, serialization metadata or pointer arithmetic, explain the limitation and use additional read-only cross-reference/data-flow analysis. Do not treat an empty xref list as proof that a field is unused.

### B3. Determine actual semantics

Answer separately for each field:

**`totalCount`**
- Does it define configured capacity?
- Does it cap allocations?
- Is it a count of definitions, slots, instances, or something else?
- Is it read at runtime or only used during resource construction?
- Is it checked against a separate hard-coded maximum?
- Can the value be clamped, overridden or ignored?

**`realizedCount`**
- Does it specify how many instances should be realized?
- Does it control a creation loop or queue?
- Does it describe an initial/desired count, a currently realized count, or a different resource property?
- Is it read before or after allocation?
- Can realization fail or be deferred?
- Is it constrained by `totalCount` or another limit?

Do not assume the names express the engine's actual semantics.

### B4. Build the count-to-instance data-flow chain

Produce a trace in this form, replacing the placeholders with verified functions and fields:

`FOX2 serialized field → deserializer/runtime member → reader → validation/limit → allocation request → instance creation → realization/registration`

If a link cannot be established, mark it **unresolved** and state what evidence is missing. Do not bridge gaps with guessed function names.

**Required conclusion:** classify each field as one of:
- confirmed allocation limit
- confirmed realization request/count
- confirmed metadata/configuration only
- confirmed unused in the examined path
- unresolved

A field may have more than one role; explain the evidence.

---

## 5. Workstream C — Trace the complete MGSV Player2 lifecycle

Start with the existing symbols in section 2.2, then follow actual callers/callees and data flow both upstream and downstream.

Build the lifecycle in distinct phases:

1. **Request:** who asks for a Player2 instance and under what conditions?
2. **Admission:** what limits, guards, indices or preconditions are checked?
3. **Allocation:** where is storage/instance state allocated? What determines the number of instances?
4. **Construction:** what constructor/factory or object creation path is invoked?
5. **Settings:** how are per-instance and global settings assigned?
6. **Initialization:** what initialization steps must succeed?
7. **Registration:** how does the instance register its sub-entities and game-world presence?
8. **Activation/realization:** what exact engine state or transition constitutes realized/active?
9. **Operation:** what systems subsequently locate and use the instance?
10. **Teardown:** how is it destroyed, unregistered, reset or recreated?

For each phase, document:
- verified function(s), address(es), signatures
- callers and callees
- structures and fields read/written
- player index, instance ID, handle or pointer propagation
- return values and failure conditions
- evidence level and remaining ambiguity

### Critical distinction

Do not conflate:
- a slot being available
- memory being allocated
- a C++ object being constructed
- a game object being registered
- an object being realized/activated
- a controllable character being present in the world

Define the engine's actual state transitions from code. If the engine uses a different lifecycle vocabulary, use that vocabulary and explain it.

---

## 6. Workstream D — Find independent hard limits and identity constraints

The count fields may not be the only restriction. Search the relevant MGSV subsystems for:

### D1. Capacity and index limits
- fixed-size arrays, pools and tables holding player instances
- array bounds checks and index validation
- hard-coded maximum player count constants
- loops with fixed bounds
- slot allocation and reuse
- resource/group limits
- per-block or per-controller instance limits

For each candidate limit, establish whether it applies to Player2, all players, local players, network peers, or another unrelated category.

### D2. Identity and ownership
Trace `PlayerInfoService::SetLocalPlayerId` and all relevant readers/writers:
- Is local player identity process-global, per-instance, per-controller, or indexed?
- Can two player instances retain distinct IDs simultaneously?
- Does creating Player2 overwrite Player1's identity?
- Are IDs assigned during allocation, initialization, registration or later?
- Are there assumptions that only one local player exists?

Treat the suspected global-identity overwrite as an open hypothesis until proven.

### D3. Input ownership
Trace:
- `Player2PadOperatorController`
- `Player2PadOperatorControllerImpl`
- `TppPlayerPad`
- relevant controller/operator interfaces and ownership pointers

Determine:
- how an input source is selected
- how it is associated with a player instance
- whether there are separate input objects or merely a Player2-specific wrapper
- whether ownership is indexed or global
- whether the input path can distinguish two simultaneous player instances
- whether a second controller is actually required or the interface supports an externally supplied input stream

Do not claim independent input is supported merely because a Player2 pad class exists.

### D4. Camera and presentation ownership (secondary)
Only after allocation, identity and input paths are understood, identify whether camera, HUD and presentation are global or per-player. Do not let this secondary workstream delay the core lifecycle answer.

---

## 7. Workstream E — MGO comparative analysis

MGO is a comparison target, not a source-code donor.

1. Identify its player object classes, creation controllers, allocation pools and registration systems.
2. Trace the equivalent phases: request, admission, allocation, construction, initialization, registration, activation, identity, input and teardown.
3. Identify whether it uses a multi-instance player model and where player identity is stored.
4. Identify any comparable count/capacity/realization fields if they exist.
5. Compare the architecture with MGSV only where both sides have evidence.

Create a correspondence table:

| Mechanism | MGSV function/address | MGO function/address | Similarity | Confidence |
|---|---|---|---|---|
| Request/admission | | | | |
| Allocation | | | | |
| Construction | | | | |
| Realization/activation | | | | |
| Registration | | | | |
| Player identity | | | | |
| Input ownership | | | | |
| Teardown | | | | |

Classify each row:
- direct functional correspondence
- partial architectural analogy
- no equivalent found
- unresolved

Do not infer that MGO's networking, online session model or service dependencies exist in MGSV. Do not access or interact with online services.

---

## 8. Required experiments — static first; runtime only with separate approval

This work order authorizes **no runtime modification**.

The static investigation should first establish whether the code path appears to accept two instances. If static evidence remains ambiguous, propose a minimal runtime validation plan in the report, but do not execute it.

A future runtime plan may need to distinguish:
1. unchanged retail single-player configuration
2. retail two-player configuration
3. a controlled configuration where only one count changes
4. a controlled configuration where both counts change

However, do not edit or load modified FOX2 resources under this work order. Any resource modification, game-memory write, injection, patch, or runtime experiment must be separately described and explicitly approved by the lead after the current Bronze route evidence and gates are reviewed.

If a future experiment is proposed, specify:
- exact hypothesis
- one variable changed at a time
- expected observations for each outcome
- safe rollback
- logs/telemetry required
- risks and possible false positives

---

## 9. Evidence and reporting standard

Create the investigation report at:

`research/JO-INV-14-player2-realization/README.md`

The report must include:

1. Executive conclusion (short).
2. Program identity and method for both Ghidra projects.
3. Evidence already available from the two FOX2 pairs, keeping them separate.
4. Field layout and exact code references for `totalCount` and `realizedCount`.
5. Count-to-instance data-flow diagram.
6. MGSV lifecycle diagram from request through teardown.
7. Identity and input ownership findings.
8. MGO comparison table.
9. Confirmed findings, interpretations and unresolved questions, in separate sections.
10. A confidence assessment with rationale, not unsupported percentages.
11. The smallest next validation step.
12. References to repository research and relevant source/function addresses.

### Evidence labels

Use these labels consistently:

- **CONFIRMED — STATIC:** directly supported by executable instructions, cross-references, structures or data flow.
- **CONFIRMED — RESOURCE:** directly supported by the examined FOX2 bytes/editor exports.
- **CORROBORATED:** independently supported by more than one evidence source.
- **INFERENCE:** plausible interpretation, not proven.
- **UNRESOLVED:** insufficient evidence.
- **NOT TESTED:** requires runtime validation.

For every important claim, include the Ghidra program, function, address and the exact supporting operation or data flow. Decompiler pseudocode is a readable aid; use disassembly and references to validate critical claims.

Do not paste large copyrighted code blocks. Summarize the relevant operations and include only short excerpts when necessary.

### Diagrams

Include:
- MGSV Player2 lifecycle call/data-flow diagram.
- Count-field data-flow diagram.
- MGO lifecycle diagram only if enough evidence exists.
- Comparative correspondence table.

Use Mermaid in Markdown if useful. Diagrams must distinguish confirmed edges from unresolved edges.

---

## 10. Completion criteria

This investigation is complete only when:

- [ ] Both Ghidra program identities and analysis limitations are recorded.
- [ ] The two FOX2 pairs are treated separately and their count fields are mapped to the correct structures.
- [ ] Every discoverable reader/writer of both count fields has been reviewed or the limits of the xref search are documented.
- [ ] The semantics of `totalCount` and `realizedCount` are classified with evidence.
- [ ] The count-to-instance chain is traced as far as the executable permits.
- [ ] The MGSV Player2 lifecycle is traced from request through teardown, with gaps explicit.
- [ ] Independent capacity/index limits are investigated.
- [ ] Player identity ownership is established or explicitly unresolved.
- [ ] Input ownership is established or explicitly unresolved.
- [ ] MGO comparison is evidence-based and does not assume equivalence.
- [ ] Findings are separated into confirmed, inference, unresolved and not tested.
- [ ] The report is committed as documentation only, with no game-derived binary/data artifacts.
- [ ] The lead has reviewed the report before any runtime experiment or implementation change.

A finding that `totalCount` or `realizedCount` is not the blocker is a successful result if the evidence rules it out and identifies the next actual restriction.

---

## 11. Final response required from Claude

When finished, report:

1. **What was inspected:** exact Ghidra programs and functions.
2. **What is proven:** concise findings with addresses.
3. **What the count fields actually do:** separate answer for each field.
4. **Whether two native instances can be created:** static evidence and caveats.
5. **What still prevents two independently controlled players:** proven blockers versus unknowns.
6. **What MGO taught us:** only verified architectural comparisons.
7. **What remains unproven:** especially live realization and independent control.
8. **Recommended next step:** smallest useful action, with any required lead approval.
9. **Repository changes:** report path, branch and PR; do not merge.

Do not report the task as successful merely because the symbols were found or because the FOX2 fields changed from 1 to 2. The objective is to trace the engine behaviour behind those values.
