# Handoff: Bronze 1 (ALPHA)

Written 2026-12-08 so any agent (for example NexusX) can continue if a session runs out of tokens. It replaces the old probe handoff. Read this file, then `CLAUDE.md`, then `docs/work-orders/bronze-1a.md`.

## 1. Where we are
- Goal: two players in open free roam (Bronze 1, ALPHA), then up to 16 players.
- Probes are retired. Do not write new probe kits or probe names.
- Decisions accepted: ADR 0025 (local build), 0026 (tiers, amended by 0028), 0027 (Bronze scope, native build), 0028 (stage labels: Bronze ALPHA, Silver BETA, Platinum PRE-RELEASE, Release RELEASE; number = version, letter = hotfix; tags `bronze-1`, `bronze-1a`).
- The work order (`docs/work-orders/bronze-1a.md`) is the plan. Its section 2 has the status table, and section 3 lists decisions that must not be reopened without the lead.
- Latest published build with the old name: Probe 7-1A (`probe-7-1a-v0.24.1`), loader 0.17.1, Workbench 0.24.1. It keeps its name as history.

## 2. Open items (lead decides unless noted)
| Item | Where it stands |
|---|---|
| Approve S1 (version, labels, tags) | Ready. The tag scheme is decided (ADR 0028). The first draft is stashed on `chore/bronze-1a-naming` |
| Approve S2 (ADR 0025 follow-ups) | PR #167 open |
| Merge PR #165 (ADR 0025 to 0028) | Open. Lead merges. This handoff's PR depends on it |
| Route scan in Bronze (S5a) | Agreed by the lead: read only, off by default, ships in Bronze builds. Needs the lead's go to write the code |
| Second character route | Primary: TppPlayer2 object, checked by the route scan. Plan B: reserve soldiers under remote control. 16 players later |
| "Contributor standing" workflow | Fails with `startup_failure` on every PR. Not diagnosed: the Actions API is blocked here. The owner should read a failed run on GitHub |
| Legal opinion on the local build | Not obtained. Needed before any public release of the local-build step |

## 3. Rules to keep
- Talk, verify, get the lead's "go", then build. Bug fixes and docs can go straight ahead.
- Read DDT, Dynamite and Sandbox to learn. Copy no code. The local-build design is ours, informed by DDT (credited).
- Do not use the Infinite Heaven repository or any extracted game archive for Bronze. Its local clone is read only and should be deleted.
- No Konami online services. No secrets pass through an agent.
- One PR per change. Branch from `main`. Squash merge after checks. No force pushes.
- Every notable change gets a line under `## Unreleased` in `CHANGELOG.md`.
- Commit author `TrueMan <trueman.truetown@gmail.com>`, with the agent trailers.

## 4. Before you start
1. `git fetch && git status`, then check the open PRs with REST: `gh api repos/Hound-Protocol/Joint-Operations/pulls`. GraphQL is blocked here.
2. Read section 2 of the work order for the current gate.
3. Ask the lead for the "go" before any step whose gate is open.
