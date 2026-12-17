# Gameplay feature-status register

**Status snapshot:** 17 December 2026  
**Purpose:** distinguish what exists in source from what has been tested in a lab, on two separate PCs, and in a released player package. This is a scoped register of major gameplay systems, not a claim that every small action has been exhaustively inventoried.

Use the evidence ladder in [Lexicon/current-status.md](../../Lexicon/current-status.md#8-status-discipline). A row describes only the named feature and scenario. It does not certify adjacent behaviours.

## Current baseline

| System / feature | Implementation state | Strongest evidence recorded here | Remaining boundary |
|---|---|---|---|
| Two-player session and partner presence | Implemented; supported baseline | Two-PC Steam session recorded 15 Dec 2026; partner movement and event delivery observed | Two players only. This does not demonstrate three or more players, host migration or a production lobby. |
| On-foot movement and body presentation | Implemented | Established playable baseline; selected movement/event delivery included in the 15 Dec two-PC session | Individual animation, traversal and action variants still require feature-specific evidence. |
| Core shared-world outcomes | Substantial implementation | 15 Dec two-PC session recorded selected shared-world synchronization | Not every world object or AI decision is shared. Each game copy still runs local enemy AI/perception. |
| W3 travel / W4 checkpoint and recovery | Implemented behind negotiated level-3 gate | Engineering and fixture evidence recorded in current status | Full real two-PC acceptance matrix remains open; do not treat implementation or fixtures as release acceptance. |
| Enemy positions, patrols and outcomes | Partial | Multiple dated hidden-worker/lab observations; selected outcomes and position correction have bounded evidence | Local AI/perception remains independent. Reinforcements, streaming boundaries, distant guards and alert behaviour can diverge. |
| Jeep driving and passenger seats | Implemented for documented jeep paths | Existing two-copy/online evidence in the DDT-derived README and engineering notes | Do not generalize to every region, moving-vehicle firing case, damage state or vehicle type. |
| Truck front-right cab passenger seat | Enabled by default | PR #355 implementation; PR #356 Windows DDT fast CTest passed on 17 Dec | Native free-seat handshake remains required. Live two-PC Play acceptance is pending. Truck bed and armoured/tank interiors remain unavailable. |
| Remote-player passenger boarding of a partner-driven vehicle | Partial / type-limited | Light-vehicle hidden Play run documented in [native-puppet.md](native-puppet.md) | The truck branch did not run in those passenger runs; truck fallback is unit-tested only. This is a separate path from the truck front-right cab-seat feature above. |
| D-Horse partner ride presentation | Partial | Hidden two-copy tests in both directions, including simulated bad connection | Not tested in a real two-person game in the documented scenario; Africa not tried in the older player-facing record. Pillion pose, steering and lifecycle edge cases remain. |
| D-Walker / buddy sharing | Not established as a complete shared feature | Design and feature-specific implementation notes | Do not advertise complete shared D-Walker, D-Dog or Quiet behaviour. |
| Melee / CQC against partner | Partial | Existing downed-state interaction is documented | Striker's punch animation is not drawn on the victim's screen; visual strike parity remains open. |
| Traversal and gear actions | Partial | Ladders/ledges and some gear/action paths are implemented; evidence varies by feature | Pipes/wall climbing require film/acceptance; box exit motion, online C4 placement, mines, smoke and decoys remain incomplete or unaccepted. |
| Hand signs / knocking | Implemented, acceptance incomplete | Engineering notes record implementation | Do not present as fully accepted without a recorded gameplay run. |
| Supplies / Fultons / pickups | Partial, feature-specific | Selected supply and Fulton behaviours have documented two-copy or two-PC observations | Only stated drop types and directions are covered; broad pickup/resource, support-action and failure-path coverage remains incomplete. |
| Support-helicopter passenger seating | Research / implementation sequence incomplete | E22/M12 research plan | No playable passenger feature should be claimed until local attachment, animation and two-PC network gates pass. |
| Story missions, side ops, hospital prologue, cutscenes | Not co-op complete | Campaign roadmap backlog | Supported free-roam areas do not imply campaign co-op. W5 mission flow remains design work. |
| Linux/Proton gameplay | Not release-accepted | Native Linux launcher has automated and hidden-window checks | Real desktop install, host/join and sustained Linux/Proton gameplay acceptance are not recorded. |
| More than two players | Not demonstrated | No qualifying session evidence recorded | Four, eight and sixteen players remain future scale targets, not current capacity claims. |
| Host migration, dedicated servers, voice/radio, public mod API | Future work | Roadmap/design references only | Not current player features. |

## Reading the register

- **Implemented** means source exists, not that it is enabled in the release or works in every context.
- **Automated-tested** means the named automated test passed; it does not prove a live game scenario.
- **Lab-tested** includes hidden workers and two game copies on one machine. It is not a two-PC session.
- **Two-PC tested** applies only to the recorded scenario and build. It is not automatically release acceptance.
- **Release-accepted** requires the exact published package to pass the required player-facing checks.
- **Partial** describes feature completeness, not test quality. A partial feature can have a passing automated test.

## Evidence gaps that should remain visible

1. Truck front-right cab passenger seat: live two-PC Play acceptance.
2. W3/W4: full two-PC travel, checkpoint, continue, game-over and recovery matrix.
3. Melee: remote victim's view of the striker's punch.
4. Traversal/gear: film-backed acceptance for pipe/wall climbing, box exit, C4 and the missing throwables.
5. Vehicles/companions: separate matrices for player-driven vehicles, AI vehicles, damage, mounts and support helicopter passengers.
6. Weapon readiness: 0.15.5 candidate two-PC fire/reload/damage acceptance; Silver 1-F does not contain the newer candidate runtime changes.
7. Platform and scale: real Linux/Proton acceptance and any session larger than two players.

## Maintenance rule

When a new test lands, update only the row whose exact scenario was exercised. Record date, commit/build, test type, host/guest roles, area, expected result, observed result and archive/log reference. Keep unresolved cases open; do not replace a failed or missing result with a general green label.
