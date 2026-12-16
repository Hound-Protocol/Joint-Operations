# Pre-development plan

Status: Historical foundation-gate record · Updated: 2026-12-16 · Owner: project lead

> This document records the original foundation and Bronze feasibility gates. Bronze 1 is historical; the active release line is **Silver 1 (BETA)** and the current two-player co-op baseline is playable. Use the [Roadmap](../ROADMAP.md) and [Current status & Priority 1](current-status.md) for active delivery priorities. The Bronze work order remains historical engineering evidence, not the current release plan.

This record tracks the project foundations and the gates that still matter before a player-facing release. It links to the detailed documents rather than repeating them.

## 1. Where we stand
| Area | State |
|---|---|
| Goal and scope | Current playable beta: two-player online co-op in Mother Base and Afghanistan/Africa free roam. Up to 16 players remains a long-term target, not demonstrated capacity. Full campaign co-op is not complete ([ADR 0001](decisions/0001-multiplayer-scope.md), [Current status](current-status.md)) |
| Team and name | Hound Protocol, an open-source, non-commercial community; contract-based contribution, departments and keycards ([governance](https://github.com/Hound-Protocol/hound-protocol-web/blob/main/Lexicon/governance.md)). Critical seats wait for a playable prototype |
| Repository and website | Public repository, website live on GitHub Pages, releases published automatically, CI in three browser engines |
| Research | Desk research done for engine, modding tools, Steam, Proton, law, funding, prior art and the enemy AI ([research index](../research/README.md)) |
| Architecture | Drafted, with two candidate strategies ([ADR 0002](decisions/0002-integration-strategy.md)) |
| Legal | License chosen (GPL-3.0 with a Steamworks and MGSV permission, [ADR 0005](decisions/0005-license.md)); Steam App ID position still open, a gate |
| Code | The Silver player runtime and launcher are in the DDT-derived runtime tree; the earlier native C++ Bronze loader and Rust Workbench remain in the repository as historical tooling. A real two-PC Steam test recorded partner movement, event delivery and selected world-state synchronization on 2026-12-15. |

## 2. Gates before development
The project has moved beyond pre-development and Bronze feasibility. The remaining items below are historical foundation, legal, platform and scale gates; the active Silver delivery sequence is governed by the [Roadmap](../ROADMAP.md) and [Current status & Priority 1](current-status.md).

### G1 Legal and license
- [x] Choose the license ([ADR 0005](decisions/0005-license.md)); replace the LICENSE placeholder with the full text
- [ ] Record the Steam App ID position in `legal.md` (using the game's own App ID from inside the process; see `research/steam-networking.md`)
- [ ] Optional but recommended: ask Valve support how in-process mods may use a game's Steam networking
- [x] Decide money: **the project takes no donations** ([ADR 0039](decisions/0039-no-donations.md), which replaces ADR 0010)
- [ ] Decide whether to get a legal opinion before public releases
- [ ] Confirm the repository stays public (it is public now; docs no longer assume private)

### G2 People and governance
- [ ] At least two holders for each critical seat: GitHub owner, Discord admin, release signer ([governance](https://github.com/Hound-Protocol/hound-protocol-web/blob/main/Lexicon/governance.md)). **Deferred:** critical seats are filled once there is a playable prototype (project lead, 2026-10-23); until then the project lead holds them
- [ ] A **human** technical lead who can approve merges and releases (Claude is an AI agent, a tool, and cannot hold accounts or accountability)
- [ ] Minimum crew to start Phase 1: one reverse engineer (C++, x64), one networking developer, one Windows tester, one Linux and Proton tester
- [ ] Code of conduct and security policy adopted (`CODE_OF_CONDUCT.md`, `SECURITY.md`)

### G3 Test environment and toolchain
- [ ] Pin game build **1.0.15.4** (record the executable's SHA-256 in `research/environment.md`)
- [ ] Windows rig and Linux/Proton rig documented and reproducible (R1)
- [x] Bronze toolchain chosen: native C++ loader built with MinGW-w64 and Rust Workbench; no Lua layer in Bronze (ADR 0027). Broader scripting/API decisions remain deferred.
- [ ] Two Steam accounts that own MGSV, for real multiplayer tests
- [ ] Separate save handling, so testers never risk their normal saves

### G4 Phase 1 research results
All items in the [Phase 1 research plan](phase1-research-plan.md). The ones that decide the project:
- [ ] **R12** Engine session spike: can 3 or more players join one session? Result decides [ADR 0002](decisions/0002-integration-strategy.md)
- [x] **R13 partial:** Steam Networking Messages are reachable and have been used in two-PC link tests; Steam Networking Sockets remains a proposed transport pending its own rig test (ADRs 0003 and 0018).
- [ ] **R2** Loader path, including IHHook plugin loading; decides [ADR 0004](decisions/0004-loader.md)
- [ ] **R4** State inventory: every single-player system ranked by cost to make multiplayer-aware

### G5 Infrastructure
- [ ] Apply the [GitHub setup checklist](github-setup.md): merge pull request #1 (squash), repository details, Pages, security settings, organization two-factor
- [x] A `main` ruleset requires pull requests and CI; verify the exact required check names whenever the ruleset changes.
- [x] CI checks for pull requests: data files, site script, doc links, no game files, single-file build (`.github/workflows/checks.yml`)
- [ ] CI later: build and sign binaries
- [x] Discord server built from [the blueprint](discord.md)

## 3. Sequence
Steps in order. Steps on the same line can run in parallel.

1. **Done:** repository public, Pages live, license and funding stance decided, and branch-protection ruleset applied (G1, G5). The exact required check set should be periodically verified.
2. **Recruit:** open Discord and publish the recruiting post (G2). Critical seats wait for a playable prototype.
3. **Environment:** maintain the pinned build and reproducible Windows/Proton test environments; finish the outstanding environment record and second-account requirement (G3).
4. **Bronze engineering:** follow the gated sequence in `Lexicon/work-orders/bronze-1a.md`; do not reopen accepted Bronze scope or versioning decisions without the lead.
5. **Update evidence:** revise the architecture, risk register and research records only when runtime evidence changes a finding.
6. **Release readiness:** close legal, platform, quality and staffing gates before any player-facing release.

## 4. Remaining decisions and release gates
| Item | Status | Reference |
|---|---|---|
| Steam App ID 287700 and public-use position | Open; release blocker | `Lexicon/legal.md`, R10, contract C14 |
| Written legal review of local game-derived data build | Not obtained; required before public release of that feature | ADR 0025, HP-POL-003 |
| Steam Networking Sockets versus current Messages path | Proposed; Messages currently works, Sockets not validated | ADRs 0003 and 0018 |
| Integration strategy for scale beyond two players | Open; not a Bronze blocker | ADR 0002, R12 |
| Human technical delegate and critical seat coverage | Deferred until playable prototype | Hound Protocol governance |

## 5. Biggest risks
Full list in the [risk register](risk-register.md). The top three:
1. Sessions beyond two players may not be possible with the engine's layer (R12 answers this).
2. Steam App ID use may not be allowed for a public release (G1).
3. Not enough contributors with reverse-engineering skills (G2).

## 6. Current source of truth
- Historical Bronze implementation and gates: `Lexicon/work-orders/bronze-1a.md`.
- Active Silver player/runtime status and delivery priorities: `Lexicon/current-status.md`.
- Native Player2 proof, two-PC acceptance and runtime gates: `Lexicon/engineering/JO-POC-01/`.
- Networking implementation and open protocol work: `Lexicon/packline.md`.
- Cross-project sequence: `ROADMAP.md`.
- Legal and platform blockers: `Lexicon/legal.md` and `Lexicon/risk-register.md`.
