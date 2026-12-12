# 0030: An automated test harness: the game in a container, driven by scripts
Status: Accepted (lead's go, 2026-12-12; the harness abilities in point 4 are approved, harness builds only) · Date: 2026-12-07 · Deciders: project lead

## Context
Every test answer waits for human testers: install, launch, play the steps, pack the report, post it. A round takes hours to a day, and a two-player answer needs two people online together. The loader is observation-only (ADR 0004, with one approved exception since 6-2E: it blanks input while the partner chat is open).

Phase 0 of the [harness plan](../test-harness-plan.md) ran on 2026-12-07 on the homelab: MGSV 1.0.15.4 with the published, unchanged loader 0.15.0 ran in a Docker container under Proton Experimental on the RTX 3060 Ti, held about 60 frames a second, reached the title screen and a helicopter scene, and logged the same lines a tester's PC logs. Keys worked once the game window had X focus. Mouse movement did not reach the game. Konami's server was blocked by DNS. Nothing needed more than `seccomp=unconfined` and `apparmor=unconfined`.

What is still missing for useful tests is a way to start routines, read state and send controller and key input from a script. That is new code in the loader, so it needs a decision.

## Decision (accepted 2026-12-12)
The feasibility run in Phase 0 proved that the unchanged published loader can start in a local container. The additional harness capabilities below were approved by the lead on 2026-12-12 (harness builds only, never in a release; the three run-time gates stay).

1. **The harness would exist on the homelab only.** The game runs in containers started from the homelab's Docker. It never runs in GitHub's CI, never as a public service, and never holds game files in an image, a registry or the repository (rule 1).
2. **Harness builds would be separate builds.** A loader and a controller stand-in built with `-DJO_HARNESS` (`build.sh --harness`). They are never published, never embedded in the Workbench, and never listed in `KNOWN_JO_LOADERS`. The publishing run fails if the published loader contains the string `harness:`.
3. **Three run-time gates would all be required:** the process is `mgsvtpp.exe`; `JointOps\harness.ini` has `[harness] enabled=1`; the environment variable `JO_HARNESS=1` is set (the container sets it; a tester's Steam does not). A harness loader logs `harness: ON` as its second line, shows `HARNESS` in the HUD watermark, and its version reads `<version>+harness`, so its report can never pass for a tester's.
4. **Proposed new abilities, in harness builds only:**
   - a command server on `127.0.0.1` (never `0.0.0.0`): start a routine, read the state and memory, wait for a log line, mark, quit;
   - synthetic input: a scripted controller in the `xinput1_3.dll` stand-in first, then Raw Input keys and mouse through the `GetRawInputData` wrapper if needed;
   - a UDP test transport for the link, so one game can talk to a partner simulator.
   The loader stays observation-only in every build that testers can get.
5. **Memory writes are not decided here.** They follow the lead's green light for memory writes (ADR 0023, item 7, called Probe 7 there), then come to harness builds first, with an allow-list of fields.
6. **Konami stays blocked.** Harness containers resolve only Steam names and the host drops other DNS from them (`tools/harness/net-lock.sh`). Solo runs may use `--network none`. A change to the host's firewall is done by the owner or with the owner's say-so. The game's own attempt to log in to Konami's server is expected to fail.
7. **Steam credentials are the owner's.** The owner types the login and approves Steam Guard on their own machine. The login stays in a Docker volume that no agent reads, copies or prints (rule 4). The container is **kept** between tests: a new container, a changed Proton version or a changed CPU set can count as a new Denuvo activation, and a lock-out stops all testing for 24 hours.
8. **Harness runs would be labelled.** They are written as test runs with a `harness` label and are never counted as tester runs.

## Consequences
- Most test questions can be answered in minutes, and a harness pass can become a step before a tier build is published. Testers remain needed for Windows, other GPUs and real networks.
- Two real games need a second Steam account that owns MGSV (one account cannot play on two machines). Until then one game plus a partner simulator covers our own link logic but not Steam's relay path.
- A hard-coded IP address would bypass the DNS block. The harness checks the open sockets of every run.
- Free roam is not yet reachable by script: the saved game loads into a helicopter scene. Open questions are in the plan.
- Rule texts to update if accepted: `CLAUDE.md` (repository map, "observation only"), `native/loader/README.md`, and a note in HP-POL-003 that the harness and its builds are internal tools.
- The new input and server code is the largest risk to rule 3 and rule 1 in the project, so the gates in item 3 are part of the decision, not details.

## Alternatives considered
- **More human testers only:** no new code, but slow and dependent on people being online together.
- **A Windows VM or a separate test PC:** a fallback if the container route fails. Phase 0 shows the container route works, so it is not needed now.
- **Software rendering (lavapipe):** slow, and a changed graphics stack may count as a new activation. Not used.
- **Controlling the game from outside the process only (X11 events, `ptrace`):** keys and clicks work, but mouse look does not, and memory reads would need extra privileges in the container. In-loader control is simpler and safer.
- **A mock Steam DLL for one-PC link tests:** replaced by the UDP test transport and a partner simulator (contract C11).
