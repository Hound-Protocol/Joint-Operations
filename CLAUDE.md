# CLAUDE.md: working on Joint Operations

Read by Claude Code and other AI agents at the start of every session in this repository. People can read it too: it is the short version of how this project is run. Longer rules live in the documents it links. When they disagree, the linked policy wins.

## The project in one paragraph
**MGSV: Joint Operations** is an open-source multiplayer mod for *Metal Gear Solid V: The Phantom Pain* (PC, build 1.0.15.4), up to 16 players, Windows and Linux (Proton). It is made by **Hound Protocol**, a non-commercial fan organization. The project lead is **TrueMan** (GitHub `Forge77`). Nothing is playable yet: the project is in the **probing phase**, where testers run small test kits ("Probes") that show how the game behaves, and the findings go into `research/test-runs/`. The website lives in a second repository, `Hound-Protocol/joint-operations-web`, which copies this repository's docs at deploy time.

## Hard rules (never break these)
1. **No game files.** Game-derived data is built on each player's own PC under ADR 0025 and is never hosted in this repository, in releases, on the website or in chat. No Konami executables, archives (`.dat`, `.fpk`, `.fpkd`), extracted assets, fonts or art, and nothing derived from them, in commits, releases, issues or chat. Checks fail on `.exe/.dll/.dat/.fpk/.fpkd/.pak/.arc` files.
2. **Clean room** ([HP-POL-003](docs/guides/HP-POL-003-clean-room-and-ip.md)): never copy, port or paraphrase code from other mods or projects (Infinite Heaven, SaveMGO, and so on). Ideas and public facts are fine; their code is not. Third-party code we may use is listed, with its licence, in `THIRD_PARTY_NOTICES.md`.
3. **Nothing touches Konami's online services**: no MGO, no FOB, no anti-cheat, no Konami servers. The loader must stay dormant unless the process is `mgsvtpp.exe`.
4. **Secrets never pass through an agent.** Never ask for, store, print or commit tokens, passwords, client secrets or private keys. The owner types them on their own machine (`read -s`, `wrangler secret put`, GitHub secrets). Private signing keys stay on the owner's machine.
5. **Tester data:** reports may hold crash dumps (game memory). Analyse only: never commit dumps, and delete local copies when done. Public write-ups carry no IP addresses, no full Steam IDs (mask as `7656...1234`), no home folders or user names.
6. **Nothing public without the lead's approval.** Probes published as GitHub pre-releases are approved.
7. **No generative-AI art.** Brand art is made by hand or in code.
8. **No force pushes**, and nobody pushes to `main`.

## How changes are made
- **Talk, verify, green light, then build.** For new features, describe the plan and wait for the lead's "go". Bug fixes and requested docs can go straight ahead.
- **One pull request per change**; merge (squash) when every check passes. Branch from `main`.
- Commits: author `TrueMan <trueman.truetown@gmail.com>`. An agent ends its commit messages with its trailers (for Claude: `Co-Authored-By: Claude … <noreply@anthropic.com>` and the session line). Never remove an AI tool's trailers on purpose ([HP-POL-002](docs/guides/HP-POL-002-ai-use-policy.md)). Contributors outside the lead sign off (`git commit -s`, see [CONTRIBUTING.md](CONTRIBUTING.md)).
- PR descriptions end with the agent's generated-with line and session link.
- Every notable change gets a line under `## Unreleased` in `CHANGELOG.md`.
- Work is tracked as **contracts**: `python3 tools/work.py add|start|done … --login Forge77 --agent Claude` (modules: launcher, hooks, session, net, modapi, lobby, web, docs, testing, legal). Contracts also appear on Trello (*JO Operations* board, Hound Protocol workspace).
- Decisions that change direction get a record in `docs/decisions/` (next number after the highest) and a row in its README.

