# CLAUDE.md: working on Joint Operations

Read by Claude Code and other AI agents at the start of every session in this repository. People can read it too: it is the short version of how this project is run. Longer rules live in the documents it links. When they disagree, the linked policy wins.

## The project in one paragraph
**MGSV: Joint Operations** is an open-source multiplayer mod in development for *Metal Gear Solid V: The Phantom Pain* (PC, build 1.0.15.4). The long-term target is up to 16 players; the current Bronze 1-A goal is two-player open free roam. Loader and connection probes have run on Windows and Linux via Proton, but nothing is playable and release-level platform support is not yet established. It is made by **Hound Protocol**, a non-commercial fan organization. The project lead is **TrueMan** (GitHub `Forge77`). Nothing is playable yet. Work is organised in **tiers** (ADR 0026): Bronze (two players), Silver (more players), Platinum (polish, beta) and Release. The current build is **Bronze 1-A** (ADR 0027). Test findings go into `research/test-runs/`. The website lives in a second repository, `Hound-Protocol/joint-operations-web`, which copies this repository's docs at deploy time.

## Hard rules (never break these)
1. **No game files in project channels.** No Konami executables, archives (`.dat`, `.fpk`, `.fpkd`), extracted assets, fonts or art, and nothing derived from them, in commits, releases, issues, Discord or chat. Checks fail on `.exe/.dll/.dat/.fpk/.fpkd/.pak/.arc` files. ADR 0025 permits game-derived runtime data to be built locally from the player's own installation; that output must stay on that PC and must never be uploaded, hosted or committed.
2. **Clean room** ([HP-POL-003](docs/guides/HP-POL-003-clean-room-and-ip.md)): never copy, port or mechanically translate source code from other mods or projects (Infinite Heaven, Dynamite, DDT, SaveMGO, and so on). Public behavior and architecture may be independently described in our own words with source attribution; code is not reused unless its licence is approved. Third-party components actually used are listed, with their licence, in `THIRD_PARTY_NOTICES.md`.
3. **Nothing touches Konami's online services**: no MGO, no FOB, no anti-cheat, no Konami servers. The loader must stay dormant unless the process is `mgsvtpp.exe`.
4. **Secrets never pass through an agent.** Never ask for, store, print or commit tokens, passwords, client secrets or private keys. The owner types them on their own machine (`read -s`, `wrangler secret put`, GitHub secrets). Private signing keys stay on the owner's machine.
5. **Tester data:** reports may hold crash dumps (game memory). Analyse only: never commit dumps, and delete local copies when done. Public write-ups carry no IP addresses, no full Steam IDs (mask as `7656...1234`), no home folders or user names.
6. **Nothing public without the lead's approval.** Pre-releases of Workbench builds are approved.
7. **No generative-AI art.** Brand art is made by hand or in code.
8. **No force pushes**, and nobody pushes to `main`.

## How changes are made
- **Talk, verify, green light, then build.** For new features, describe the plan and wait for the lead's "go". Bug fixes and requested docs can go straight ahead.
- **One pull request per change**; merge (squash) when every check passes. Branch from `main`.
- Commits: author `TrueMan <trueman.truetown@gmail.com>`. Keep the AI attribution trailer (for Claude: `Co-Authored-By: Claude … <noreply@anthropic.com>`). Never add private AI chat/session URLs, session IDs or hosted artifact links to commit messages, pull request descriptions, issues or repository files. Never remove an AI tool's attribution trailer on purpose ([HP-POL-002](docs/guides/HP-POL-002-ai-use-policy.md)). Contributors outside the lead sign off (`git commit -s`, see [CONTRIBUTING.md](CONTRIBUTING.md)).
- PR descriptions may credit the AI tool by name, but must never include a private session link or hosted artifact URL.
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

## Tiers (versions)
- Name format `Tier N-X` (ADR 0026). `N` is the main action; a higher `N` means features were added. `X` is a sub-step or variant (`Bronze 1-A`, `Bronze 1-B`).
- A letter suffix on the same number is a hotfix or adjustment (`Bronze 1-A-a`). A letter alone adds no feature.
- The word "probe" is retired for new builds, tools and documents. Old `7-1A`-style builds keep their names as history.
- The Workbench version lives in `workbench/Cargo.toml` (minor for features, patch for fixes). `PROBE` in `workbench/src/core.rs` holds the current tier name.
- The loader version: bump `JO_VERSION` in `loader.cpp` and `LOADER_VERSION` in `core.rs`, and add the previous loader's hash to `KNOWN_JO_LOADERS`.
- The work plan for the current tier is `docs/work-orders/bronze-1a.md`.

## Writing style
Plain, concise, informative English for a non-native reader: short sentences, no jargon without a gloss, tables for comparisons. The lead prefers tidy, compressed conversations. Terminal instructions for the lead: one complete command block that covers the whole process and checks each step.

## Website releases (other repository)
In `joint-operations-web`: a `CHANGELOG.md` entry, the version in `site/data/config.json`, and a contract (module `web`). The website's look is fixed: do not restyle it without being asked.
