# JO-POC-01 — Open-World Two-Player Prototype

**Status:** Active engineering plan · Current evidence and gate status: [Bronze work order](../../work-orders/bronze-1a.md), [handoff](../../handoff.md)  
**Target:** Retail MGSV: The Phantom Pain PC 1.0.15.4  
**Milestone:** Bronze 1 (ALPHA)  
**Implementation target:** Two PCs, one shared open-free-roam session  
**Prerequisite:** Local native Player2 spawn and control proof

## 1. Objective

Build a two-PC cooperative prototype in which each participant runs their own MGSV process, controls their local Snake, and sees the other participant represented by a native Player2 actor in the same open-world area.

PC A renders local Snake A and remote Player2 B. PC B renders local Snake B and remote Player2 A.

The remote actor must use the native Player2 runtime and movement/action path. A transform-only visual dummy is not an acceptable final implementation.

This work order does not claim that the engine supports more than two players. Four-/16-player allocation, missions, enemy/world synchronisation, vehicles, inventory, matchmaking polish and release packaging are outside this POC.

## 2. Authority and project alignment

This plan implements the accepted Bronze 1 direction in [ADR 0027](../../decisions/0027-bronze-scope-and-native-build.md): two players in open free roam, native C++ implementation, no JO Lua layer in Bronze, Packline networking, and gated development. It supplements but does not silently replace accepted ADRs.

The [Packline design](../../packline.md) describes the current implementation and remaining design. Movement, handshake and Events delivery slices have host-side tests, but a live two-PC Player2 session is not proven. The current game link uses Steam Networking Messages; Sockets remain proposed.

Game-derived resource generation remains local to each player's PC under [ADR 0025](../../decisions/0025-ddt-style-local-build.md). Do not commit or upload proprietary game assets, extracted packages, executable data, or generated game-derived resources.

## 3. Definition of success

The POC is accepted only when:

1. Two separate PCs establish a JO session using the selected supported transport.
2. Each participant sees the other participant in open free roam.
3. Each participant controls their own local Snake without input interference.
4. The remote participant is represented by a valid native Player2 actor.
5. Remote movement is driven through a verified native Player2 update/input path, not only by writing transforms.
6. Basic supported movement states are represented consistently on both PCs.
7. Disconnect and shutdown retire the remote actor safely.
8. The final two-PC free-roam soak test runs for 60 minutes without unexplained crashes or desynchronisation.

The 60-minute soak is the final acceptance test, not an early development shortcut.

## 4. Runtime architecture

Each PC runs its own MGSV simulation:

- Local Snake is controlled by the local game's ordinary input.
- Player2 instance 1 represents the remote participant.
- The remote participant's network data is adapted into the verified Player2 control/update path.
- Packline carries session identity, lifecycle events and movement data.
- The host owns session membership and the authority defined by the project's accepted architecture.

Never transmit process pointers, executable addresses, or local object identifiers as cross-machine identity.

The initial network slice is deliberately small: HELLO/WELCOME, participant slot assignment, PING/PONG, PLAYER movement, JOIN/LEAVE and disconnect handling. Expand only after basic remote movement works.

## 5. Gated implementation sequence

### Gate 0 — Reproducible baseline
Pin and verify the retail executable (including SHA-256), loader, operating system, free-roam mission and clean launch procedure. Establish logs, backups and rollback.

**Pass:** a clean baseline can be reproduced and restored.

### Gate 1 — Native Player2 creation
Structurally decode the retail single-player and two-player FOX2 variants. Trace the resource selection and native creation path. Prefer the original two-player resource configuration where valid; do not guess at unknown FOX2 fields.

**Pass:** Player2 instance 1 is valid in open free roam, Snake remains functional, and creation succeeds across at least five clean launches with diagnostic logs.

### Gate 2 — Visible actor and lifecycle
Resolve required model/parts/motion resources, configure a simple character, position it safely, and verify visibility, animation, basic collision, removal and recreation.

**Pass:** Snake and the second native actor coexist reliably; repeated tests do not leak or duplicate actors.

### Gate 3 — Remote-input adapter proof
Trace Player2 identity and pad ownership. Establish whether the Player2 input interface can be safely fed with a synthetic remote input stream, at a safe update point, without affecting Snake or racing worker jobs.

**Pass:** synthetic input drives Player2 only; Snake remains locally controlled; adapter state is restored on all error paths.

### Gate 4 — Two-PC connection
Implement the smallest validated Packline transport slice. Connect host/client, validate protocol and game versions, assign stable participant identities, exchange movement data and feed the remote input adapter. Implement JOIN/LEAVE and safe disconnect cleanup.

**Pass:** both PCs see and control their own Snake while the remote participant is represented by a native Player2 actor.

### Gate 5 — Movement quality
Add interpolation, bounded extrapolation and large-error correction. Test walking, running, crouching and aiming where supported. Record unsupported actions rather than faking them.

