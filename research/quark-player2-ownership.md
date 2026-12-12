# JO-INV-13 — Quark ownership and Player2 input isolation

Author: Joint Operations research · Date: 2026-12-10 · Target: retail Steam TPP PC 1.0.15.4 · Status: static leads consolidated; ownership/runtime test OPEN

## Question

How does retail TPP register and retrieve Quark subsystem interfaces, and does each Player2 instance receive an independently selectable input source through `TppPlayerPad`?

## Confirmed public architecture context

The MGSV Modding Wiki describes Quark as a global subsystem registry initialized through `tpp::gm::QuarkInitialize` and `tpp::gm::GameCoreModule::Init`. It reports 1,505 entries in the documented build and shows creator/collector registration followed by interface initialization. The wiki explicitly cautions that some structure offsets and creator keys are not documented.

This is context for our investigation, not proof that all offsets or entry counts match retail 1.0.15.4.

Source: https://mgsvmodding.wiki/Quark_System/

## Existing JO static evidence

The current 1.0.15.4 reports reconstruct this path:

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

**NOT CONFIRMED:** the interface's allocation scope, uniqueness, underlying physical device selection, or whether the data stream can be isolated per Player2.

A pointer stored on each Player2 object does not prove that the pointed-to interface is unique. A global Quark registry can return a shared singleton, a per-owner object, or a proxy; the current evidence does not settle which.

## Investigation plan

### A. Map Quark registration in the pinned executable

1. Locate `QuarkInitialize`, `GameCoreModule::Init`, `QuarkSystemTable`, creator and collector functions by symbols/strings and cross-references in the 1.0.15.4 Ghidra project.
2. Identify the registration key for `TppPlayerPad` from the local FoxRE/hash database and verify the hash computation/name correspondence.
3. Trace creator invocation, collector storage and returned interface pointer.
4. Determine whether the creator runs once at process/game initialization or once per Player2/owner.
5. Identify object lifetime and ownership: global singleton, per-player, per-controller, thread-local, or other.
6. Record all claims with function address, decompiler evidence, xrefs and confidence. Do not copy 1.0.15.3 wiki offsets into 1.0.15.4.

### B. Trace pad data below the interface

1. Follow the TppPlayerPad virtual calls made by Player2PadOperatorControllerImpl.
2. Identify the concrete implementation behind the vtable in the pinned executable.
3. Trace physical device enumeration and selection, local-player index use, and any owner/instance index arguments.
4. Determine whether input is sampled globally once per frame or independently per controller.
5. Identify the update thread/job and whether the adapter is read on a deterministic point in Player2 execution.

### C. Resolve local identity coupling

The current report records a Player2 allocation path calling:

```
PlayerInfoService::SetLocalPlayerId(*(uint *)(this + 0x224))
```

Trace the setter, all writers/readers and storage scope. Establish whether the value is process-global, object-owned, session-scoped or thread-local. Test whether creating Player2 changes ordinary Snake's local identity. Do not patch around this until the storage model is understood.

### D. Runtime validation after read-only review

Only after a baseline and explicit approval:
- Record local Snake input with no Player2.
- Create Player2 under the approved local experiment.
- Feed a synthetic test source through a reversible adapter only after its ownership and update point are known.
- Verify Player2 receives the test input while Snake continues to receive physical input.
- Verify neutralization and adapter restoration on success, error, actor destruction and game shutdown.

No network input is allowed before synthetic isolation passes.

## Required output

- Quark registration and retrieval call graph.
- Concrete TppPlayerPad implementation and vtable map.
- Interface pointer ownership classification with evidence.
- Device-selection and local-player identity flow.
- Update scheduling/thread context.
- Runtime isolation result: PASS / FAIL / BLOCKED / INCONCLUSIVE.
- Risks and next safe test.

## Interpretation rules

- The wiki's 1,505 Quark count is a public documented-build figure, not an asserted count for our 1.0.15.4 build.
- The wiki's example Quark table offset `0x98` and example vtable offsets belong to its own example and must not be transplanted into JO.
- Do not infer one Quark interface per Player2 from the object field at +0xD0.
- Do not infer a shared interface solely because Quark is global.
- Do not equate `PlayerInfoService::SetLocalPlayerId` with the session member index until traced.
- Do not claim independent physical controllers until tested.

## Sources and related work

- [Player2 input and identity](player2-input-and-identity.md)
- [Native Player2 architecture](native-player2-architecture.md)
- [EXE analysis](exe-analysis.md)
- [MGSV Modding Wiki — Quark System](https://mgsvmodding.wiki/Quark_System/)
- [MGSV Modding Wiki — Ghidra Tips](https://mgsvmodding.wiki/Ghidra_tips/)
- [JO-POC-01 technical evidence](../Lexicon/engineering/JO-POC-01/TECHNICAL_EVIDENCE.md)
