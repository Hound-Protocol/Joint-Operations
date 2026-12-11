# Work order: Bronze 1 (ALPHA)

Author: TrueMan, with Claude (AI agent) · Date: 2026-12-08 · Status: **Active work order.** Implementation status checked 2026-12-10; gates below apply.
For: NexusX, or any agent that picks this up. Read section 0 first.

Bronze 1-A is the old name for the first Bronze build. Under ADR 0028 it is now **Bronze 1** (ALPHA), and a fix to it is **Bronze 1-A**, **1-B** and so on. This document uses the new names.

---

## 0. If you are picking this up cold

1. Read `docs/handoff.md` (the state of play and the rules).
2. Read section 2 (status) and section 3 (decisions so far). Do not reopen a decision in section 3 without the lead.
3. Find the first step in section 2 whose gate is not yet passed. Stop there and ask the lead for its go.
4. Never start a step whose gate is open.

Probes are retired. Do not write new probe kits, probe names or probe tools. Bronze work goes under the Bronze name only.

---

## 1. What we are building

**Bronze 1 (ALPHA):** two players in open free roam. Each player has a character the other can see and move. Everything is synchronised and works reliably.

Documents that govern this:
- [ADR 0025](../decisions/0025-ddt-style-local-build.md): game-derived data is built on each player's PC, never hosted by us. Accepted.
- [ADR 0026](../decisions/0026-versioning-tiers.md): tiers. Accepted (points 3 and 5 amended by 0028).
- [ADR 0027](../decisions/0027-bronze-scope-and-native-build.md): Bronze scope and native build. Accepted.
- [ADR 0028](../decisions/0028-stage-labels-and-version-rule.md): stage labels, version rule, tags. Accepted.
- [Packline](../packline.md): networking design. Draft; its build order (section 12) is the basis for S4.
- HUD reference: use the approved local HUD reference supplied by the lead. Keep the reference in project-controlled files; do not link to AI chat sessions or hosted AI artifacts.

**Out of scope for Bronze:** missions, Silver (more than two players), Lua, Konami online services, and any new probe kit.

**Bronze is complete** when the lead passes a two-machine test of 60 minutes of free roam with no unexplained desync (ADR 0027).

---

## 2. Status

Update this table at the end of each step. Add the date and the PR link.

