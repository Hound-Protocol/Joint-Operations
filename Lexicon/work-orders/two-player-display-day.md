# Work order: first two-player display (one working day)

Author: TrueMan, with Claude (AI agent) · Date: 2026-12-11 · Status: **Draft for the lead's review.** Items marked **Proposed** need the lead's go before they start.
Part of Bronze 1 (ALPHA). It does not replace [the Bronze work order](bronze-1a.md) or [JO-POC-01](../engineering/JO-POC-01/README.md); it plans one day of work inside them. Their gates apply.


> **Status update, 2026-12-12.** This plan is partly overtaken. What is settled and what moved:
>
> | Item | Now |
> |---|---|
> | Section 3, item 1 (first game write) | Covered by [ADR 0033](../decisions/0033-lua-allowed.md), [ADR 0034](../decisions/0034-engine-hooks-allowed.md) and the per-step "go" (running a labelled block is the go). The live plan is [second-body-drive-first.md](second-body-drive-first.md). |
> | Section 3, items 4 and 5 (community database notes, Ghidra) | Settled in practice: retail-side names and addresses only, in our own words; analysis runs on the lead's PC. |
> | Section 3, item 2 (second tester) | Still open. The partner is away. The partner simulator (P1) is built (PR #206). |
> | Section 12 (Packline versioning) | Accepted as [ADR 0031](../decisions/0031-packline-versioning.md). The build-mismatch refusal waits until game data matters. |
> | P2 (`ActorPort` skeleton) | Already exists as `jo_remote_actor_bridge.h`. |
> | P3 (log-only instance check) | Done by the manager probe (loader 0.20.0 line, off by default). |
> | P4 (route scan v2, counts) | Superseded: the offsets were found by the static work (JO-INV-13, parts 7 to 12). |

---

## 1. Goal and levels

Show two players in the game and connect them through Packline. We do it in three levels. Each level has its own test. A later level never replaces an earlier one.

| Level | Result | Needs |
|---|---|---|
| **L1** | Two PCs linked by Packline. Each shows the other as a marker with distance and a host-assigned slot. | Existing loader 0.20.0, a second tester. |
| **L2** | A native second body appears in open free roam on one PC. Local only, no network. | The lead's go for the first game write (S5 gate). |
| **L3** | The L2 body moves from the other PC's Packline position. | L1 and L2 passed. |

A good day is: L1 proven, the route scan reviewed, and one L2 experiment run with logs. L3 is a stretch goal. A failed L2 is a result: we log why and move to plan B (section 9).

## 2. What we know

Labels follow [TEST_PROTOCOL.md](../engineering/JO-POC-01/TEST_PROTOCOL.md): CONFIRMED, OBSERVED, INFERRED, UNKNOWN.

| Fact | Label | Source |
|---|---|---|
| Loader 0.20.0 carries Packline: 30 Hz movement, HELLO/WELCOME slots, keep-alive, numbered events, desync hash. Host tests pass (533 Packline, 38 route-scan). | CONFIRMED (host tests only) | `native/loader/test/run.sh`, [packline.md](../packline.md) |
| A live two-PC run of the new Packline slices has not been done. | UNKNOWN | [handoff](../handoff.md) |
| Retail has a one-player and a two-player `*_game_obj.fox2`. Two pairs differ in `totalCount` and `realizedCount` of the `TppPlayer2` PlayerGameObject: 1 becomes 2. | CONFIRMED (configuration only) | [count evidence](../../research/fox2-player2-count-evidence-addendum.md) |
| What the engine does with those counts at run time, and which data free roam loads. | UNKNOWN | JO-INV-12, JO-INV-14 |
| The exe holds a Player2 factory, an instance request chain, a block controller, ghost-player and sync code. The only known caller of `RequestToCreateInstance` is a data-body hook; no Lua binding creates instances. | INFERRED (names and call links) | local database reading, 2026-12-08 |
| A name in the community database is a lead, not proof. It maps names from a 2015 build onto retail. Two names (`GetMaxMemberCount`, `GetReliablePluginSocket`) matched merged stub functions and are wrong. | CONFIRMED | database reading |
| Independent input for a second body (pad ownership, `SetLocalPlayerId` scope). | UNKNOWN | [JO-INV-13](../../research/quark-player2-ownership.md) |
| The remote actor lifecycle (spawn once, update, remove) is coded and tested against a fake backend. No game backend exists. | CONFIRMED | [JO-POC-02](../engineering/JO-POC-02/README.md) |
| The lead's exe matches the pinned 1.0.15.4 hash. | CONFIRMED | lead's check, 2026-12-08 |

## 3. Decisions the lead makes before the first step

1. **First game write (L2).** Go or no go for one local, flag-gated, logged experiment, off by default, no network. Until the go, no step in section 6 writes to the game.
2. **Second tester.** Name a tester who can run L1 today, or choose the partner simulator (item P1, **Proposed**).
3. **Pre-release.** Whether a `bronze-1` Workbench pre-release goes to the tester. Workbench pre-releases are approved; the first tier publish run is unverified.
4. **Notes from the community database.** Keep retail-side names and addresses only, in our own words. The database and unpacked files stay on the lead's PC.
5. **Ghidra.** Say whether the MGSV Ghidra project is on the PC. It is not required.

## 4. Roles

| Who | Does |
|---|---|
| Lead | Starts and plays the game, types any login, gives each go, merges PRs. |
| Claude Code on the lead's PC | Builds, installs, runs scripts, collects logs. Cannot play. |
| Claude in the cloud workspace | Static analysis, scripts tested on fake data, docs, code review, PR preparation. Cannot reach the PC. |

## 5. Preparation (before the lead is home, no game, no go needed)

| # | Task | Result |
|---|---|---|
| A1 | Baseline: build the loader, run host tests on current `main`. | Done. Green. |
| A2 | Home-coming kit: one command block for the build box, backup, build, install with `[bronze] route_scan=1`. | Written and tested on fake data. |
| A3 | Route-scan reader. | Same. |
| A4 | Database query for who registers and reads `totalCount` and `realizedCount`. | Same. |
| A5 | Archive finder for the two `*_game_obj.fox2` files, with a free-space guard. | Same. |
| A6 | Input-ownership query (JO-INV-13). | Written and tested on fake data (Block D of the kit). |
| A7 | Restore script and evidence log template. | Written and tested on fake data (Block E of the kit). |
| A8 | Link preview fix for the website. | Separate PRs (site 2.5.3), not part of this order. |
| A9 | One-PC Packline UDP peer (item P1). | Built as a harness with four scenarios, PR #206. It found one real bug: two sends in one tick gave a false desync mismatch (fixed, PR #203, merged). |
| A10 | Packline versioning rule (section 12). | Written as ADR 0031, Proposed (PR #205). |

Scripts run on the lead's PC. The database, unpacked files and logs stay there (CLAUDE.md rule 1).

## 6. Operation at home

| Phase | Work | Gate to continue |
|---|---|---|
| **0. Preflight** | Check the exe hash, back up loader files and saves, build box (distrobox with `g++-mingw-w64-x86-64`), build and host tests. Baseline run: launch, enter free roam, walk, exit. | Hash MATCH, backup restores, normal play. |
| **1. Route scan** | Loader with `route_scan=1`. Enter free roam, wait 2 minutes, exit. The scan runs once, 60 s after start, read only. Return `JointOps/route-scan.log`. | Lead and Claude review the summary. |
| **2. Static work** (parallel, no game) | Database query (A4), archive finder (A5), local conversion of the two fox2 files to XML, input query (A6). Time box: 90 minutes. | We know which data free roam loads and who reads the counts. |
| **3. Route choice** | Use the outcome tree (section 7). | The lead's decision. |
| **4. L2 experiment** | Section 8. | Snake plays normally and the log shows a valid instance. |
| **5. L1 live test** | Section 10. | Pass table (section 11). |
| **6. L3** | Only if L2 passed. A real `ActorPort` backend drives the body from the Packline pose (transform first, input later). | A visible remote body. |
| **7. Wrap-up** | Section 14. | PRs open, nothing merged without the lead. |

Phases 1, 4 and 5 need the lead at the keyboard.

## 7. Route-scan outcome tree

The scan reports an upper bound, not a count of live Player2 objects. Read the object-manager counts and the other-position count together.

| Case | What the log shows | Next step |
|---|---|---|
| **A** | Another player-like object exists and stays alive. | Plan the L2 experiment on that object. Check its type and fields first. |
| **B** | No other player object. The data counts exist (section 2). | L2 by the data route (section 8). |
| **C** | Unclear. | More static work (phase 2) or plan B (section 9). Do not guess. |

## 8. L2 experiment (design only; **Proposed**, needs the lead's go)

The candidate is to make the engine load or realize two Player2 instances through the same data the retail two-player file uses. How is decided in phase 3, from the static results. The experiment must meet all of these:

- **Off by default.** One flag in `jointops.ini`. Removing the flag restores normal play.
- **Exe gate.** It runs only when the exe hash matches 1.0.15.4 and every address was revalidated in that exe.
- **Write allowlist.** Only listed addresses, with expected bytes checked before the write and read back after it.
- **Dry run first.** A mode that logs "would write" and writes nothing.
- **Crash guard.** After a crash the loader switches the flag off by itself and logs why.
- **Logs.** Every step, with Steam IDs masked. No dumps committed.
- **Pass.** A valid instance by a verified native query, Snake unaffected, repeated across five clean launches (Gate 1 of the test protocol).
- **Stop.** Any crash, Snake regression, unknown precondition or unverified address.

## 9. Plan B: reserve soldiers (own gate)

If L2 fails, record why in [partner-player-log.md](../../research/partner-player-log.md) and test reserve soldiers under remote control, as in [Bronze work order](bronze-1a.md) section 4.2: soldiers switched off, placed by reset and warp, AI suppressed, 45-second retry and 40-soldier cap as first limits. It has its own go and its own report. It is a separate branch of work, not a patch on L2.

## 10. L1 tester sheet

1. The tester installs the same loader build as the lead (compare the build hash in the report).
2. Both start the game, load free roam, and pair by linked Steam ID (F9).
3. Wait 10 minutes. Walk together and apart.
4. Both exit normally and send the report. Steam IDs masked as `7656...1234`; no IP addresses, no home folders.

The report must show: the slot of each side, round trip time, partner marker visible, desync counters, and loader versions on both sides.

## 11. Pass table for L1

| Check | Pass |
|---|---|
| Handshake | Both sides get a slot. The lower Steam ID hosts and is slot 1. |
| Round trip time | Reported on both sides. |
| Marker | The partner marker and distance show on both screens. |
| Desync | Counters at zero for 10 minutes. |
| Leave | One side exits; the other shows LEAVE and keeps running. |

## 12. Packline versioning (**Proposed**, needs the lead's go and a short ADR)

Today `kProtocol` is 1, and new features are gated by loader version (movement from 0.18.0, events from 0.20.0). The protocol number did not change when 0.19 and 0.20 added messages. Proposal: bump `kProtocol` on any change that breaks the wire format; keep loader-version gates for additive features; refuse a different game build with a plain reason. Without it, two builds with a broken format could connect and misread each other. Nothing changes until the ADR is accepted.

## 13. Other proposed items (each needs the lead's go)

| # | Item | Why |
|---|---|---|
| P1 | Partner simulator and UDP test transport (contract C11, [test harness plan](../test-harness-plan.md)). Harness only, never in a release. | **Built (PR #206)** for the Packline side. A simulated second body in the game is still not possible. |
| P2 | `ActorPort` skeleton in the loader, behind a flag, with no game addresses. | **Already exists** as `jo_remote_actor_bridge.h` (JO-POC-02, with a fake backend and tests). Only the real game backend is missing. |
| P3 | Log-only instance check in the loader. | Asks whether the second body is valid, without changing anything. |
| P4 | Route scan v2: read the loaded `totalCount` and `realizedCount`. | The current scan states it did not check the exact live count or a mission declaration of a second player. Needs offsets from phase 2. **Design:** after the scan finds the Player2 data, read `totalCount` and `realizedCount` at the offsets the database query gives (they sat at `0x220` and `0x250` in the two fox2 pairs; the loaded copy may differ), log them next to the heap hits, read only, once, 60 s after start as now. No code until the static work gives offsets. |

## 14. Done and data hygiene

- Research log and handoff updated. A test-run record in `research/test-runs/`. A line under `## Unreleased` in `CHANGELOG.md`. One PR per change.
- Before any PR, list the files in the diff and confirm none is a game file or derived from one (`.exe .dll .dat .fpk .fpkd .pak .arc`, XML from fox2, dumps).
- Game-derived output stays in `~/jo-analysis` on the lead's PC.

## 15. Out of scope today

More than two players, missions, vehicles, inventory, enemy or world synchronisation, Steam Networking Sockets, Lua in Bronze, and any contact with Konami services.

## 16. Stop conditions

Stop and report if: the exe hash differs; a crash happens; Snake plays differently; a hook needs an address not revalidated in the exact exe; a test would touch Konami services; a diff would contain game data. A failed gate is a result; do not hide it.
