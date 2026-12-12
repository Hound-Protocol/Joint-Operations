# Live run record: <date> <short name>
Template (method from the DDT two-PC record, own wording). Copy to `research/test-runs/<date>-<name>.md`, fill in, delete the notes in italics. No IP addresses, no full Steam IDs (mask as `7656...1234`), no home folders or user names, no crash dumps, no game content.

## 1. Setup
| Item | Value |
|---|---|
| Date and time (Lisbon) | |
| Build | Loader version, Workbench version, exe hash matched (yes/no) |
| OS | Windows / Linux with Proton version |
| Steps on (from `jo_steps.h`) | e.g. `obs_hash` only |
| Rung (ladder E0 to E6) | |
| Who went ahead (the "go") | |

## 2. Status table
| Check | Result | Proof level |
|---|---|---|
| Hook placed (name) | placed / not placed + reason | log line |
| Scene reached | | log line |
| ... | | |

Proof levels: **log** (a line in the run's own log), **observed** (the lead saw it on screen), **inferred** (reasoned, not seen), **unknown**.

## 3. What worked
*One short line each, with the log line number.*

## 4. What did not work
*One block per problem: what happened, evidence (line numbers), likely cause (to verify), what we do next. Never state a cause as fact without a test.*

## 5. Not tested
*Say plainly what did not run. Host tests do not count as live proof.*

## 6. Decision
*Next rung, or stop. A way back is named for the next rung.*
