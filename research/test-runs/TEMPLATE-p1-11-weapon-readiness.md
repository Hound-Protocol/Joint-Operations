# P1-11 acceptance record: weapon readiness and equipment writer (0.15.5 candidate)

Template for issue #387. Copy to `research/test-runs/<date>-p1-11-<name>.md`, fill it in, and delete the notes in italics. It follows the method of [TEMPLATE-live-run.md](TEMPLATE-live-run.md).

**Rules for this record**
- Label every claim **CONFIRMED / OBSERVED / INFERRED / UNKNOWN**. Say plainly what did not run. Never present a guess as a result.
- No IP addresses, no full Steam IDs (mask as `7656...1234`), no home folders or user names, no crash dumps, no game files or content.
- No offsets, addresses or field layouts in this public record. Name the **reason code** a log gives, not the memory values behind it. Raw snapshots stay on the PC or go to the private lab repository ([ADR 0038](../../Lexicon/decisions/0038-private-lab.md)).
- A run on one PC with two game copies is not a two-PC run. Write which one it was.
- This record decides nothing alone. The lead decides what is released.

## 1. Build identity (both PCs must be identical)
*Fill this before any game test. If the two columns differ, stop: the run does not count.*

| Item | Host PC | Guest PC |
|---|---|---|
| Package name and version (from `summary.txt`) | | |
| Source commit of the candidate | | |
| `mgsvtpp.exe` hash matched (yes/no) | | |
| Loader (`dinput8.dll`) SHA-256 | | |
| Runtime data (`mgs-coop-player-runtime.dat`) SHA-256 | | |
| Windows or Linux (Proton version) | | |
| Launcher version | | |

**Is this the candidate build? (check, do not assume)**
- The old published build (0.15.4, Silver 1-F) logs the generic refusal `resource_group_bounds`. The candidate source splits it into specific reasons and writes one `equip_writer=resource_groups` snapshot line on the first resource-group or service refusal per slot.
- `script-observer.log` keeps the last 8 launches, so one log set can hold launches of **different builds**. Split it at the `mode=bootstrap_v1` lines and match each launch to the build version in `early.log` (the `0.15.5+<commit>` text). Judge only the launches of the build under test. Old `resource_group_bounds` lines from an earlier launch do not make the candidate launch a wrong build (CONFIRMED in the 2026-12-19 run).
- If a launch of the build under test shows refusals, **no** `equip_writer=resource_groups` line and still shows `resource_group_bounds`, treat it as the old build. Mark that run "wrong build" and do not use it for acceptance.
- A refusal on only one PC can still write no snapshot line on that PC. Check both PCs before you call a run "wrong build".
- If a log shows no refusal at all, this check cannot decide. Use the package version and hashes above instead.

## 2. How to run
1. Install the same package on both PCs.
2. Make sure the observer log is on for both PCs: `script-observer.log` must be in the `included=` list of `summary.txt` (the `script-observe.enabled` marker is listed as `missing` even when the observer works, so do not use it). Collect the logs on **both** PCs right after each case. One log set per case and per role.
3. Test on the host first. Repeat each case with the roles swapped (guest acts, host watches). One direction passing does not close the other.
4. Record the mission, location, who acted, distance, and the exact action.

## 3. Case A: mission 30050 (Mother Base), readiness fallback
*The old path takes the A1 weapon first, then falls back to tier C. The question is whether the visible weapon matches.*

| Check | Direction | Result (pass / fail / not run) | Proof level | Log lines or evidence |
|---|---|---|---|---|
| A1 refused, then tier C chosen (`a1_refused ... next=c` then a valid candidate) | host to guest | | | |
| A1 refused, then tier C chosen | guest to host | | | |
| Partner's weapon is visible | host to guest | | | |
| Partner's weapon is visible | guest to host | | | |
| Visible weapon matches the one the partner holds | host to guest | | | |
| Visible weapon matches | guest to host | | | |
| Aim shows on the partner's screen | both | | | |
| Fire shows on the partner's screen | both | | | |
| Reload starts and ends on the partner's screen | both | | | |
| Damage lands on the right target, once | both | | | |
| No fire on a stale or wrong weapon | both | | | |

## 4. Case B: mission 30010 (Afghanistan free roam), resource-group refusal
*Repeat with the late/normal manifest. A passing Case A does **not** close Case B.*

| Check | Direction | Result | Proof level | Log lines or evidence |
|---|---|---|---|---|
| The first refusal (if any) is named by a specific reason code, not `resource_group_bounds` | host | | | |
| Same on the guest | guest | | | |
| The `equip_writer=resource_groups` snapshot line is present for that refusal | both | | | |
| Reason code of the first failing check (write the code only) | both | | | |
| Was anything written to the game? (`dispatches` and `native_calls` in the writer lines) | both | | | |
| If the writer passed: weapon visibility, aim, fire, reload, damage as in Case A | both directions | | | |

**Read the refusal in this order** (use the log guide, [log-interpretation.md](../../ddt/docs/log-interpretation.md)):
1. Which check named the first failure.
2. Whether the failure repeats on the same slot and on the other PC.
3. Whether the writer stayed safe: no dispatch, no reference change.
4. A refusal with no write is a safe refusal, not a defect by itself. Say whether it is the intended outcome.

## 5. What worked
*One short line each, with the log line number.*

## 6. What did not work
*One block per problem: what happened, evidence (line numbers), likely cause (to verify), next step. Never state a cause as fact without a test.*

## 7. Not tested
*Say plainly what did not run: Windows worker checks, Linux/Proton gameplay, the other mission, the other direction.*

## 8. Evidence attached
*List the log sets (role, date, package version). Do not paste raw logs into a public place. Mask Steam IDs before sharing.*

## 9. Decision for the lead (a proposal, not a release)
Pick one and give the reason.
- **Accept the candidate for the next tester prerelease:** both Cases passed in both directions on one identical build, and the Windows worker checks were reviewed.
- **Keep it gated:** one case or direction failed, or is not run. Name which and why.
- **Reject:** a failure that makes it unsafe. Name it.

The candidate stays out of the stable player package until the Windows checks and the relevant two-PC results are reviewed ([P1-11 in the status plan](../../Lexicon/current-status.md)).
