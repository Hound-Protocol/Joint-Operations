# Handoff: Bronze 1 (ALPHA)

Updated 2026-12-11. This is the current engineering handoff. The detailed sequence and gates are in [the Bronze work order](work-orders/bronze-1a.md); do not infer completion from merged code alone.

## 1. Current state

- **Target:** two players in open free roam. No playable two-player build is proven yet.
- **Current versions:** loader 0.20.0; JO_Workbench 0.29.0. The game build target remains 1.0.15.4.
- **Accepted direction:** native C++ implementation, Packline networking, no JO Lua layer in Bronze (ADR 0027). Version naming is Bronze 1 (ALPHA); letters are hotfixes only (ADR 0028).
- **Packline implemented with host tests:** PLAYER movement/smoothing, HELLO/WELCOME/REFUSE/PING/PONG, host-assigned slots, keep-alive, numbered/acknowledged Events and JOIN/LEAVE roster. The current link is Steam Networking Messages on channel 11.
- **Not proven:** native Player2 creation, lifecycle and isolated remote input; live two-PC movement through Player2; Sockets transport; game-event replication; world-state consistency; 60-minute soak.
- **Historical probes:** old Probe releases and test runs remain evidence. Do not create new Probe releases or rename historical artifacts.

## 2. Merged implementation and remaining acceptance

| Work | Implementation state | Remaining acceptance |
|---|---|---|
| S1 version/tag tooling | source PR #179 and website PR #14 merged | First actual bronze-1 publish run still needs verification; current releases page has no tier release |
| S2 ADR 0025 follow-ups | PR #167 merged | None for the code/doc change |
| S3 Workbench reshape | PR #192 merged; current app is 0.29.0 | Lead confirms the app starts and exposes only the intended Bronze functions |
| S4 Packline | PRs #176, #193 and #194 merged; host-side tests | Live two-PC test and a working remote native Player2 actor |
| S5a route scan | PR #174 merged; read-only and off by default | Collect and review route-scan output from the lead's PC |
| S7 desync | PR #180 merged; partner-snapshot hash check | Extend evidence to game/world events and cross-state comparison |

## 3. First unresolved engineering gate

The route investigation has not established a second live Player2 actor.

- The executable contains the TppPlayer2 type name.
- The two known fixed pointers both resolve to the same live player object.
- The heap scan's 59 references to the player class table are an upper bound, not a count of live Player2 objects.
- Earlier static and one-PC scans do not replace the required current route-scan run and review.

Read [the partner-player research log](../research/partner-player-log.md) and [JO-POC-01](engineering/JO-POC-01/README.md). Do not write to game memory until the route evidence has been reviewed and the lead has explicitly approved the next experiment.

### FOX2 configuration evidence update (2026-12-11)

Two separately supplied single-player/two-player FOX2 pairs now have parser-backed property evidence: both show a single serialized `PlayerGameObject` of type `TppPlayer2`, with `totalCount` and `realizedCount` changing from 1 to 2; the listed player parameters remain unchanged. One pair is the 2,224-byte retail pair documented by the supplied FoxKit report; a second 2,128-byte pair includes FoxKit `.asset` exports. Their hashes, offsets and provenance must remain separate. This confirms configuration values only—not free-roam loading, runtime realization, independent input or player capacity. See [JO-INV-12](../research/fox2-player2-structural-investigation.md#8-evidence-update--2026-12-11-parser-backed-count-confirmation). Existing S5a route-scan and lead-approval gates are unchanged.

## 4. Current next steps

1. **Static work now available:** continue JO-INV-12 with a Ghidra trace of `totalCount` and `realizedCount` through FOX2 deserialization and `Player2InstanceSettings::RegisterSubEntity`. The FoxKit mapping is now confirmed; the fields' engine semantics are not. This static investigation can proceed without a game-memory write.
2. Run the read-only S5a route scan on the lead's PC with the documented flag; return the generated route-scan.log for review. This remains a prerequisite to choosing and testing a runtime route.
3. Use both the Ghidra findings and reviewed route-scan evidence to choose the native Player2 route or documented fallback. Keep all assumptions labelled as such.
4. Obtain the lead's go before the first game-memory write.
5. Prove Player2 creation, lifecycle and independent input before networking it.
6. Continue the Bronze HUD, game events, world-state desync reporting and live two-PC integration only when their work-order gates are satisfied.
7. Run loopback, controlled network impairment and the two-machine 60-minute soak. The lead signs off Bronze completion.

## 5. Release and platform blockers

- The Steam App ID 287700 public-use position is unresolved and remains a release blocker (Lexicon/legal.md, contract C14).
- The legal review for the accepted local game-derived data build has not been obtained; it is required before public release of that feature (ADR 0025, HP-POL-003).
- Steam Networking Sockets is proposed, not implemented. The current test path uses Steam Networking Messages.
- Windows/Proton probe evidence is not the same as playable support.

## 6. Rules

- Read section 2 of the Bronze work order before starting; do not bypass gates.
- New features require the lead's explicit go. Requested documentation changes and bug fixes may proceed directly.
- One branch and one PR per change; squash merge after required checks pass. No force pushes and no direct pushes to main.
- Never commit, upload or share game files, extracted assets, dumps or locally generated game-derived data.
- Never touch Konami online services. No secrets pass through an agent.
- Keep Steam IDs masked, omit IP addresses and personal paths, and retain AI attribution trailers.
- Add notable shipped changes under Unreleased in CHANGELOG.md.
