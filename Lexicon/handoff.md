# Handoff: Silver 1 (BETA)

**Updated:** 20 December 2026  
**Latest published beta:** Silver 1-H (BETA, pre-release/nightly; published 19 December 2026)  
**Game target:** MGSV PC build 1.0.15.4  
**Current playable scope:** two players, Mother Base, Afghanistan free roam and Africa free roam.

This is the current engineering handoff. The authoritative capability matrix and ordered work list are in [Current status & Priority 1](current-status.md). The [Roadmap](../ROADMAP.md) is the phase-level plan. Bronze 1 and its work order are historical.

## 1. Current state

- **Playable baseline:** the project has playable two-player online co-op. A real two-PC Steam test recorded on 15 December 2026 confirmed partner movement, event delivery and selected world-state synchronization.
- **Latest beta:** Silver 1-H, published 19 December 2026 as a pre-release/nightly replacing 1-G. The release assets include Windows and native Linux packages plus source. Read its release notes for the exact changes and untested items.
- **Platform boundary:** Windows is the current gameplay validation path. Linux launcher automated/hidden-window tests have passed, but a real desktop installation and Linux/Proton gameplay acceptance remain outstanding.
- **Candidate gate:** the 19 December two-PC run of `0.15.5+20d61a4` was **NOT ACCEPTED**. No equipment-writer dispatch/write occurred on either PC; refusal reasons followed the PC after roles were swapped; no partner weapon was visible in the sampled video. Missions 30010 and 30020 failed; Mother Base 30050 was not run. See [the run record](../research/test-runs/2026-12-19-p1-11-candidate-run.md) and [PR #437](https://github.com/Hound-Protocol/Joint-Operations/pull/437). This candidate result does not establish a 30050 result and must not be rewritten as accepted runtime behaviour.
- **Session boundary:** one host and one guest. Larger session capacity is not demonstrated.
- **Gameplay boundary:** Mother Base and Afghanistan/Africa free roam are supported. The hospital prologue, story missions, side ops and cutscenes are not generally co-op yet.
- **Synchronization boundary:** selected player state/events and world facts are shared. Each PC still runs local enemy AI/perception; identical AI, animation and physics are not promised.

## 2. Published package versus repository source

Keep the source and binary provenance explicit:

- Silver 1-A was published as Taylor's exact DDT 0.15.4 build, unchanged.
- Silver 1-B through Silver 1-F release notes describe launcher/platform changes; they state that the game loader remained unchanged through the 1-F line.
- Silver 1-G and 1-H are later published pre-releases. Silver 1-H is the latest published beta as of 20 December 2026; its publication must not be treated as acceptance of every behaviour it describes.
- The current repository snapshot under the DDT source tree reports version **0.15.5** in CMake. The two-PC candidate run for `0.15.5+20d61a4` on 19 December was **not accepted**. Do not infer from the CMake version, a tag or a pre-release package that the candidate passed its acceptance gate.
- Before a future accepted player-runtime update, record the exact source commit, build flags, test receipt, binary hashes and package contents. Do not infer binary provenance from the branch's current CMake version.

References: [Silver 1-A release notes](../.github/release-notes/silver-1a.md), [Silver 1-H release](https://github.com/Hound-Protocol/Joint-Operations/releases/tag/silver-1h), [Silver 1-H release notes](../.github/release-notes/silver-1h.md), [Silver 1-F release notes](../.github/release-notes/silver-1f.md) (historical), [DDT import record](../ddt/IMPORT.md), [current changelog](../CHANGELOG.md).

## 3. Runtime and repository map

| Path | Role |
|---|---|
| DDT source tree | Current Silver player runtime, launcher, tests and inherited gameplay/world-sync engineering records. Read the import record before changing it. Preserve upstream notices and the clean-room / hard-rule requirements. |
| DDT native launcher | Silver launcher source. Windows and native Linux packaging paths are documented in the Silver release notes and changelog. |
| DDT Lua/native gameplay | Current inherited gameplay and synchronization implementation. Confirm exact build provenance before treating a source change as included in a player release. |
| native/loader | Earlier Bronze Packline/diagnostic loader. Historical reference; it is not the Silver player runtime. |
| workbench | Earlier Rust JO_Workbench used for Bronze/probe workflows. Historical tooling; it is not the Silver player launcher. |
| Lexicon/current-status.md | Current feature matrix, evidence boundary, P1 workstreams and acceptance criteria. |
| research/test-runs | Dated test evidence. A one-PC/two-copy run or fixture is not a substitute for a real two-PC run. |

## 4. Priority 1 execution order

1. **Release reliability and tester acceptance:** current Windows clean install, host/join, saves, startup/shutdown, updater, rollback and two-PC acceptance; preserve source/binary hashes and make local-only test gates explicit.
2. **Launcher and package finish:** complete remaining JO naming surfaces, update-asset and source-zip consistency, and Windows/Linux package validation without breaking existing installs.
3. **Runtime HUD and partner feedback:** move the approved Silver/MultiHUD design from simulator into runtime incrementally; verify partner, connection, desync and recovery status in game.
4. **Location / website integration:** establish the runtime data contract, then connect location/session data to the website. The Session Browser is not a production lobby service yet.
5. **World-sync acceptance and network resilience:** two-PC matrix for outcomes, alert/CP, clock/weather, travel, save handoff, checkpoints, death/game-over, supply/Fulton, vehicles and impaired-link recovery.
6. **Enemy consistency:** improve attribution, outcomes, alert escalation, nearby/far guard corrections and reinforcement handling. Do not claim a unified enemy brain; each copy still runs local AI/perception.
7. **Vehicles and companions:** validate player-driven and AI-driven vehicles, damage/destruction, sortie vehicles, D-Dog, Quiet, D-Walker and D-Horse separately.
8. **Support helicopter passengers (E22/M12):** E22-A asset/state inventory; E22-B live seat/anchor census; E22-C local DirectMotion proof; E22-D two-PC network integration; E22-E additional passenger research only after the two-player case passes.
9. **Linux gameplay acceptance:** real desktop Bazzite/Proton install, launch, host/join and sustained two-PC session.
10. **Soak/performance:** controlled loss, delay and jitter; reconnect cases; session-duration, CPU, memory, bandwidth and drift measurements.

## 5. Evidence and release discipline

Use the following labels in code reviews, reports and documentation:

- **Playable / accepted:** available in the current player build and covered by the stated live acceptance.
- **Implemented:** code exists, but live player acceptance may be incomplete.
- **Lab / hidden-worker tested:** tested in controlled tooling or with two game copies on one PC.
- **Designed / researched:** documented, not implemented as a player feature.
- **Not started:** no implementation or qualifying evidence.

The initial DDT import test record reports 274 of 287 tests passed, with 13 failures documented in the import record. The release gate was subsequently changed so tests requiring locally extracted retail scripts are explicitly local-only; they still need to be run by an equipped developer. A green short repository check does not imply the full DDT test suite or all gameplay scenarios passed.

For any player-runtime change, attach:
- exact source commit and release tag;
- compiler, flags and build receipt;
- SHA-256 for the loader, launcher and published packages;
- relevant host-side tests and their outputs;
- two-PC evidence from both sides for gameplay changes;
- explicit list of scenarios not run and known limitations.

## 6. Hard rules

- No game files, extracted archives, memory dumps, retail scripts, user saves or private test artifacts in public commits/releases.
- No access to Konami online services, MGO, FOB or anti-cheat.
- Local game-derived runtime data remains on the player's PC.
- Keep upstream licence notices and third-party credits intact.
- Do not enable experimental or research-only flags in a player release without a separate review and explicit approval.
- Do not mark a feature complete because a source branch, simulator or hidden-worker test exists.
- Follow CLAUDE.md, the clean-room/IP policy and the relevant decision records.
