# Work order: Bronze 1-A

Author: TrueMan, with Claude (AI agent) · Date: 2026-12-08 · Status: **Draft, for the lead's review**
For: NexusX, or any agent that picks this up. Read it from top to bottom before you touch anything.

If your session runs out of tokens, the next agent starts here. Section 2 tells you where the work stands. Section 3 tells you what to do next.

---

## 1. What we are building

**Bronze 1-A:** two players in open free roam. Each player has a character the other one can see and move. Everything is synchronised and works reliably.

Source of truth for the decisions:
- [ADR 0026](../decisions/0026-versioning-tiers.md): tiers and naming (`Bronze 1-A`). Accepted.
- [ADR 0027](../decisions/0027-bronze-scope-and-native-build.md): scope and native build. Accepted.
- [ADR 0025](../decisions/0025-ddt-style-local-build.md): local build on each player's PC. Accepted.
- [Packline](../packline.md): the networking design. Draft, but this work order uses its first build order.
- HUD reference: artifact `https://claude.ai/artifact/M8Tq6SQ9dYCioAkf4AscoX` (local copy `/home/claude/hud-preview/index.html`). The lead wants this artifact used as the reference for every HUD change, edited in place each time.

**Out of scope for Bronze:** missions, Silver (more than two players), Lua, Konami online services, any probe kit.

Bronze is **complete** when the lead passes a two-machine test of 60 minutes of free roam with no unexplained desync (ADR 0027).

---

## 2. Status

Update this table at the end of each step. Put the date and the PR link next to it.

| Step | Name | Gate before start | Status |
|---|---|---|---|
| G0 | Setup and read | none | not started |
| G1 | Lead's go on this plan | G0 | not started |
| S1 | Version and naming pass | G1 | not started |
| S2 | Accepted-ADR follow-ups (CLAUDE.md rule 1, HP-POL-003 §2) | S1 | not started |
| S3 | Workbench reshape | S2 | not started |
| S4 | Packline core: two clients see each other's position | S3 + lead's go | not started |
| S5 | Pairing (F9) and the second character at known coordinates | S4 + lead's go | not started |
| S6 | Bronze HUD in the loader, from the reference artifact | S4 | not started |
| S7 | Desync hash, logs and masking | S4 | not started |
| S8 | Test pass: loopback, bad networks, soak | S5, S6, S7 | not started |
| G2 | Bronze complete: two machines, 60 minutes, lead passes | S8 | not started |

Rule: never start a step until its gate is passed. Gates marked "lead's go" need the lead to write "go" in the chat or on the PR.

---

## 3. Before you start (G0)

1. `cd` to the repository. Run `git fetch && git status`. Check the open PRs (`gh api repos/Hound-Protocol/Joint-Operations/pulls`; GraphQL gave 403 in one session, so REST is the fallback).
2. Read, in this order: `CLAUDE.md`, `docs/handoff-next-probe.md`, `docs/decisions/README.md`, ADRs 0025 to 0027, `docs/packline.md`, `docs/probe-overlay.md` (old layout, superseded for Bronze by the reference artifact).
3. Do not read the Infinite Heaven repository or any extracted game archive for Bronze. Use our own copy and our own analysis only (ADR 0023). Dynamite and DDT are for learning only; copy no code.
4. Stop and report to the lead: what you found, what is open, and what you would do next.

---

## 4. Plan approval (G1)

Describe the plan for S1 to S8 back to the lead in plain words, as one short list. Wait for "go". CLAUDE.md requires this for new features. Bug fixes and docs may go straight ahead.

---

## 5. Steps

Each step: one branch from `main`, one PR, squash merge after the checks pass. Each step ends with a line under `## Unreleased` in `CHANGELOG.md` and a contract: `python3 tools/work.py add|start|done … --login Forge77 --agent Claude`.

### S1: Version and naming pass