**Pass:** movement remains usable under normal network conditions and recovers from short packet gaps.

### Gate 6 — Reliability
Test startup/shutdown, repeated sessions, separation/rejoining, disconnect, area loading and supported basic actions. Measure frame time, memory, throughput, latency, loss and position divergence.

**Pass:** 60-minute two-PC open-free-roam session without unexplained crashes or desynchronisation.

## 6. Work breakdown

| ID | Task | Dependency |
|---|---|---|
| POC-01 | Baseline and environment report | None |
| POC-02 | Structural FOX2 decode | POC-01 |
| POC-03 | Player2 creation/resource call-chain trace | POC-02 |
| POC-04 | Local Player2 activation experiment | POC-03 |
| POC-05 | Model, parts, positioning and visibility | POC-04 |
| POC-06 | Actor lifecycle and repeatability | POC-05 |
| POC-07 | Player identity and input ownership trace | POC-04 |
| POC-08 | Synthetic remote-input adapter | POC-06, POC-07 |
| POC-09 | Minimal Packline transport slice | POC-01; can be researched in parallel |
| POC-10 | Two-PC remote Player2 movement | POC-08, POC-09 |
| POC-11 | Interpolation and recovery | POC-10 |
| POC-12 | Reliability and soak test | POC-11 |

No task may bypass its prerequisite gate.

## 7. Engineering constraints

- Target retail MGSV PC 1.0.15.4; revalidate all addresses, signatures and offsets against the tester's executable before use.
- Native C++ only for this Bronze POC; no JO Lua runtime dependency.
- Keep hooks isolated, bounded, logged and removable.
- Do not assume a static-analysis address is a safe patch point.
- Do not perform blind global pad-state replacement.
- Do not assume Player2 supports independent input until runtime-tested.
- Do not infer a maximum player count from two-player resources.
- Do not copy, port or mechanically translate DDT, Dynamite or other third-party source.
- Do not overwrite normal saves or modify the original game installation irreversibly.
- Use a dedicated branch and reviewable pull requests; never commit directly to `main`.
- Generated game-derived assets and proprietary game files must remain local and be excluded from Git.

## 8. Required evidence labels

- **CONFIRMED:** directly verified in the target build.
- **OBSERVED:** runtime result captured but not yet independently reproduced.
- **INFERRED:** supported interpretation, not direct proof.
- **UNKNOWN:** unresolved.
- **FAILED:** test attempted and did not pass.
- **BLOCKED:** cannot proceed safely because a prerequisite is unresolved.

## 9. Required task report

Every task must produce a report using the template in [TEST_PROTOCOL.md](TEST_PROTOCOL.md). A successful allocation alone is not proof of a functioning second player. A visible actor alone is not proof of independent input. A successful connection alone is not proof of synchronised gameplay.

## 10. Immediate authorisation

Initial implementation authorisation is limited to POC-01 through POC-04:

1. Verify baseline.
2. Decode FOX2 resources.
3. Trace native Player2 creation and resource loading.
4. Implement the smallest local activation experiment.

Do not start networking or remote-input injection until the relevant gates have passed. Return evidence and blockers rather than working around unknown engine behaviour.


## 11. Updated research inputs for the next build session

The following investigations are now explicit prerequisites for the native actor gate:

- [JO-INV-12 — FOX2 structure and load path](../../../research/fox2-player2-structural-investigation.md): decode both retail resources to a structural representation, map changed properties without guessing, and trace the package selected by free roam.
- [JO-INV-13 — Quark ownership and input isolation](../../../research/quark-player2-ownership.md): map the concrete TppPlayerPad implementation and ownership. This is required before synthetic input adapter work.
- [MGSV Modding Wiki prior-art comparison](../../../research/prior-art/mgsv-modding-wiki.md): public reference context for Quark, serialization metadata, GameObject creation and network synchronizers. All addresses must be revalidated in 1.0.15.4.

### Updated task order

1. **POC-01:** clean baseline, exact game build/hash, rollback.
2. **POC-02 / JO-INV-12:** FOX2 structural decode, package manifest comparison, offset/property map.
3. **POC-03:** runtime resource selection and full Player2 creation call chain.
4. **POC-04:** only after evidence review and explicit approval, smallest reversible local activation experiment.
5. **POC-05/06:** visible actor, animation, safe lifecycle and repeatability.
6. **POC-07 / JO-INV-13:** Quark/TppPlayerPad ownership and PlayerInfo identity.
7. **POC-08:** synthetic input isolation only after ownership and update safety are established.
8. **POC-09:** Packline work can continue in isolation; do not connect remote input until POC-08 passes.
9. **POC-10 onward:** two-PC actor control, movement quality and soak.

The two new investigations are research work packages, not evidence that the underlying questions have been solved.