## Repository map
| Path | What it is |
|---|---|
| `native/loader/` | The loader: a `dinput8.dll` proxy in C++ (MinGW), observation only, with one lead-approved exception from 6-2E: while the partner chat is open, the game's `GetRawInputData` returns blank keys and mouse and the xinput stand-in blanks the pad (`[chat] block_input=0` switches it off). `loader.cpp`, the shared link test `jo_link.h`, Valve's GameNetworkingSockets headers in `third_party/gns` (BSD-3, declarations only); Probe 6 observation in `jo_probe6.h` (with the probe plan, `JointOps\\probe-plan.ini`), the 6-1A guided routine and its verdicts in `jo_prove.h` (F11; F8 live position), the 6-2A writer watch (a processor watch on the found position) in `jo_watch.h`, the 6-2C/6-2D player object (position read from the game's own object, taken from the fixed pointer, facing check) in `jo_player.h`, partner chat in `jo_chat.h`, the rhythm counter in `jo_rhythm.h`, the probe HUD (start-up banner, prompt, verdicts, controls; 0.6.0) drawn by `jo_hud.h` on `ov_render.h` (preview without Windows: `tools/overlay_preview/hud.sh`, chat: `chat.sh`). Build: `native/loader/build.sh` |
| `native/xinput/` | `xinput1_3.dll`, the controller stand-in (6-0B): forwards every XInput call to Windows and counts the game rhythm. Build: `native/xinput/build.sh` |
| `native/linktest/` | `jo-linktest.exe`, the Workbench's connection test before the game (same link code). Build: `native/linktest/build.sh` |
| `workbench/` | **JO_Workbench**, the testers' kit (Rust, eframe/egui): install/remove the loader, launch, link light, reports. `src/core.rs` (logic, `PROBE`, `LOADER_VERSION`, known loader hashes), `src/ui.rs`, `probes/<probe>.md` (release notes), `TESTERS.txt`, `package.sh` |
| `research/` | Findings in our own words with sources. `test-runs/` holds one record per tester run |
| `docs/` | Project documentation: architecture, decisions, guides (`guides/HP-*`), privacy, sign-in, contracts |
| `data/` | JSON the website and tools read (contracts, docs index, records) |
| `tools/` | Python tools: `work.py` (contracts), `probe_digest.py` (short digest of report zips), `release.py` (bump versions, PR to merge, publish a probe in one command), `probe_map.py` (turns a report zip into a map), `check_links.py`, `discord/` (server layout) |
| `.github/workflows/` | `checks.yml` (the short health check on every PR), `workbench.yml` (build, test and publish a probe; manual only), `pages.yml`, claim and standing bots |

## Checks to run before a PR
```bash
python3 tools/check_links.py && python3 tools/guides_index.py --check && python3 tools/contracts_md.py --check
native/loader/build.sh && native/linktest/build.sh && native/xinput/build.sh   # needs g++-mingw-w64-x86-64
(cd workbench && cargo test --release && cargo build --release --target x86_64-pc-windows-gnu)
```
Both native builds are reproducible: the publishing run rebuilds them and compares hashes. GitHub runs only the short health check (`checks.yml`) on pull requests, so build and test locally before every PR that touches native code or the Workbench.

## Probes (test kits)
- Named **Probe N-MX**: N a new test, M a deeper pass of the same test, X a small targeted variant (5-0A, 5-0B, …). Set `PROBE` in `workbench/src/core.rs`.
- **Three versions per kit:** the probe (what is tested), the Workbench version in `workbench/Cargo.toml` (the program: minor for features, patch for fixes) and the loader version. A fixed build of the same probe keeps `PROBE`, raises the Workbench version, and is published as `probe-<probe>-v<version>`; installed Workbenches offer it as an update.
- A new loader version: bump `JO_VERSION` in `loader.cpp` and `LOADER_VERSION` in `core.rs`, and add the previous loader's hash to `KNOWN_JO_LOADERS`. A loader-only change can ship as `loader-v<version>` (`tools/release.py publish --loader-only`): Workbenches offer it as UPDATE LOADER without a new kit. Timings live in `workbench/probes/plan.ini` (written as `probe-plan.ini` by Install).
- Write `workbench/probes/<probe>.md` (what it tests, how, two short lists; plain words for testers), bump the Workbench version in `Cargo.toml`, update `TESTERS.txt`.
- `tools/release.py` does the routine: `bump --probe … --workbench … [--loader …]`, `pr --branch … --title … [--changelog …]` (commit, PR, wait for the health check, squash-merge), `publish`. Set `JO_TRAILERS` and `JO_PR_FOOTER` to the agent's trailer lines first.
- After merging, run the **Workbench** workflow manually on `main`: it attests the build and publishes the pre-release `probe-<n>-<m><x>` (or `…-v<version>` for a fixed build) with the program files that one-click updates download. Tags are never overwritten. The website's Download page picks up the newest probe by itself.
- Report analysis: start with `python3 tools/probe_digest.py <zips>` (about 2 KB per report, reads the zips in memory, never opens dumps). For more, unzip into a fresh temporary folder, read `summary.txt` and `JointOps/jointops.log` (`tools/probe_map.py` helps), write `research/test-runs/<date>-<platform>-<topic>.md` in the format of the earlier runs, then delete the copies. Then write the **probe sitrep** to `workbench/probes/<next probe>-sitrep.md` (the publishing run posts it to Discord with that probe's first release; do not paste it in chat): under 2,000 characters, Discord markdown (`##`/`###` headings, bold, bullets; no tables, no raw memory addresses), titled `## 📡 Probe sitrep · after Probe <N-MX>`, with `### ✅ What we found out` (numbered, everything known so far, newest first, one bold line and one or two plain lines each) and `### 🔍 What we still need to find out` (bullets ending `→ <probe that answers it>`), closing with one **Next up** line.

## Writing style
Plain, concise, informative English for a non-native reader: short sentences, no jargon without a gloss, tables for comparisons. The lead prefers tidy, compressed conversations. Terminal instructions for the lead: one complete command block that covers the whole process and checks each step.

## Website releases (other repository)
In `joint-operations-web`: a `CHANGELOG.md` entry, the version in `site/data/config.json`, and a contract (module `web`). The website's look is fixed: do not restyle it without being asked.