| Step | Name | Gate before start | Status |
|---|---|---|---|
| G0 | Setup and read | none | done (this session) |
| G1 | Lead's go on this plan | G0 | lead said "build as much as you can"; S1 and S2 are the first go |
| S1 | Version, labels and tags (ADR 0028) | G1 | implementation merged (source PR #179; website PR #14). Tier publishing is wired, but the latest releases list still has no `bronze-1` tier release; first tier publish remains to be verified |
| S2 | ADR 0025 follow-ups (CLAUDE.md rule 1, HP-POL-003 section 2) | G1 | merged (#167, 2026-12-08) |
| S3 | Workbench reshape | S1 | merged (#192, Workbench 0.27.0); Workbench has since advanced to 0.29.0. Lead's hands-on check that the window starts and shows only the kept functions remains outstanding |
| S4 | Packline core: two clients see each other | S3 + lead's go | implementation slices merged (#176, #193, #194): PLAYER movement/smoothing, HELLO/WELCOME/REFUSE/PING/PONG, host-assigned slots, keep-alive, numbered/acknowledged Events and JOIN/LEAVE roster. Host-side tests exist. Not complete: live two-PC acceptance, second-character movement through Player2, game events, Sockets transport |
| S5 | Second character: route check, then pairing | S4 + lead's go | blocked on a reviewed route-scan result and lead's go before the first game-memory write; native Player2 creation/input path remains unproven |
| S5a | Route scan in the loader (read only, default off) | S4 + lead's go | implementation merged (#174). The new loader route-scan output from the lead's PC still needs to be collected and reviewed; earlier static/one-PC research does not prove a second live Player2 |
| S6 | Bronze HUD in the loader, from the reference | S4 | in progress: drawn behind `[hud] style=bronze` (PR 209); probe keys off in that mode; probe code not deleted yet |
| S7 | Desync hash, logs, masking | S4 | partner-snapshot hash check merged (#180), first mismatch logged once and counters every 60 s. World-state hashing and event comparison remain outstanding; the Events delivery layer alone does not complete them |
| S8 | Test pass: loopback, bad networks, soak | S5, S6, S7 | not started |
| G2 | Bronze complete: two machines, 60 minutes, lead passes | S8 | not started |

Rule: never start a step until its gate is passed. "Lead's go" means the lead writes "go" in the chat or on the PR.

---

## 3. Decisions so far (do not reopen without the lead)

| # | Decision | Where it lives |
|---|---|---|
| D1 | Tiers: Bronze, Silver, Platinum, Release | ADR 0026 |
| D2 | Stage labels: Bronze ALPHA, Silver BETA, Platinum PRE-RELEASE, Release RELEASE | ADR 0028 |
| D3 | Number = version (goes up for a major feature or forward progress); letter = hotfix, tested again | ADR 0028 |
| D4 | Tags: `bronze-1`, fix `bronze-1a`. Stage labels not in tags | ADR 0028 |
| D5 | Old probe releases never count as newer. Workbench offers only tier releases as updates | ADR 0028 |
| D6 | Two players in open free roam; F9 pairing to a linked Steam ID | ADR 0027 |
| D7 | Native build; no Lua layer in Bronze | ADR 0027 |
| D8 | Packline is the networking layer | ADR 0027, packline.md |
| D9 | Game-derived data is built on each player's PC and never hosted by us | ADR 0025 |
| D10 | Plan B for the second character: reserve soldiers under remote control (lead's words) | this document, section 4 |
| D11 | The route scan ships inside Bronze builds, off by default, read only | this document, section 4 (lead: "trade-offs are ok") |
| D12 | Bronze gets all the data it needs; nothing is left for a later probe | this document |

---

## 4. The second character: route facts and plan

### 4.1 What we know (leads, with their status)

| Fact | Source | Status |
|---|---|---|
| The executable contains a TppPlayer2 type name | our own read-only scans | confirmed as a name/type lead only; a second live object has not been demonstrated (see research/partner-player-log.md) |
| Retail Player2 FOX2 two-player variant configures `totalCount = 2` and `realizedCount = 2` | JO-INV-12 FoxKit exports and PDF evidence; [count-evidence addendum](../../research/fox2-player2-count-evidence-addendum.md) | property mapping confirmed for two supplied file pairs; engine semantics, free-roam package selection and live instance creation remain unknown |
| A two-player test ran in Afghanistan | our test runs | confirmed; failure beyond two players was not diagnosed |
| Reserve soldiers can be placed by reset and warp, with a 45-second retry and a 40-soldier cap | `research/prior-art/diamond-dogs-sandbox.md` (credit BFort2026) | lead; to test on our own copy |
| Reserve soldier names sol_ih_0000 to sol_ih_0039 (for 30010 and 30020), sol_ih_0000 to sol_ih_0139 (for 30050, Mother Base) | a declaration only | not verified on a clean install |
| A truck route can put up to five soldiers in a seat with SetInVehicle | research notes | lead; to test |
| The support helicopter route: soldiers are switched off until it lands, then warped to a ring around it | research notes | lead; to test |
| A mission declaration of a second player is the offline route; FOB is online and is excluded (rule 3) | handoff, CLAUDE.md rule 3 | FOB excluded; mission route open |
| The per-copy declared player count may block 16 players | handoff (open) | unknown |

Do not use any Infinite Heaven code or data. The local Infinite Heaven clone is read-only, must not be used for Bronze, and should be deleted (rule 2). Its name numbers above come from notes; check them on our own copy.

**FOX2 configuration evidence update (2026-12-11):** the supplied FoxKit report for the 2,224-byte retail pair and FoxKit exports for a separate 2,128-byte pair both show one serialized `PlayerGameObject` of type `TppPlayer2`, with `totalCount` and `realizedCount` changing from 1 to 2 while the listed player parameters remain unchanged. This is configuration-level evidence only. It does not prove that the engine realizes two players in free roam, that the two-player package is loaded there, or that input/identity/camera/HUD are independent. Keep both pairs' hashes and offsets separate. Full evidence: [JO-INV-12 update](../../research/fox2-player2-structural-investigation.md#8-evidence-update--2026-12-11-parser-backed-count-confirmation). Existing S5a and S5 gates remain in force.

### 4.2 Our route, in order

1. **Route scan (S5a).** A read-only check in the Bronze loader. It counts the player-type objects, reads the second one's type and fields, and checks mission entries for a declared second player. It writes `route-scan.log`. It never writes to game memory. It is off by default (`[bronze] route_scan=1` turns it on).
2. **Primary route: the game's second player object (TppPlayer2).** If the scan shows the object exists and stays alive, Packline drives its position. This is the most viable route for two players.
3. **Plan B: reserve soldiers under remote control.** Used if the primary route fails. Soldiers are switched off and placed by reset and warp. AI must be suppressed; the 45-second retry and 40-soldier cap are the first limits to test.
4. **16 players** is a separate question. We answer it after two players work. The per-copy declared count is the likely limit.

Rule: we will find a way to two players. If a route fails, record why in `research/partner-player-log.md` and move to the next route. Do not stop at a failure.

### 4.3 Gates for S5a and S5

- S5a: the lead's go on the loader code. It is read only.
- S5: the lead's go before the first write into the game. The route scan must have run and been reviewed first.

---

## 5. Steps

Each step: one branch from `main`, one PR, squash merge after the checks pass. Each step ends with a line under `## Unreleased` in `CHANGELOG.md`, and a contract: `python3 tools/work.py add|start|done … --login Forge77 --agent Claude`.

### S1: Version, labels and tags (implementation complete)

Implemented through source PR #179 and website PR #14. The steps below are retained as an audit trail; do not repeat them. The first public tier release still needs a successful publish run.
- `CLAUDE.md`: replace the probe paragraph and the Probes section with the stage labels and the version rule. Keep the rest. The stash on `chore/bronze-1a-naming` has a first draft.
- `workbench/Cargo.toml`: set the Workbench to `0.25.0`.
- `workbench/src/core.rs`: `PROBE` becomes `"Bronze 1"`. Keep `LOADER_VERSION`. Old hashes keep their comments.
- Update-check fix: the check must read tier tags (`bronze-N`, `bronze-Na`). Old `probe-*` tags are never newer. The test `probe_order_and_newest` needs rewriting for the tier format; it failed on the rename in the first attempt.
- `tools/release.py`: tier tags and titles. Its `--probe` argument stays as an alias until the publishing workflow is changed.
- `docs/guides/HP-SOP-003`: replace the mod version line with the tier names. The website keeps its own line.
- Do not rename old `7-1A`-style builds. Keep them as history.

**Done when:** `cargo test --release` passes, the update check offers a `bronze-1` release over an older install and offers no `probe-*` release, and the checks in CLAUDE.md pass.

### S2: ADR 0025 follow-ups

Done in PR #167 (CLAUDE.md rule 1, HP-POL-003 section 2). Merge when the lead approves.

### S3: Workbench reshape

Keep:
- install and update of the loader and our packages (automatic, no manual steps; ADR 0027)
- launch
- the connection test (`jo-linktest.exe`)
- report collection: a zip, no dumps, no IP addresses, masked Steam IDs

Remove (ADR 0027):
- the camera hunt and its tools
- the routine checklist
- the verdict panels
- the probe timers and the probe-only notes in `workbench/probes/`

Update `TESTERS.txt` to describe Bronze in plain words.

**Done when:** the checks pass, and the Workbench starts and shows only the kept functions.

### S4: Packline core

Goal: two players see each other walk. Packline section 12, step 2.
- Native code in the loader, in its own header (transport behind one interface, ADR 0003).
- Transport: Steam Networking Sockets for normal play; GameNetworkingSockets over UDP for LAN and tests. Steam Networking Messages are fallback only.
- Messages: HELLO, WELCOME, REFUSE, PING, PONG, PLAYER (Movement lane). Framing as in the spec.
- Lanes: Movement unreliable, never resent; Events reliable and ordered; Bulk reliable, low priority.
- Rates: own player to host 30 a second; others to each client 20 a second near (under 150 m), 5 far.
- Smoothing: interpolation 100 ms behind; extrapolation up to 250 ms; snap if more than 5 m off.
- Slot 1 is the host. The host owns world state. Each player owns their own movement.
- Steam IDs are masked in every log. No memory addresses over the network; use Net IDs.

**Test:** two game instances on one PC over localhost; each shows the other moving.

### S5a: Route scan (read only)

- `native/loader/jo_route.h`: one entry point at session start, only when the process is `mgsvtpp.exe` and `[bronze] route_scan=1` is set.
- Counts player-type objects; records the second one's type and field names; checks mission entries for a declared second player.
- Writes `route-scan.log` in the session folder. Counts and field names only. No dumps, no full Steam IDs, no IP addresses, no home folders. Nothing is sent over the network.
- No writes, no hooks, no timing changes.
- Ships in Bronze builds, off by default (D11).

**Test:** build with `native/loader/build.sh`. Run on the lead's PC with the flag off (nothing written) and on (log written). The lead sends back `route-scan.log` for review.

### S5: Second character and pairing

- Reads the route scan results first. Chooses the primary route (TppPlayer2) or plan B (section 4.2).
- F9 starts pairing to a linked Steam ID. The second character then appears at the known coordinates and stays there.
- AI and other systems must not disturb the second character. Record every finding in `research/partner-player-log.md` with its confidence and source.
- Clean-room: write our own code from our own findings. No code from other mods.

**Gate:** the lead's go before the first write into the game. The route scan must be reviewed first.
**Done when:** on two machines, after F9 pairing, the second character appears at the known coordinates and stays there.

### S6: Bronze HUD in the loader

- Files: `native/loader/jo_hud.h` (drawing), `ov_render.h` (software drawing), `loader.cpp` (state).
- Match the reference artifact: layout, look, sounds, animation.
- Left column: SYNC readouts (LINK, PING, LOSS, JITTER, SNAPSHOTS, DESYNC, FRAME, PLAYERS). Prompt panel: session timer and the SNAP and LINK bars.
- Controls: F9 pair and cancel, F10 analysis marker, F6 reset, F7 hide.
- Probe panels and probe keys (F11, F8, controller Back+Start): off with `style=bronze`. The code is deleted after the first in-game check, not before. **The partner marker stays** (the lead decided on 2026-12-11). The compass strip stays for now; its removal is a separate decision.
- Status: `jo_hudbronze.h` maps link state to panels (host test `hudbronze_test`); `loader.cpp` draws them. Default style is still the probe HUD until the lead has seen Bronze run.
- Keep the game's HUD keep-out zones. Observation only.
- Keep the preview harness working: `tools/overlay_preview/hud.sh`.
- Design and review of the HUD happens in the [HUD Workbench](../../tools/hud-workbench/README.md) (`tools/hud-workbench/render.sh`).

**Test:** `native/loader/test/hud_layout_test.cpp` passes, with new cases for the new rows.

### S7: Desync hash, logs and masking

- Once a second each game hashes what it believes: player positions rounded, plus any Bronze flags. Send and compare over Packline.
- Log the first second the two games disagree.
- One session log per run. Mask Steam IDs as `7656...1234`. No IP addresses, home folders or user names.
- Never commit dumps. Delete local copies when done.

**Done when:** two games on one PC show matching hashes for five minutes, and a forced mismatch is logged with its second.

### S8: Test pass

- Loopback: two games on one PC.
- Bad network: `tc netem` on Linux, `clumsy` on Windows. Test 100 ms, 200 ms, 5% loss and jitter.
- Soak: 30 to 60 minutes, then compare the desync logs.
- Record each result in `research/test-runs/<date>-<platform>-bronze.md`.

**Done when:** all three pass and the results are written up. Then the lead decides G2.

### G2: Bronze complete

Two machines, 60 minutes of free roam, no unexplained desync. The lead runs and decides. Do not mark Bronze complete yourself.

---

## 6. Workbench and HUD facts (for S3 and S6)

- HUD reference: section 1. Current loader HUD code: `jo_hud.h`, version 0.6.0 in the old docs (`docs/probe-overlay.md` is superseded for Bronze).
- Fonts in the loader: Saira Semi Condensed and JetBrains Mono (SIL OFL 1.1). The reference uses Barlow Semi Condensed; match the loader, then tell the lead if they differ.
- Sounds: `startup.wav`, `boot.wav`, `done.wav`, `shutdown.wav`, `step.wav`, `redo.wav`, `failed.wav`, `warning.wav`, `connected.wav`, `complete.wav`, `marker.wav`, `search.wav`, `decode.wav`, `tick.wav`. Licences listed in the reference page's footer.
- Known loader hashes live in `KNOWN_JO_LOADERS` (`core.rs`). Add the previous hash when the loader changes.
- Loader version in the reference: 0.17.1. Confirm against `core.rs` before S6.

## 7. Rules (all steps)

- No game files in commits, releases, issues or chat.
- Clean room (HP-POL-003). Ideas and public facts are fine; code from other mods is not.
- Nothing touches Konami's online services.
- No secrets through an agent.
- Dumps are analysed, never committed.
- No generative-AI art.
- No force pushes. Nobody pushes to `main`.
- One PR per change. Squash merge after checks pass.
- Commit author `TrueMan <trueman.truetown@gmail.com>`. Agent commits end with the trailers (Co-Authored-By and the session line). Never remove an AI trailer.
- Checks before any PR touching native code or the Workbench:
```bash
python3 tools/check_links.py && python3 tools/guides_index.py --check && python3 tools/contracts_md.py --check
native/loader/build.sh && native/linktest/build.sh && native/xinput/build.sh
(cd workbench && cargo test --release && cargo build --release --target x86_64-pc-windows-gnu)
```
- Writing style: plain, short sentences, no jargon without a gloss. Terminal steps for the lead: one complete command block with a check at each step.

## 8. Known issues and open items

| Item | Status |
|---|---|
| "Contributor standing" workflow fails with `startup_failure` on every PR run | Not diagnosed. The Actions API is blocked from this session. The owner should open a failed run on GitHub and read the message. The workflow file itself looks valid. |
| PR #165 (ADR 0025 to 0027) must merge before the docs PR for this work order can be retargeted to `main` | Waiting for the lead |
| PR #163 (partner research) is open | Not reviewed in this session |
| Lead's standing decision on ADR 0028 wording | Accepted; amend in place if the lead changes it |
| Infinite Heaven clone at `/home/claude/tinmantex/infiniteheaven` | Read only. Delete it (clean-room rule). Cleanup was blocked once. |
| Legal opinion on the local build | Not obtained. Needed before any public release of the local-build step (ADR 0025) |
