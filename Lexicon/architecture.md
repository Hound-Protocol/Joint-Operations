# Architecture

Status: Current Silver 1 (BETA) architecture overview · Updated: 2026-12-16

This document summarizes the current player/runtime architecture. The inherited implementation's detailed source-level design and evidence remain in the DDT technical records. The accepted playable scope is **two players** in Mother Base, Afghanistan free roam and Africa free roam. See [Current status & Priority 1](current-status.md) for the feature matrix and acceptance boundaries.

## 1. Runtime model

Each player runs their own copy of MGSV and the Joint Operations runtime. The two game processes connect online through Steam Networking Messages / Steam relay. The current supported player session has one **host** and one **guest**.

The mod does not replace MGSV with a separate dedicated simulation. Both game copies continue to run their own local game simulation. Joint Operations synchronizes selected player state, events and world facts so the two sessions can act as a shared co-op experience.

The published Silver 1-F beta supports:
- two-player online sessions;
- Mother Base (30050);
- Afghanistan free roam (30010);
- Africa free roam (30020);
- host-created join codes and Steam invitations through the launcher;
- a separate co-op save flow, including supported host progress handoff.

Story missions, the hospital prologue, side ops and cutscenes are not generally co-op. A website Session Browser / production lobby service, host migration and sessions larger than two players are not implemented or accepted features.

## 2. Networking and session lifecycle

The current Silver runtime uses the Steam Networking Messages path through Steam's relay. Players do not need to configure manual port forwarding. Both PCs need Steam running, the same compatible Joint Operations release and a supported MGSV build.

The normal player flow is:
1. Host opens the Joint Operations launcher and creates a session.
2. The launcher starts MGSV and provides a new join code.
3. Guest joins with the code or a Steam invite.
4. Both continue into the same supported area and pair.
5. The launcher remains open to show connection and partner status.

The join code belongs to one hosted session; a new one is generated when the host creates another session. Host migration is not available. If the host leaves, the session must end or be recovered according to the current implementation; a guest cannot take over as host.

The website Session Browser is not a production lobby or matchmaking service. Current hosting and joining use the launcher and Steam flow.

## 3. Player state and world synchronization

### 3.1 Players

The partner's character is represented on the other game copy with synchronized player state and action presentation. The playable baseline includes movement and supported actions such as stance changes, aiming, reloading, throws and traversal. Downed-player recovery, revive, sleep and carry flows are also part of the inherited runtime, subject to feature-specific validation.

Do not infer that every animation, weapon, character appearance, interaction or edge case is fully synchronized merely because basic movement is playable. See [two-PC play](../ddt/docs/two-pc-play.md) and the detailed runtime records.

### 3.2 Shared world facts

The current synchronization model sends selected events and state changes. The world-sync implementation uses reliable ordered messages for discrete outcomes and a separate unreliable path for frequently changing telemetry.

The design records host commitment for key shared facts such as:
- enemy life-state outcomes and selected attributed events;
- alert / Command Post escalation;
- clock and weather;
- supported travel, progress handoff and checkpoint/recovery operations;
- selected vehicle, supply-drop and Fulton events.

The guest may detect a local event and request that the host commit it. The receiver checks the request against the current session, entity, epoch and state before applying it. This is synchronization of selected facts, not a guarantee that every local game event or every object is replicated.

See [world-sync design](../ddt/docs/world-sync-design.md) and [world-sync protocol](../ddt/docs/world-sync-protocol.md) for the message model, phases, gates and limitations.

### 3.3 Enemy AI and perception

Each PC still runs its own local enemy AI and perception. The synchronization layer shares selected outcomes, alert changes and enemy-position corrections; it does not yet create one identical enemy brain for both worlds.

Consequences include possible differences in:
- which player a guard sees, hears or targets;
- guard animation and tactical decisions;
- movement and position during streaming boundaries or large firefights;
- reinforcement arrival and vehicle behaviour;
- the timing of a correction between the two screens.

Enemy consistency is a Priority 1 workstream. Do not describe enemy AI as fully host-authoritative or perfectly synchronized.

### 3.4 Vehicles and companions

Vehicle and companion support is feature-specific. Player-driven jeep behaviour, selected passenger/riding cases, vehicle state, D-Dog and other companion experiments have different acceptance levels. Some behaviour is default-enabled, some gated, some lab-only and some still research/design.

