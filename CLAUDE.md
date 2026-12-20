# CLAUDE.md: working on Joint Operations

Read by Claude Code and other AI agents at the start of every session in this repository. People can read it too: it is the short version of how this project is run. Longer rules live in the documents it links. When they disagree, the linked policy wins.

## The project in one paragraph

**MGSV: Joint Operations** is a fully playable two-player online co-op mod within its currently supported areas for *Metal Gear Solid V: The Phantom Pain* (PC, build 1.0.15.4). Current supported play areas are Mother Base, Afghanistan free roam and Africa free roam. The latest published beta is **Silver 1-H** (published 2026-12-19 as a pre-release/nightly). The 1-H notes identify several changes that were not run in-game before publication. Separately, the two-PC `0.15.5+20d61a4` candidate run on 2026-12-19 was NOT ACCEPTED: no equipment-writer dispatch/write occurred on either PC and no partner weapon was seen in the sampled video; Mother Base mission 30050 was not run. Do not conflate publication with acceptance. A real two-PC Steam test on 2026-12-15 confirmed partner movement, event delivery and selected world-state synchronization. Do not overstate this as complete campaign support, identical enemy AI on both PCs, Linux gameplay acceptance or support for more than two players. The authoritative feature matrix and P1 plan are in `Lexicon/current-status.md`. The current Silver player runtime is in the DDT source tree; `native/loader/` and `workbench/` retain earlier Bronze tooling. It is made by **Hound Protocol**, a non-commercial fan organization. The project lead is **TrueMan** (GitHub `Forge77`). Work is organised in **tiers** (ADR 0026): Bronze (ALPHA), Silver (BETA), Platinum (PRE-RELEASE) and Release. The active milestone is **Silver 1 (BETA)**; suffix letters are hotfixes only. Test findings go into `research/test-runs/`. The website lives in a second repository, `Hound-Protocol/joint-operations-web`, which copies this repository's docs at deploy time.

## Hard rules (never break these)
1. **No game files in project channels.** No Konami executables, archives (`.dat`, `.fpk`, `.fpkd`), extracted assets, fonts or art, and nothing derived from them, in commits, releases, issues, Discord or chat. Checks fail on `.exe/.dll/.dat/.fpk/.fpkd/.pak/.arc` files. ADR 0025 permits game-derived runtime data to be built locally from the player's own installation; that output must stay on that PC and must never be uploaded, hosted or committed.
2. **Clean room** ([HP-POL-003](Lexicon/guides/HP-POL-003-clean-room-and-ip.md)): never copy, port or mechanically translate source code from other mods or projects (Infinite Heaven, SaveMGO, and so on). **Exception ([ADR 0041](Lexicon/decisions/0041-continue-ddt.md)): this project builds on Diamond Dogs Together (DDT), under its own name and symbols.** DDT's code, and the Dynamite and tpp-mod parts inside it, are adopted with their licences and credits kept; a source marked "not enabled" stays off until the hard rules below are met. Public behavior and architecture of other projects may be independently described in our own words with source attribution; their code is not reused unless its licence is approved. Third-party components actually used (including all adopted DDT code) are listed, with their licence, in `THIRD_PARTY_NOTICES.md`.
3. **Nothing touches Konami's online services**: no MGO, no FOB, no anti-cheat, no Konami servers. The loader must stay dormant unless the process is `mgsvtpp.exe`.
4. **Secrets never pass through an agent.** Never ask for, store, print or commit tokens, passwords, client secrets or private keys. The owner types them on their own machine (`read -s`, `wrangler secret put`, GitHub secrets). Private signing keys stay on the owner's machine.
5. **Tester data:** reports may hold crash dumps (game memory). Analyse only: never commit dumps, and delete local copies when done. Public write-ups carry no IP addresses, no full Steam IDs (mask as `7656...1234`), no home folders or user names.
6. **Nothing public without the lead's approval.** Pre-releases of Workbench builds are approved.
7. **No generative-AI art.** Brand art is made by hand or in code.
8. **No force pushes**, and nobody pushes to `main`.