Tiers replace the probe names (ADR 0026, accepted).
- `CLAUDE.md`: replace the probe naming and kit versioning sections with the tier rules. Keep the rest.
- `docs/guides/HP-SOP-003` (or the current release guide): replace the mod version line with tiers. The website keeps its own `Site X.Y.Z` line.
- `workbench/Cargo.toml`: set the Workbench version to the first Bronze release (minor bump).
- `workbench/src/core.rs`: `PROBE` becomes `"Bronze 1-A"`. Keep `LOADER_VERSION` as it is.
- `tools/release.py`: use tier names in tags and titles.
- Do not rename old `7-1A` builds. Keep them as history.

**Done when:** `grep -rn "PROBE\b" workbench/src/core.rs` shows Bronze, and the checks in CLAUDE.md pass.

### S2: Accepted-ADR follow-ups

- `CLAUDE.md` hard rule 1 (no game files): add that game-derived data is built on each player's PC (ADR 0025). Keep the ban on hosting or releasing it.
- `docs/guides/HP-POL-003-clean-room-and-ip.md` section 2: match ADR 0025 (the local build). Credit DDT as the inspiration.
- `docs/decisions/README.md`: check the rows for 0025 to 0027 are Accepted.

**Done when:** the three documents agree with ADR 0025, and `python3 tools/check_links.py` passes.

### S3: Workbench reshape

Keep:
- install and update of the loader and our packages (automatic, no manual steps, ADR 0027 point 7)
- launch
- link test (`jo-linktest.exe`)
- report collection (zip, no dumps, no IP addresses, masked Steam IDs)

Remove (ADR 0027, consequences):
- the camera hunt and its probe-specific tools
- the routine checklist
- the verdict panels
- the probe timers

Delete the matching `workbench/probes/*.md` notes that describe removed tools. Update `TESTERS.txt`.

**Done when:**
```bash
cd workbench && cargo test --release && cargo build --release --target x86_64-pc-windows-gnu
```
passes, and the Workbench starts and shows only the kept functions.

### S4: Packline core

Goal: two players see each other walk. Follow `docs/packline.md` section 12, step 2.

- Native code in the loader (no Lua layer). Put Packline in its own header or module so the transport stays behind one interface (ADR 0003).
- Transport: Steam Networking Sockets for normal play. GameNetworkingSockets over UDP for LAN and tests. Steam Networking Messages are fallback only.
- Messages: HELLO, WELCOME, REFUSE, PING, PONG, PLAYER (Movement lane). Framing as in the spec: one type byte, then fields.
- Lanes: Movement is unreliable and never resent. Events is reliable and ordered. Bulk is reliable and low priority.
- Rates: own player to host at 30 a second. Others to each client at 20 a second near, 5 far.
- Smoothing: interpolation 100 ms behind. Extrapolation up to 250 ms. Snap if more than 5 m off.
- Slot 1 is the host. The host is the only truth for world state. Each player owns their own movement.
- Mask Steam IDs in every log. Never send memory addresses; use Net IDs.

**Test before the PR:** two game instances on one PC over the direct (localhost) path. Each shows the other moving.

**Gate:** the lead's go before writing any code that touches the running game.

### S5: Pairing (F9) and the second character

Goal: a player taps F9 to connect to a linked Steam ID. The second character then appears at the known coordinates.

- F9 is the pairing control. It starts a link, cancels a search, and shows state on the HUD.
- The second character is the riskiest part. Research so far: the Sandbox study (read-only) reports reserve placement by reset and warp, a 45-second retry, and a cap of 40 soldiers. The count of reserve soldiers is a declaration, not verified on a clean install. Treat all of this as leads to test on our own copy. Credit BFort2026 for the Sandbox notes (`research/prior-art/diamond-dogs-sandbox.md`).
- Do not copy code from any mod. Write our own code from our own findings. Record every fact with its confidence and source in `research/`.
- Do not touch Konami online services. The loader stays dormant unless the process is `mgsvtpp.exe`.

**Gate:** the lead's go. Write the findings to the research log before the first write into the game.

**Done when:** on two machines, the second character appears at the known coordinates after F9 pairing, and it stays there.

### S6: Bronze HUD in the loader

Goal: the loader draws the Bronze HUD from the reference artifact.

