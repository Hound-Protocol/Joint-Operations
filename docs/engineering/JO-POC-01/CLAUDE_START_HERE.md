# JO-POC-01 — Claude Start Instructions

## Assignment

Implement the first local proof of the Joint Operations two-player open-world prototype for retail MGSV PC 1.0.15.4.

The eventual target is two PCs connected online. **Your current authorisation is limited to local groundwork and the first native Player2 spawn gate. Do not start networking.**

Read these documents before modifying code:

1. [JO-POC-01 engineering plan](README.md)
2. [Technical evidence register](TECHNICAL_EVIDENCE.md)
3. [Test protocol](TEST_PROTOCOL.md)
4. [Risk register](RISK_REGISTER.md)
5. [ADR 0027 — Bronze 1-A scope](../../decisions/0027-bronze-scope-and-native-build.md)
6. [Player2 input and identity research](../../../research/player2-input-and-identity.md)
7. [Packline design](../../packline.md)

## Authorised tasks

Start with:

- **POC-01:** verify the local build, executable version/hash, loader and clean baseline.
- **POC-02:** structurally decode and compare the retail single-player/two-player FOX2 variants.
- **POC-03:** reconstruct and document the native Player2 resource-loading and creation call chain.
- **POC-04:** implement the smallest reversible local activation experiment, but only after the call chain and required preconditions are understood.

POC-04 must target a controlled local test. Do not modify the original game installation irreversibly.

## Not authorised yet

- No networking implementation.
- No Steam session integration.
- No remote-input adapter until identity, pad ownership and update safety have been established.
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

The first objective is simple: **reproducibly create and display Snake plus a second native Player2 actor in retail MGSV open free roam.**
