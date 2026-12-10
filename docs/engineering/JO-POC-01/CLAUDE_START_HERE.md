# JO-POC-01 — Engineering Handoff Instructions

## Assignment

Continue the gated Bronze 1 (ALPHA) proof of a native second Player2 actor in retail MGSV PC 1.0.15.4.

The eventual target is two PCs connected online. **Packline networking slices are already implemented and host-tested. Your next work is evidence-led Player2 creation and independent input; do not assume further authorisation for game-memory writes or extend networking ahead of the Player2 gate.**

Read these documents before modifying code:

1. [JO-POC-01 engineering plan](README.md)
2. [Technical evidence register](TECHNICAL_EVIDENCE.md)
3. [Test protocol](TEST_PROTOCOL.md)
4. [Risk register](RISK_REGISTER.md)
5. [ADR 0027 — Bronze 1 scope](../../decisions/0027-bronze-scope-and-native-build.md)
6. [Player2 input and identity research](../../../research/player2-input-and-identity.md)
7. [Packline design](../../packline.md)

## Current next tasks

1. Run the merged read-only S5a route scan on the lead's PC and return its route-scan.log for review.
2. Reconcile the scan with the existing static evidence and the [partner-player research log](../../../research/partner-player-log.md).
3. Identify the first safe local Player2 creation experiment and document its preconditions, rollback and expected evidence.
4. Obtain the project lead's explicit go before any first game-memory write. The work order's S5 gate applies even if an experiment looks reversible.

POC-01 through POC-03 are evidence and preparation tasks. Do not treat this handoff as permission to begin POC-04.

## Still gated / not proven

- No game-memory write until route-scan evidence is reviewed and the lead gives explicit approval.
- No remote-input adapter until Player2 identity, pad ownership and update safety have been established.
- No claim that current Packline slices prove a playable two-player session.
- No four-player or 16-player allocation.
- No enemy, mission, vehicle or inventory synchronisation.
- No copied or ported DDT/Dynamite code.
- No Lua runtime dependency for this Bronze implementation.
- No commits containing game binaries, extracted proprietary assets or game-derived build outputs.

## Required first submission

Submit:

1. Environment/baseline report.
2. Structural FOX2 comparison with field mapping and confidence labels.
3. Native Player2 creation/resource-loading call-chain report.
4. Minimal activation experiment and source diff, if safe to implement.
5. Logs and reproducible test steps.
6. Explicit PASS / FAIL / BLOCKED / INCONCLUSIVE result.
7. Next safe experiment.

Use a dedicated branch:

```
poc/jo-poc-01-open-world-two-player
```

Do not commit directly to `main`. Submit reviewable commits and a pull request. Keep generated game-derived files outside the repository and verify the final diff before submission.

## Stop conditions

Stop and report if:
- The target executable does not match the pinned build.
- Resource field meanings cannot be established.
- A required creation precondition is unknown.
- The experiment risks corrupting the installation or save.
- Snake's normal gameplay regresses.
- A proposed hook relies on an unverified address/signature.
- Player2 creation fails reproducibly.

Do not hide failure, invent a workaround or proceed to the next gate without approval.

## Reporting

Use the exact task report in [TEST_PROTOCOL.md](TEST_PROTOCOL.md). Label every statement CONFIRMED, OBSERVED, INFERRED, UNKNOWN, FAILED or BLOCKED as appropriate.

The first objective remains: **reproducibly create and display Snake plus a second native Player2 actor in retail MGSV open free roam.**