- Files: `native/loader/jo_hud.h` (drawing), `ov_render.h` (software drawing), `loader.cpp` (state).
- Reference: the artifact at the URL in section 1. Match its layout, look, sounds and animation. Edit the artifact first if the design needs to change, then copy the change into the loader.
- Left column: SYNC readouts (LINK, PING, LOSS, JITTER, SNAPSHOTS, DESYNC, FRAME, PLAYERS). Prompt panel: session timer and the SNAP and LINK bars.
- Controls: F9 pair and cancel, F10 analysis marker, F6 reset, F7 hide.
- Remove the probe panels, the partner marker, the compass strip and the probe keys (F11, F8 and Ctrl+Alt combinations). They are not part of Bronze.
- Keep the keep-out zones from the reference: never cover the game's own HUD.
- Observation only: the HUD reads and draws. It never changes game timing.
- Preview without Windows: `tools/overlay_preview/hud.sh` (update it for Bronze, or keep it as the test harness).

**Test:** `native/loader/test/hud_layout_test.cpp` must pass. Add cases for the new rows.

### S7: Desync hash, logs and masking

- Once a second each game computes a short hash of what it believes: player positions rounded, plus any flags Bronze uses. Send and compare the hashes over Packline.
- Log the first second the two games disagree.
- Logs: one session log file per run. Mask Steam IDs as `7656...1234`. No IP addresses, no home folders, no user names (CLAUDE.md rule 5).
- Dumps: never commit them. Delete local copies when done.

**Done when:** a two-game test shows matching hashes for five minutes, and a forced mismatch is logged with its second.

### S8: Test pass

- Loopback: two games on one PC over localhost.
- Bad network: `tc netem` on Linux, `clumsy` on Windows. Test 100 ms, 200 ms, 5% loss and jitter.
- Soak: 30 to 60 minutes, then compare the desync hash logs.
- Record every result in `research/test-runs/<date>-<platform>-bronze.md`. Use the format of the earlier runs.

**Done when:** all three tests pass, and the results are written up. Then ask the lead for G2.

### G2: Bronze complete

Two machines, 60 minutes of free roam, no unexplained desync. The lead runs the test and decides. Do not mark Bronze complete on your own.

---

## 6. Rules (all steps)

- No game files in commits, releases, issues or chat: no executables, `.dat`, `.fpk`, `.fpkd`, extracted assets, fonts or art.
- Clean room (HP-POL-003). Ideas and public facts are fine. Code from other mods is not.
- Nothing touches Konami's online services: no MGO, no FOB, no anti-cheat, no Konami servers.
- No secrets through an agent. Never ask for, store, print or commit tokens, passwords or keys. The owner types them on their own machine.
- Analyse dumps only. Never commit them.
- No generative-AI art. Brand art is made by hand or in code.
- No force pushes. Nobody pushes to `main`.
- One PR per change. Squash merge when every check passes.
- Commit author `TrueMan <trueman.truetown@gmail.com>`. Agent commits end with the agent trailers (Co-Authored-By and the session line). Never remove an AI trailer.
- Build locally before any PR that touches native code or the Workbench:
```bash
python3 tools/check_links.py && python3 tools/guides_index.py --check && python3 tools/contracts_md.py --check
native/loader/build.sh && native/linktest/build.sh && native/xinput/build.sh
(cd workbench && cargo test --release && cargo build --release --target x86_64-pc-windows-gnu)
```
- Writing style: plain, short sentences, no jargon without a gloss. Terminal instructions for the lead: one complete command block that checks each step.

---

## 7. Resuming after a token limit

1. Read this file and section 2 for the current status.
2. Run `git status` and `git log --oneline -5` on the current branch. Check the open PR for the current step.
3. Find the last ticked gate. Do not start the next step until its gate is passed.
4. If a step is half done, finish it or write a note of what is left in the PR description. Do not guess at the rest.
5. Update section 2 and the contract (`python3 tools/work.py`) at the end of each step.

## 8. Open questions for the lead

- Does Bronze complete on a two-player test or on the 60-minute test? (ADR 0027 says 60 minutes.)
- Is the first public tag `Release 1.0`, or a plain `Release`? (ADR 0026, open.)
- Which second-character route do we take: the reserve placement from the Sandbox notes, or another? (Decide at S5.)