## How changes are made
- **We are AI-assisted, not vibecoded** ([HP-POL-002 section 1a](Lexicon/guides/HP-POL-002-ai-use-policy.md#1a-ai-assisted-not-vibecoded)). Agents: label every claim (CONFIRMED, OBSERVED, INFERRED, UNKNOWN), test on the host first, keep every game-touching step small and reversible, and say plainly what has not run live. Never present a plan or a guess as a result.
- **Talk, verify, green light, then build.** For new features, describe the plan and wait for the lead's "go". Bug fixes and requested docs can go straight ahead.
- **One pull request per change**; merge (squash) when every check passes. Branch from `main`.
- Commits: author `TrueMan <trueman.truetown@gmail.com>`. Keep the AI attribution trailer (for Claude: `Co-Authored-By: Claude … <noreply@anthropic.com>`). Never add private AI chat/session URLs, session IDs or hosted artifact links to commit messages, pull request descriptions, issues or repository files. Never remove an AI tool's attribution trailer on purpose ([HP-POL-002](Lexicon/guides/HP-POL-002-ai-use-policy.md)). Contributors outside the lead sign off (`git commit -s`, see [CONTRIBUTING.md](CONTRIBUTING.md)).
- PR descriptions may credit the AI tool by name, but must never include a private session link or hosted artifact URL.
- Every notable change gets a line under `## Unreleased` in `CHANGELOG.md`.
- Work is tracked as **contracts**: `python3 tools/work.py add|start|done … --login Forge77 --agent Claude` (modules: launcher, hooks, session, net, modapi, lobby, web, docs, testing, legal). Contracts also appear on Trello (*JO Operations* board, Hound Protocol workspace).
- **Private lab (ADR 0038):** new second-slot test records, exact offsets and unfinished probe code go to the private repository `Hound-Protocol/joint-operations-lab`, not to this one, until the milestone ships. Public changelog and contract lines say what we learned, without offsets or field layouts. The manager probe and watch code also lives there now (`loader-overlay/`); public `main` has stubs. Read the lab's CLAUDE.md when working there.
- Decisions that change direction get a record in `Lexicon/decisions/` (next number after the highest) and a row in its README.

## Repository map

| Path | What it is |
|---|---|
| `ddt/` | Current Silver player runtime, launcher, tests and inherited gameplay/world-sync engineering records. Read `ddt/IMPORT.md` before changing it. Preserve upstream notices, hard rules and experimental gates. Confirm exact binary provenance before claiming a source change is included in a player release. |
| `ddt/native/launcher/` | Silver launcher source for Windows and native Linux packages. See current release notes and the import record. |
| `ddt/lua/coop/` and `ddt/native/` | Inherited gameplay, synchronization, session and vehicle/companion implementation. Check the current status matrix and detailed engineering records before editing. |
| `native/loader/` | Earlier Bronze C++ loader with Packline, session handshake, JOIN/LEAVE and diagnostic work. Historical reference, not the current Silver player runtime. |
| `native/archive/` | `jo-arc`, read-only archive tool (QAR v1, FPK/FPKD, FOX2). `third_party/ddt/` holds code adapted from DDT with its author's permission (ADR 0040). Build and test: `native/archive/build.sh`. |
| `native/xinput/` | Earlier XInput diagnostic stand-in. Historical Bronze tooling. |
| `native/linktest/` | Earlier Workbench connection test. Historical Bronze tooling. |
| `workbench/` | Earlier Rust JO_Workbench 0.29.0 for the Bronze loader and diagnostics. Historical tooling, not the current Silver player launcher. |
| `Lexicon/current-status.md` | Authoritative playable-scope summary, evidence boundaries and Priority 1 acceptance plan. |
| `Lexicon/handoff.md` | Current engineering handoff for Silver 1 (BETA). |
| `research/` | Sourced findings in our own words. `test-runs/` holds dated tester evidence; distinguish live two-PC tests from one-PC/two-copy and hidden-worker runs. |
| `Lexicon/` | Project documentation: architecture, decisions, guides, policies, privacy, sign-in and contracts. |
| `data/` | JSON the website and tools read (contracts, docs index, records). |
| `tools/` | Python tools: work/contract tools, release tools, link checks, Discord setup and research/report utilities. |
| `.github/workflows/` | CI workflows, release packaging, templates and contributor standing automation. |

## Checks to run before a PR
```bash
python3 tools/check_links.py && python3 tools/guides_index.py --check && python3 tools/contracts_md.py --check && python3 tools/spdx_headers.py --check
native/loader/build.sh && native/linktest/build.sh && native/xinput/build.sh   # needs g++-mingw-w64-x86-64
(cd workbench && cargo test --release && cargo build --release --target x86_64-pc-windows-gnu)
```
The legacy Bronze loader, XInput stand-in, link test and Workbench are retained as archived/manual-buildable diagnostic tooling under [ADR 0043](Lexicon/decisions/0043-retain-bronze-tools.md); they are not the Silver player runtime. The manual `Workbench` Actions workflow (`workflow_dispatch`) builds JO_Workbench and the Bronze loader, LinkTest and XInput stand-in, then checks the native binaries for reproducible hashes. The separate manual DDT release workflow builds the current Silver runtime and launcher; it does not build the Bronze tools. Pull requests run the short repository health check (`checks.yml`), so build and test locally before changing these archived paths.

## Tiers (versions)
- The active milestone is **Silver 1 (BETA)**. The latest published beta is **Silver 1-H** (pre-release/nightly); earlier tags Silver 1-A through 1-G remain release history. Bronze 1 (ALPHA) is historical. Updates are Major (Sundays 20:00 to 23:00), Utility or Hotfix. Releases are published by the lead (the `DDT release` workflow); sessions cannot create releases.
- Old `probe-*` releases and `7-1A`-style names remain unchanged as historical records. Do not create new probe releases or probe names.
- The Workbench version lives in `workbench/Cargo.toml` (currently 0.29.0). `PROBE` is a legacy internal identifier; its displayed value follows the tier name.
- The loader version lives in `JO_VERSION` in `native/loader/loader.cpp` (currently 0.20.0); keep `LOADER_VERSION` and `KNOWN_JO_LOADERS` in sync.
- The active plan is `ROADMAP.md` (Phase 2) and `Lexicon/current-status.md` (feature matrix and P1 acceptance). `Lexicon/work-orders/bronze-1a.md` is historical. Read `ddt/IMPORT.md` before touching `ddt/`.

## Writing style
Plain, concise, informative English for a non-native reader: short sentences, no jargon without a gloss, tables for comparisons. The lead prefers tidy, compressed conversations. Terminal instructions for the lead: one complete command block that covers the whole process and checks each step.

## Website releases (other repository)
In `joint-operations-web`: a `CHANGELOG.md` entry, the version in `site/data/config.json`, and a contract (module `web`). The website's look is fixed: do not restyle it without being asked.
