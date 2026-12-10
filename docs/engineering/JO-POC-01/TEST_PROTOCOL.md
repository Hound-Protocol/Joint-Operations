# JO-POC-01 — Test Protocol

## 1. Test environment record

Every test report must record:

- Task ID and test case.
- MGSV executable version and SHA-256.
- OS, hardware and graphics configuration.
- Loader and plugin versions.
- Free-roam mission/map and starting conditions.
- Mod set and any known conflicts.
- Branch and commit under test.
- Save backup/restore procedure.
- Log paths and timestamps.

Do not include proprietary game binaries, extracted assets or generated game-derived resources in repository artifacts.

## 2. Gate 0 — Baseline

1. Start from the documented clean installation state.
2. Launch the pinned retail game build.
3. Enter the selected open-free-roam environment.
4. Confirm ordinary Snake movement, camera and gameplay.
5. Capture baseline frame-time and memory readings.
6. Close the game normally.
7. Verify that rollback restores the same baseline.

**PASS:** repeatable clean launch and documented recovery.  
**FAIL:** baseline itself is unstable or cannot be restored.  
**BLOCKED:** required build/loader/version information is missing.

## 3. Gate 1 — Player2 creation

1. Structurally compare retail single-player and two-player FOX2 resources.
2. Document each differing property; do not guess field meanings.
3. Trace actual free-roam resource selection and native creation calls.
4. Implement the smallest reversible activation experiment.
5. Launch free roam and capture creation logs.
6. Verify Player2 instance 1 validity using a verified native query.
7. Confirm ordinary Snake remains functional.
8. Repeat across five clean launches.

**PASS:** valid Player2 instance in free roam across five launches, no Snake regression, and diagnostic evidence retained.

**FAIL:** crash, invalid instance, resource error or reproducible regression.

**BLOCKED:** a required property, call precondition or resource dependency remains unknown.

## 4. Gate 2 — Visible actor and lifecycle

Test:
- Model and parts load.
- Character is visible.
- Animation updates.
- Positioning/warp works.
- Snake camera remains usable.
- Basic collision does not destabilise either actor.
- Actor can be removed and recreated.
- Repeated cycles do not create duplicates or resource leaks.

Record a screenshot or video for each successful state, plus logs. Do not treat a screenshot alone as proof of actor validity or lifecycle correctness.

**PASS:** both actors coexist and Player2 can be safely removed/recreated.

## 5. Gate 3 — Input isolation

Begin with a synthetic test input source, not a network connection.

Test each input independently:
- Neutral.
- Forward/backward.
- Left/right.
- Walk/run.
- Crouch.
- Aim.
- Action button.

For every test, record:
- Intended target actor and instance index.
- Input sample before adapter.
- Input delivered to Player2.
- Player2 movement/action result.
- Local Snake input and result.
- Adapter state before and after update.
- Thread/update context.
- Errors and recovery.

**PASS:** Player2 responds only to the synthetic input, Snake remains independently controlled, and adapter state is restored on all exit/error paths.

**FAIL:** input leaks into Snake, target identity is ambiguous, or update ownership is unsafe.

Do not proceed to remote input or networking if this gate fails.

## 6. Gate 4 — Two-PC connection

Use two separate PCs and separate game processes.

Minimum tests:
1. Host starts session.
2. Client joins.
3. Version mismatch is rejected cleanly.
4. Each side receives a stable participant slot.
5. PING/PONG reports round-trip time.
6. Both sides exchange movement snapshots.
7. Remote data drives the native Player2 actor.
8. Local Snake input remains unaffected.
9. JOIN/LEAVE state is consistent.
10. Client disconnect retires the remote actor safely.

Record packet sequence, timestamps, participant identity, delivery result and Player2 update result. Do not log secrets or expose full platform identifiers.

**PASS:** both PCs see the other participant and remote movement drives a native Player2 actor.

## 7. Gate 5 — Movement quality

Test normal network conditions first, then controlled latency, jitter and packet loss where safe.

Measure:
- Snapshot rate.
- RTT, jitter and loss.
- Interpolation delay.
- Position divergence.
- Correction frequency and magnitude.
- Frame-time impact.
- Input-to-visible-response delay.

Test walking, running, crouching and aiming where verified. Record unsupported actions as unsupported.

**PASS:** movement remains usable, short packet gaps recover, and large divergence is corrected without persistent oscillation.

## 8. Gate 6 — Reliability

Run a 60-minute two-PC open-free-roam session.

Include:
- Players close together.
- Players separating and rejoining.
- Repeated movement and supported basic actions.
- Disconnect and reconnect.
- Session shutdown and restart.
- Area loading/transition where supported.

Capture crashes, exceptions, desynchronisation, memory, frame time, network throughput and recovery.

**PASS:** 60 minutes without unexplained crashes or desynchronisation, with both participants able to see and move their characters.

## 9. Standard task report

```
JO-POC-01 TASK REPORT

Task ID:
Test case:
Game build:
Executable SHA-256:
OS / hardware:
Loader / plugin:
Map / mission:
Branch / commit:

OBJECTIVE
CHANGES
PROCEDURE
EVIDENCE (log paths, screenshots, traces)
RESULT: PASS / FAIL / BLOCKED / INCONCLUSIVE
REGRESSIONS
KNOWN LIMITATIONS
NEXT SAFE TASK
REVIEWER
```

## 10. Evidence discipline

- **CONFIRMED:** directly verified in the pinned build.
- **OBSERVED:** captured runtime result not yet independently reproduced.
- **INFERRED:** supported interpretation.
- **UNKNOWN:** unresolved.
- **FAILED:** attempted and did not pass.
- **BLOCKED:** unsafe to proceed due to unresolved prerequisite.

Every gate requires a written result. A failed gate is useful evidence; do not conceal it or silently bypass it.