Do not generalize a passing test for one vehicle type, mission or area to all vehicles and companions. The detailed source of truth is [vehicles and companions design](../ddt/docs/vehicles-companions-design.md) and [mounts research](../ddt/docs/mounts.md).

## 4. Save, progress and mission flow

Joint Operations uses a separate co-op save copy so normal single-player save data is not the session's working save. The supported save-handoff flow can stage the host's progress for a guest whose co-op save cannot reach the same supported scene, then restart the guest at the title screen.

World-sync design records also describe supported travel, checkpoints and forward-only recovery operations. The exact support remains feature- and scene-specific.

Full story progression is not yet a co-op feature. The campaign roadmap and design remain future work; story missions, the hospital prologue, side ops and cutscenes are not generally supported.

## 5. Runtime components

| Component | Current role | Source / evidence |
|---|---|---|
| Silver launcher | Finds the game, installs and updates the player package, creates/joins sessions and shows connection status | `ddt/native/launcher/`; Silver 1-F release notes |
| Gameplay runtime | Inherited C++ / Lua gameplay, session and synchronization implementation | `ddt/native/`, `ddt/lua/coop/` |
| Steam connection | Online link and relay path for the current two-player session | `ddt/docs/steam-online.md`, `ddt/docs/link-protocol.md` |
| World synchronization | Selected enemy outcomes, alert, clock/weather and other supported world operations | `ddt/docs/world-sync-design.md`, `ddt/docs/world-sync-protocol.md` |
| Player / vehicle presentation | Partner state, movement, actions, vehicles, companions and mounts | `ddt/docs/two-pc-play.md`, `ddt/docs/vehicles-companions-design.md`, `ddt/docs/mounts.md` |
| Earlier Bronze Packline | Historical native C++ movement/session/event prototype and diagnostic tooling | `native/loader/`, `workbench/`; not the current Silver gameplay runtime |
| Website | Static project site, documentation, release information and project records | `Hound-Protocol/joint-operations-web`; no production lobby service |

The exact source commit and build receipt for any future player-runtime release must be recorded. The current repository DDT source snapshot and the published Silver 1-F player runtime must not be assumed to have identical provenance; see [DDT import record](../ddt/IMPORT.md) and [engineering handoff](handoff.md).

## 6. Current limitations and scale boundaries

- Current supported session size: two players.
- Four-, eight- and sixteen-player capacity is not demonstrated.
- Host migration is not implemented.
- The Session Browser is not backed by a production lobby/registry.
- Enemy AI and perception still run locally on each PC.
- Not every enemy, vehicle, companion, mission objective, pickup or world object is synchronized.
- Story missions, hospital prologue, side ops and cutscenes are not generally co-op.
- Linux includes a native launcher package, but real desktop launch and Linux/Proton gameplay acceptance remain outstanding.
- Dedicated-server operation, seamless join/leave, public mod API and voice/radio remain future work.

## 7. Priority 1 engineering direction

The active engineering priorities are release reliability and provenance, launcher finish, runtime HUD/partner feedback, location/web integration, live world-sync and network-resilience acceptance, enemy consistency, vehicles/companions, helicopter passengers, Linux gameplay acceptance and performance/soak testing.

The sequence and acceptance criteria are maintained in [Current status & Priority 1](current-status.md) and [ROADMAP.md](../ROADMAP.md). Do not use the historical Bronze Player2 feasibility gate as the current blocker for the already playable Silver two-player baseline.

## 8. References

- [Current project status and Priority 1 plan](current-status.md)
- [Engineering handoff](handoff.md)
- [Roadmap](../ROADMAP.md)
- [Two-PC play](../ddt/docs/two-pc-play.md)
- [Steam online connection](../ddt/docs/steam-online.md)
- [Link protocol](../ddt/docs/link-protocol.md)
- [World-sync design](../ddt/docs/world-sync-design.md)
- [World-sync protocol](../ddt/docs/world-sync-protocol.md)
- [Campaign roadmap](../ddt/docs/CAMPAIGN-ROADMAP.md)
- [Vehicles and companions](../ddt/docs/vehicles-companions-design.md)
- [Mounts and passenger research](../ddt/docs/mounts.md)
