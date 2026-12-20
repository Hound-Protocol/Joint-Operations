# Current project status and Priority 1 delivery plan

**Status date:** 20 December 2026  
**Current release line:** Silver 1 (BETA)  
**Latest published beta:** Silver 1-H, published 19 December 2026 (pre-release/nightly)  
**Game target:** Metal Gear Solid V: The Phantom Pain, PC build 1.0.15.4  
**Scope of this document:** current playable baseline, evidence boundaries and the next delivery priorities.

This document is the current player-facing and engineering status summary. The detailed implementation records remain in the DDT-derived technical documents and dated test reports linked below. A feature being present in source or passing a hidden two-copy test is not, by itself, proof that every part of it is fully accepted in a live two-PC session.

## 1. Executive status

**Joint Operations provides a fully playable two-player online co-op experience within its current supported scope:** Mother Base, Afghanistan free roam and Africa free roam. This is a complete playable co-op experience in those supported areas, not a claim that the entire MGSV campaign is co-op. The repository records a real two-PC Steam test on 15 December 2026 confirming partner movement, event delivery and selected shared-world synchronization.

This is an active beta, not a claim that every MGSV activity or every platform is supported. The immediate engineering objective is to make the supported two-player experience dependable, consistently packaged and well validated, then expand campaign, vehicle, companion, platform and larger-session coverage.

The latest published beta is **Silver 1-H (BETA)**, published on 19 December 2026 as a pre-release/nightly and replacing 1-G. Its GitHub release includes Windows and native Linux packages. Publication does not mean every change in the release is gameplay-accepted: the 1-H notes explicitly identify several behaviours that had not been run in-game. The Linux launcher has passed automated and hidden-window checks, but a real desktop installation and Linux/Proton gameplay acceptance have not yet been recorded. Do not describe Linux gameplay as supported until that test is complete.

## 2. Playable baseline

| Area | Current status | Scope and evidence boundary |
|---|---|---|
| Session size | **Two players** | Host and one guest. Three-or-more-player capacity is not demonstrated. |
| Online connection | **Available** | Steam Networking Messages / Steam relay path; no manual port forwarding is required. Both players must use the same compatible release. |
| Play areas | **Available** | Mother Base (30050), Afghanistan free roam (30010) and Africa free roam (30020). |
| Player representation | **Available** | Partner body, equipment and movement/action presentation; on-foot movement, stance changes, aiming, reloading and supported traversal are part of the inherited playable baseline. |
| Player cooperation | **Available / feature-specific validation** | Downed-player recovery, revive, sleep and carry flows are implemented in the inherited baseline. Continue to retain feature-level test evidence. |
| Shared world | **Substantial, with explicit gates** | W0-W2 core outcome/alert/environment synchronization exists. W3 supported-scene travel and W4 checkpoint/continue/death recovery are implemented behind the negotiated level-3 gate but need a complete real two-PC acceptance matrix. Supply, Fulton and vehicle modules have narrower, feature-specific evidence. W5 story-mission flow and W6 soldier-transform telemetry/correction remain design work. |
| Vehicles and mounts | **Partial** | Jeep driving and passenger behaviour, D-Horse ride presentation and other vehicle/companion work exist at different evidence levels. Do not generalize one tested vehicle/area to every vehicle or region. |
| Story campaign | **Not co-op complete** | Hospital prologue, story missions, side ops and cutscenes are not generally playable as co-op. |
| Larger sessions | **Not demonstrated** | Four, eight and sixteen players remain future scale work. |

### What testers can check

This list is taken from the sync list in the upstream DDT README (v0.15.4) and has **not** been re-verified against the Joint Operations 0.15.5 source. Evidence level for every line: **INFERRED**. Many items were tested only with two game copies on one PC, not by two people. Re-check each line before you rely on it, and record the build and the result.

| Area | Listed as working | Listed as partial or missing |
|---|---|---|
| Player | body, gear, weapons; walk, run, crouch, crawl, aim, reload, throw; ladders, ledges, cardboard box, item pickups; revive, wake, carry; one-press CQC knockdown; binoculars pose | aim starts late on the partner's screen; punch not drawn on the victim's screen; a custom character may look like Snake |
| World | time, weather, alerts; enemy kills, sleeps, Fultons; Mother Base staff; guard positions (the nearer player decides); supply drops (AMMO, FULTON); Afghanistan patrol trucks | guards run their own AI; drift when far from the partner; WEAPONS and ITEMS drops shown only to the orderer; animals and prisoners not synced |
| Vehicles | parked vehicles (position and body damage from the host); jeep seats and steering pose; D-Horse rider in the saddle | destruction beyond about 300 m; wheel damage and fire; Africa and Mother Base patrol trucks; truck bed, armoured vehicles, tanks; sortie vehicles; D-Horse steering and damage |
| Buddies | none | D-Dog, Quiet, D-Walker and its rider |
| Progress | host travel, checkpoints, game over with continue; arrival by helicopter route; host save copied to the joiner | late join: no gun or muzzle flash until the next loading screen |
| Not supported | | story missions, prologue, side ops, cutscenes; more than two players |

