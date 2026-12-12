# JO-POC-01 — Risk Register

| ID | Risk | Severity | Evidence status | Mitigation / exit condition |
|---|---|---|---|---|
| R01 | Two-player FOX2 resource is not selected in free roam | Critical | Unknown | Trace actual runtime resource selection before changing package data |
| R02 | Native Player2 creation requires context unavailable in free roam | Critical | Unknown | Reconstruct creation preconditions and test the smallest reversible activation |
| R03 | FOX2 differing bytes are misidentified | High | Unknown | Structurally decode both variants; do not guess count fields |
| R04 | PlayerInfo local identity is shared process-wide | Critical | Hypothesis | Trace setter storage and all consumers before input adapter work |
| R05 | Player2 pad interface cannot be independently fed | Critical | Unknown | Trace interface ownership and lower-level device selection; synthetic adapter only after proof |
| R06 | Input injection interferes with Snake | Critical | Unknown | Isolate target and prove no cross-contamination before networking |
| R07 | Player2 update runs on conflicting worker jobs | Critical | Unknown | Identify safe update window, ownership and synchronization |
| R08 | Player2 camera registration changes local camera | High | Unknown | Instrument camera selector and test local camera continuity |
| R09 | Required model/parts/motion packages fail to load | High | Unknown | Trace resource dependencies and validate local build output |
| R10 | Actor lifecycle breaks during area loading | High | Unknown | Test transitions before declaring free-roam support |
| R11 | Packline draft differs from implemented transport APIs | High | Draft design | Validate current transport decision and available APIs before integration |
| R12 | Two-player actor path is not suitable for network-driven control | Critical | Unknown | Prove synthetic input adapter before connecting peers |
| R13 | Performance cost makes free roam unstable | Medium | Unmeasured | Capture baseline and per-stage frame-time/memory measurements |
| R14 | Proprietary game data is accidentally committed | High | Preventable | Ignore generated paths; inspect PR diff and run repository checks |
| R15 | Third-party code is copied without compatible provenance | High | Preventable | Follow clean-room policy; document references, do not port code |

## Risk handling rules

1. Critical risks block dependent work.
2. A workaround is not accepted unless its safety and scope are documented.
3. Any changed risk status must cite a task report or evidence artifact.
4. Do not downgrade severity merely because a test has not yet reproduced the failure.
5. If a gate fails, return the evidence and propose the next smallest experiment.
