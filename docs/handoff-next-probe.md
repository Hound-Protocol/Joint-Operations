# Handoff: picking up the next probe

Written 2026-12-07 so any agent (for example NexusX) can continue if a session runs out of tokens. Read this file, then CLAUDE.md, then the files it names.

## 1. Where we are
- Goal: a second playable character, then up to 16 players.
- The probing phase is still on. Nothing is playable yet.
- The plan changed to the DDT-style local build (ADR 0025, status **Proposed**). Until the lead accepts it, CLAUDE.md hard rule 1 and HP-POL-003 section 2 still apply: no game-derived data in our repository, releases or chat.
- Latest published probe: Probe 7-1A (`probe-7-1a-v0.24.1`), loader 0.17.1, Workbench 0.24.1.

## 2. Open decisions (lead decides)
| Question | Where it stands |
|---|---|
| Accept the DDT-style local build (ADR 0025)? | Proposed. Needed before any public change to the rule or the website. |
| Second player through FOB, or through mission-data declaration? | Open. FOB is online, so it needs a local stand-in and its own record. Mission-data route is offline. |
| Lab-only offline "declare" attempt for Probe 7-2A | Needs its own record and the lead's go. |
| Per-copy declared player count | Unknown. It may block 16 players. |
| Legal opinion on local builds | Not obtained. Get one before any public release of the local-build step. |

## 3. Files and branches
- `research/partner-player-log.md`: fact table with confidence and sources, open questions, draft Probe 7-2A.
- `research/prior-art/` on branch `research/partner-player-findings`: Diamond Dogs Sandbox, Diamond Dogs Together, V Framework notes.
- PR #163 (docs only, open, not merged) holds those notes.
- Branch `docs/ddt-style-local-build`: ADR 0025, README row, HP-POL-003 note, this handoff.
- `research/legal-landscape.md`: desk research, not legal advice.

## 4. Next probe: 7-2A (draft, not approved)
1. Read-only count of player-class objects in the running game.
2. Read-only list of mission entries that declare a player.
3. Lab-only, offline attempt to declare a second player. Only on the owner's machine, with its own record and the lead's go.

Do not start step 3 before the lead accepts the decision record for it.

## 5. Rules to keep
- Talk, verify, get the lead's "go", then build. Bug fixes and docs can go straight ahead.
- Read DDT, Dynamite and Sandbox to learn. Copy no code. The local-build design is ours, informed by DDT (credited). Dynamite's format is not used because of its licence.
- No Konami online services. No secrets pass through an agent.
- One PR per change, branch from `main`, squash merge after checks, no force pushes.
- Every notable change gets a line under `## Unreleased` in `CHANGELOG.md`.
- Commit author `TrueMan <trueman.truetown@gmail.com>`, with the agent trailers.

## 6. Before you start
1. `git fetch && git status`, then check the open PRs.
2. Read `docs/decisions/README.md` for the current status of 0025.
3. Read `research/partner-player-log.md` for the open facts.
4. Ask the lead for the "go" before any build step for 7-2A.