Open jobs for these gaps remain tracked in the [Joint Operations issue tracker](https://github.com/Hound-Protocol/Joint-Operations/issues).

### What the synchronization model currently means

The two game copies still run their own local game simulation. The network layer shares selected facts and events, with host commitment for key shared outcomes, rather than replacing MGSV with one centralized simulation. Each local game continues to run its own enemy perception and AI. Selected enemy life outcomes, alert escalations, clock, weather and other supported world facts are synchronized; positions and behaviour may still diverge.

That distinction matters: **world synchronization has advanced substantially, but it is not equivalent to identical AI decisions, animation, physics or every world object on both PCs.** The detailed design documents explicitly record the boundaries and the remaining enemy, vehicle and mission-flow work.

## 3. Release and platform position

### Silver 1-H (BETA)

Silver 1-H is the latest published beta, published on 19 December 2026 as a pre-release/nightly replacing 1-G. Its release contains Windows and native Linux packages plus source. The release notes describe the updated partner nametag, lost-link handling, candidate CQC animations and diagnostic logging. They also say that the nametag, lost-link and punch changes had **not** been run in-game before publication; MultiHUD and chat from 1-G were also still awaiting two-PC results. Treat those items as published candidates, not accepted gameplay behaviour.

The Windows package remains the current gameplay validation path. The Linux launcher is native and has automated/hidden-window checks, but a real desktop installation and Linux/Proton gameplay acceptance remain outstanding. A native launcher does **not** establish that the in-game multiplayer runtime works under Proton.

### Build and test evidence

- The roadmap records a real two-PC Steam test on 15 December confirming partner movement, event delivery and selected shared-world synchronization.
- The DDT import/build record documents a successful Windows build and records known test-suite failures from the initial import run.
- **The 0.15.5 candidate is not accepted.** The 19 December two-PC run of `0.15.5+20d61a4` recorded no equipment-writer dispatch/write on either PC, refusal reasons that followed the PC after the host/guest roles were swapped, and no partner weapon in the sampled video. Afghanistan (30010) and Africa (30020) failed the candidate checks; Mother Base (30050) was **not run**. See the [candidate run record](../research/test-runs/2026-12-19-p1-11-candidate-run.md) and [PR #437](https://github.com/Hound-Protocol/Joint-Operations/pull/437). Do not treat the later 1-H publication as acceptance of the candidate or infer a result for 30050.
- The release-gate correction in the current changelog moves tests that require locally extracted retail game scripts to local-only checks. Those checks still need to be run by an equipped developer; a clean CI runner cannot supply the private game inputs.
- PR #355 enabled the truck front-right cab passenger seat by default; PR #356 corrected the stale Play-default CTest assertion. PR #356's Windows DDT fast-suite run passed on 17 December. The post-merge main DDT run for `9cb195c7` was still in progress when this status snapshot was prepared. PR #358 subsequently merged the main-health monitor and maintenance-record updates (`a7360ec6`); the merge commit's `Checks` workflow completed successfully. The retrieved push-run record did not show a DDT test run for that docs/workflow-only merge, so this status does **not** claim a new main DDT pass.

References: [Silver 1-H release](https://github.com/Hound-Protocol/Joint-Operations/releases/tag/silver-1h), [Silver 1-H release notes](../.github/release-notes/silver-1h.md), [DDT import/build record](../ddt/IMPORT.md), [release/test changelog](../CHANGELOG.md), [test runs](../research/test-runs/).

## 4. Priority 1 — delivery plan

Priority 1 is the work required to make the existing two-player experience a dependable, maintainable Joint Operations beta. It does not mean reopening the old Bronze Player2 feasibility gate; that gate is historical. Work should be tracked as separate reviewable changes with a clear acceptance report.

| ID | Workstream | Current state | Required outcome / acceptance |
|---|---|---|---|
| P1-01 | **Release reliability and tester acceptance** | In progress | Re-run the current Windows package on clean installations and two separate PCs. Verify host/join, saves, startup/shutdown, update, uninstall/rollback and log collection. Preserve hashes and build provenance. Ensure every test is either run in CI or clearly assigned as a local-only gate. |
| P1-02 | **JO launcher identity and install/update finish** | In progress | Finish the remaining DDT-named executable/file/internal-message surfaces where safe; verify that update discovery, asset names, source zip and package naming all agree for Windows and Linux. Do not break existing installs or the updater. |
| P1-03 | **JO runtime HUD and partner feedback** | Design/simulator exists; runtime integration remains | Move the approved Silver HUD/MultiHUD elements from simulator into the actual runtime incrementally. Verify status, partner identity/location, connection state, loss/desync notices and recovery messages in a two-PC session. A simulator screenshot is not runtime acceptance. |
| P1-04 | **Location tracking and website/browser data integration** | Not fully integrated | Connect approved runtime location/session data to the website-facing API and the relevant UI only after the actual runtime data contract is fixed. Confirm privacy, stale-data handling, reconnect and session identity. The Session Browser is not a live lobby service yet. |
| P1-05 | **W3/W4 world-sync live acceptance and recovery** | W3/W4 implemented behind level 3; full two-PC acceptance remains open | Verify supported-scene travel (W3), save handoff, checkpoint/continue alignment, shared death/game-over and recovery (W4) on two separate PCs. Exercise normal and impaired links. Record both screens and logs; verify epoch/resync, refusal and safe recovery behaviour. Do not equate older one-PC/two-process or fixture evidence with current two-PC acceptance. |
| P1-06 | **Enemy AI and perception consistency** | Partial by design | Keep local AI/perception limitations explicit. Improve only the cases where both screens must agree: attribution, shared outcomes, alert escalation, nearby/far guard position correction and reinforcement handling. Acceptance must cover calm, caution and alert states, both player roles, distance, streaming boundaries and bad-network conditions. Do not claim a unified enemy brain until one is implemented and proven. |
| P1-07 | **Vehicles and companions** | Partial; several branches/features have narrower evidence | Separate player-driven vehicle replication from AI-driven vehicles, vehicle damage/destruction, sortie vehicles, companion ownership, D-Dog, Quiet, D-Walker and D-Horse. For each, record whether it is enabled by default, lab-only, hidden-worker-tested or genuinely accepted in a two-PC play session. Close known seat, damage, ownership and recovery gaps before broadening support. |
| P1-08 | **Support-helicopter passenger work (E22/M12)** | Research/implementation sequence not complete | E22-A: inventory relevant animation archives, states and entry/exit transitions. E22-B: census real helicopter passenger slots, seat anchors and local attachment behaviour. E22-C: prove a remote Player2 passenger pose locally using a reversible DirectMotion test. E22-D: integrate the proven seat state over the network and run two-PC tests. E22-E: investigate additional passengers only after the two-player case passes. No helicopter passenger feature should be advertised as playable before these gates pass. |
| P1-09 | **Windows/Linux platform matrix** | Windows is the current playable validation path; Linux launcher is early | Complete a real Bazzite/Proton install, launch, host/join and sustained session test, with logs from both PCs. Record distro, Steam runtime, Proton version, GPU/driver and exact package. Fix or document loader, Steam API and focus/input differences. |
| P1-10 | **Network resilience and sustained-session quality** | Partial / not fully accepted | Run controlled delay, jitter and packet-loss profiles, short disconnect/reconnect cases and a sustained two-PC session. Measure latency, drift, recovery time, CPU, memory and log loss. Establish release thresholds rather than relying on a successful connection alone. |
| P1-11 | **Weapon readiness and equipment-writer acceptance** | The 19 December two-PC run of `0.15.5+20d61a4` was **NOT ACCEPTED**: no writer dispatch/write on either PC; refusal reasons followed the PC after roles were swapped; no partner weapon was seen in the sampled video. Missions 30010 and 30020 failed. Mission 30050 was not run. | Keep the 0.15.5 candidate out of the accepted player baseline until the PC-specific refusal is explained and corrected, the writer is proven to dispatch/write, and the required two-PC checks pass. Run the separate 30050 fallback case; its result must not be inferred from 30010/30020. Repeat partner weapon visibility, aim, fire, reload and damage in both directions, and record exact build identity. See the 19 December run record and PR #437. |
| P1-12 | **W5 mission-flow and W6 transform synchronization** | Design only; not a current player feature | Turn W5 into a mission allow-list and a staged implementation plan for sequence, objectives, mission progress and completion. Turn W6 into a separate design for soldier-transform telemetry and bounded correction, including rates, distance tiers, streaming and refusal safety. Only move either into a player feature after implementation, host/guest evidence and mission-specific two-PC acceptance. |

### Recommended execution order

1. **P1-01 and P1-02:** protect the playable baseline and make the package/update path dependable.
2. **P1-03 and P1-04:** finish the Joint Operations identity, feedback and location/session integration without confusing simulators with runtime functionality.
3. **P1-05 and P1-10:** validate the world-sync baseline and resilience across real two-PC sessions.
4. **P1-06 and P1-07:** close the highest-impact enemy, vehicle and companion divergence issues.
5. **P1-08:** advance helicopter passengers through evidence gates; do not jump directly from static research to network integration.
6. **P1-09:** complete platform acceptance and publish an honest compatibility statement.
7. **P1-11:** keep the new weapon-readiness candidate gated until the 30050 and 30010 acceptance cases pass.
8. **P1-12:** plan W5/W6 only after W3/W4 behaviour and recovery are measured on two PCs.

## 5. Explicit known limitations

The following must remain visible in project-facing documentation until the relevant acceptance tests pass:

- Story missions, hospital prologue, side ops and cutscenes are not generally supported as co-op.
- Enemy AI and perception still run locally on each PC. Synchronizing outcomes and selected positions does not make the two AI simulations identical.
- Some vehicle, damage, reinforcement and companion behaviours are area-specific, feature-gated or backed only by lab/hidden-worker evidence.
- Support-helicopter passenger seating, passenger shooting, complete D-Walker/D-Horse multiplayer behaviour and larger vehicle capacity are not established release features.
- Linux has a native launcher package, but real desktop installation and Linux/Proton gameplay are not yet accepted.
- Four-, eight- and sixteen-player sessions, host migration, a production lobby/session registry, dedicated servers, voice/radio, and a public mod API are future work.

## 6. Future phases — not Priority 1

After the two-player experience is reliable:
- expand and measure session capacity (4, then 8, then 16; no capacity is promised before acceptance);
- complete campaign and mission adapters, objectives, cutscenes and progression;
- implement seamless join/leave, reconnect and eventual host migration;
- evaluate a production lobby, dedicated-server architecture, voice/radio and a supported mod API;
- profile bandwidth, CPU, memory and interest management at larger player counts.

## 7. Engineering evidence and source documents

- [Current roadmap](../ROADMAP.md)
- [DDT-derived player-facing capability and limits](../ddt/README.md)
- [Two-PC play and connection flow](../ddt/docs/two-pc-play.md)
- [World-sync design](../ddt/docs/world-sync-design.md)
- [World-sync protocol and implementation](../ddt/docs/world-sync-protocol.md)
- [Campaign roadmap](../ddt/docs/CAMPAIGN-ROADMAP.md)
- [Vehicle and companion design](../ddt/docs/vehicles-companions-design.md)
- [Mount and passenger research](../ddt/docs/mounts.md)
- [DDT source import and build record](../ddt/IMPORT.md)
- [Release and test history](../CHANGELOG.md)
- [Weapon-readiness tester gate](../.github/workflows/ddt-tester-prerelease.yml)
- [Equipment-writer and weapon-readiness evidence](../ddt/docs/native-puppet.md)
- [Gameplay feature-status register](../ddt/docs/feature-status-register.md)
- [Gameplay log interpretation guide](../ddt/docs/log-interpretation.md)

## 7.1 Upstream maintenance and provenance check (16 December 2026)

The upstream DDT repository is still public and is not archived, but its own README says it is no longer maintained and points readers to Joint Operations. At the time of this check, the upstream repository had zero open issues; its latest published gameplay release was **v0.15.4** (6 November 2026). The 13 December README-maintenance commit was followed by the 15 December commit adding the GPL-3.0 licence file; no newer gameplay release was present.

This confirms the maintenance handover context without implying that upstream's repository has been deleted or formally archived. JO retains the source/licence and build provenance in [DDT import record](../ddt/IMPORT.md), [credits](../CREDITS.md) and [third-party notices](../THIRD_PARTY_NOTICES.md).

## 8. Status discipline

Use the evidence ladder below consistently. A status must name the strongest evidence actually available for that feature; evidence for one sub-path does not automatically validate adjacent paths.

1. **Designed / researched** — specification, reverse-engineering notes or implementation plan only.
2. **Implemented** — code exists; no qualifying test result is asserted by this label alone.
3. **Automated-tested** — unit, fixture, CTest or CI coverage passed. Name the exact suite and commit/run where practical.
4. **Lab-tested** — controlled local test, hidden worker or two game copies on one machine. State the setup; this is not real two-PC acceptance.
5. **Two-PC tested** — both players used separate PCs in the same live session; state the date, build, roles, area and observed scenario.
6. **Release-accepted** — the exact released package passed the required player-facing acceptance. A source branch or later development build does not inherit this label.

Use **Partial** or **Not implemented** as feature-completeness qualifiers alongside the evidence level. For example, `Implemented · lab-tested · partial` is more informative than a single green status. `Two-PC tested` must not be used as a synonym for complete: it applies only to the scenario actually exercised.

Never promote an item to a higher evidence level solely because a branch exists, a test fixture passes, a simulator looks correct, or a feature worked in a hidden worker. The [feature-status register](../ddt/docs/feature-status-register.md) applies this ladder to the major gameplay systems.
