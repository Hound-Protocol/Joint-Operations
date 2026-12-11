# Player2 input routing and identity

Author: Joint Operations research · Date: 2026-12-09 · Game build: retail PC TPP 1.0.15.4 · Status: Static call-chain investigation; independent input unproven

Evidence labels: **CONFIRMED** is direct evidence within the named report/build; **INFERRED** is a supported interpretation; **UNKNOWN** is unresolved.

## Question

Does each native `TppPlayer2` instance own an independently selectable input source, and can JO map a remote participant to that source without changing the host's local controls?

## Short answer

The native Player2 setup creates a `Player2PadOperatorController` and obtains a Quark interface identified by the FoxRE hash database as `TppPlayerPad`. The controller reads input through that owner-associated interface. This is a concrete adapter seam and a strong research lead.

It does **not** prove that the underlying pad source is unique per Player2, that the interface selects a separate physical controller, or that a network-fed adapter can be substituted safely. The same allocation path also calls `PlayerInfoService::SetLocalPlayerId`, raising a possible process-wide identity collision that remains to be tested.

## 1. Evidence sources

- JO-INV-03: broad player/input routing scan.
- JO-INV-04: FOX pad input chain.
- JO-INV-05: pad adapter ownership and field relationship correction.
- JO-INV-06: Quark input adapter identification and third-party source audit.
- `player2-control-scan.txt` and `player2-control-trace.txt`.
- Four FoxRE hash-dump archives; newest `mgsv-hashdump.zip`, 78,971 entries, targeting retail TPP PC 1.0.15.4.

The source executable remains local. The addresses below are from the supplied static-analysis reports and must be rechecked against the pinned executable before implementation.

## 2. Native input setup chain

The current reconstructed chain is:

```text
Player2GameObjectImpl::AllocResourcesImpl
  -> obtains Quark interface using descriptor hash 0xff962577096f
  -> stores the interface pointer on Player2GameObjectImpl (+0xD0)
  -> creates Player2PadOperatorController
  -> stores controller on Player2GameObjectImpl (+0xF0)

Player2PadOperatorController::Create
  -> constructs Player2PadOperatorControllerImpl
  -> owner pointer is passed as Player2GameObjectImpl +0x20

Player2PadOperatorControllerImpl::ExecuteRegisterActionButton
  -> resolves owner +0xB0
  -> reaches Player2GameObjectImpl +0xD0
  -> invokes virtual methods for pad axes/buttons
  -> updates movement status
```

Reported retail address for `Player2PadOperatorController::Create`: `0x140AFC770`. The report associates `ExecuteRegisterActionButton` with `0x140AFCCE0`. Verify exact symbol/address pairings in the local Ghidra project before using them as patch points.

### Corrected field interpretation

JO-INV-05 corrected an earlier ambiguity in the adapter/controller relationship:

| Player2GameObjectImpl offset | Reported role |
|---|---|
| `+0xD0` | Quark-derived input interface pointer |
| `+0xF0` | `Player2PadOperatorController` instance |
| `+0x310` | Retained Quark object/reference (as reported) |

The owner pointer passed to controller creation is `this + 0x20`; the controller's owner-relative lookup at `+0xB0` reaches the input interface at `this + 0xD0`.

This distinction matters: the controller is not the same object as the Quark interface.

## 3. Quark descriptor identification

The descriptor requested by Player2's setup is:

```text
0xff962577096f
```

The supplied FoxRE hash database identifies this as `TppPlayerPad` (class/type), with five executable references.

JO-INV-06 also reports a matching `PadImpl::GetInterface` branch:

```cpp
if (param_2 == 0xff962577096f && this != nullptr && this != -0x20)
    return (QuarkInterface *)(this + 0x30);
return nullptr;
```

Within the inspected retail build, this directly connects the descriptor to a `TppPlayerPad` Quark interface. The Player2 controller then reads input through virtual methods on the owner-associated interface.

## 4. Player identity side effect

The same `AllocResourcesImpl` path writes a value at `Player2GameObjectImpl +0x224` and calls:

```text
PlayerInfoService::SetLocalPlayerId(*(uint *)(this + 0x224))
```

Other fields at `+0x228`, `+0x22c` and `+0x230` are written in the reported allocation path, but their semantics are not established.

**Risk hypothesis:** if multiple Player2 instances execute this allocation path, repeated calls to `SetLocalPlayerId` may overwrite a process-wide local-player identity. That could cause multiple instances to share one logical local identity even if each stores a separate pad-interface pointer.

This is not yet a confirmed collision. The setter's storage duration, global/thread-local scope, callers, and consumers must be traced.

## 5. What the current evidence proves

| Statement | Status |
|---|---|
| Player2 allocation requests Quark descriptor `0xff962577096f`. | CONFIRMED in the static-analysis reports |
| FoxRE identifies that descriptor as `TppPlayerPad`. | CONFIRMED in the supplied hash database |
| `PadImpl::GetInterface` recognizes the same descriptor and returns an interface subobject. | CONFIRMED in JO-INV-06 report |
| Player2 creates a pad-operator controller. | CONFIRMED in the reported allocation/call chain |
| Controller reads axes/buttons through the owner-associated interface. | CONFIRMED in the reported static trace |
| Each Player2 stores its own interface pointer field. | CONFIRMED as an object-field relationship in the report |
| Each Player2 gets a different physical controller/input stream. | UNKNOWN |
| Quark service/interface is unique per Player2 rather than shared. | UNKNOWN |
| `TppPlayerPad` selects a pad index or reads global device state. | UNKNOWN |
| A remote network adapter can safely replace/feed the interface. | UNKNOWN |
| `SetLocalPlayerId` overwrites process-wide state. | UNKNOWN |
| `SetPadMask` / `ResetPadMask` provide independent ownership. | UNKNOWN |

An instance-owned pointer is not, by itself, proof of an independently sourced input stream.

## 6. Related signals and classes

The hash dump also identified these signal names:

```text
TppSetPadMaskSignal                         0x1409c7b56
TppPlayer2ChangeEquipSignal                 0x1409c6cdd
TppPlayer2UnsetEquipSignal                  0x1409c7738
TppPlayer2RequestFultonSignal               0x1409c70d9
TppPlayer2GetAvatarEditorResourceSignal     0x1409c775e
TppPlayer2SetVisibilityToEquipSignal        0x1405bf63f
```

Other related names include `TppPlayer2Info`, `TppPlayer2BlockControllerData`, `TppPlayer2BlockControllerDataBody`, `TppPlayer2LocatorParameter`, `TppPlayer2Parameter`, `TppPlayer2ModelController`, `TppPlayer2CameraParameterSystem` and `TppPlayer2ActionCommandHandler`.

These are search leads. A symbol or signal name alone does not establish its call semantics or runtime effect.

## 7. Required next tests

### JO-INV-13 — local identity and input ownership trace

1. Trace `PlayerInfoService::SetLocalPlayerId` to its actual storage location and all read sites.
2. Determine whether the stored identity is global, thread-local, per-session, or per-object.
3. Trace `TppPlayerPad` creation and `PadImpl::GetInterface` ownership. Establish whether the interface instance is shared or per Player2.
4. Trace pad-index/device selection below the Quark interface into FOX pad / HID input.
5. Trace `TppSetPadMaskSignal`, including set/reset call sites and whether it is global or instance-scoped.
6. Compare the input path of ordinary Player/Snake with Player2.
7. Identify a safe controlled experiment before patching or substituting any interface.

### Runtime proof ladder

| Test | Pass condition |
|---|---|
| One Player2 | Controller reads expected input source without changing ordinary Snake input. |
| Two Player2 objects | Both remain valid and their input-interface identities can be observed separately. |
| Two local input sources | Each object responds only to its assigned physical device. |
| Remote adapter prototype | A controlled test adapter drives one Player2 without taking over host-local input. |
| Two PCs | Each peer sees the remote character move from network state while local input remains isolated. |

Do not jump from static interface separation to a claim of multi-controller support.

## 8. Prior-art caution

The inspected third-party source includes pad proxy/input hooks and player-position-by-session-index helpers. Those show how that project approached input and participant identity, but they do not prove native TPP maps a distinct controller to each Player2. A proxy DLL observing pad state is not equivalent to independent per-instance routing.

## Sources and related notes

- [Native Player2 architecture](native-player2-architecture.md)
- [Exe analysis](exe-analysis.md)
- [Prior-art study: Dynamite](prior-art/dynamite.md)
- Internal evidence artifacts: JO-INV-03, JO-INV-04, JO-INV-05, JO-INV-06, FoxRE hash-dump archives, `player2-control-scan.txt` and `player2-control-trace.txt`.


## 8. Quark architecture cross-reference (JO-INV-13)

The MGSV Modding Wiki documents Quark as a global subsystem registry initialized through `QuarkInitialize` and `GameCoreModule::Init`. It shows creator/collector registration and later retrieval from a global table. This gives context for the descriptor lookup in our trace but does not tell us whether `TppPlayerPad` is a singleton, per-owner interface or proxy.

The wiki's example offsets are not portable to our 1.0.15.4 build. The next task is to identify the actual creator, collector, concrete implementation and vtable in our Ghidra project. See [JO-INV-13](quark-player2-ownership.md).

## 9. Required proof before input adapter work

Do not implement synthetic or network-fed input until the following are known:
- concrete `TppPlayerPad` implementation;
- interface allocation and ownership scope;
- physical device selection path;
- relationship between Player2 instance index and local-player identity;
- update/job thread and safe sample/injection point;
- whether Player2 allocation changes a shared `PlayerInfoService` identity.

The existence of a Player2-owned pointer is not proof of an independent input stream. A global Quark registry is not proof that the returned interface is shared. Both interpretations remain open until traced.
