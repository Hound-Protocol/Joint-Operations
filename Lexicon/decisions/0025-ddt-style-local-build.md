# 0025: Game-derived data is built on each player's own PC, never hosted by us
Status: Accepted · Date: 2026-12-07 · Deciders: project lead · Point 3 amended by [0040](0040-ddt-reuse-with-authors-permission.md)

## Context
Until now our rules (CLAUDE.md hard rule 1, HP-POL-003 section 2) say that nothing derived from game files may sit in our repository, issues, Discord or releases. The plan for the second player needs game-derived data: mission data packs and declarations that the game reads. Under the old rule we could not ship them, so the plan had no clear route to a working build.

Other projects already work this way. Diamond Dogs Together (DDT) for MGSV 1.0.15.4 does not host game-derived data. Its runtime archive is built on the player's own PC from that player's installed game files, plus its own packages. DDT also carries two controller packages derived from Dynamite (unknown321, GPLv3 with Commons Clause). Dynamite is a 2-player co-op mod. DDT credits it in its third-party notices file.

Desk research (research/legal-landscape.md) says the risk drops when we stay a mod, never distribute game assets, keep away from Konami's online services, and keep the unofficial disclaimer. It is not legal advice. No lawyer has reviewed this decision.

## Decision
1. **Our release contains no game-derived data.** Nothing in the repository, releases, issues, Discord or the website carries game files, extracted or converted assets, or anything built from them.
2. **The launcher builds game-derived data locally.** It reads the player's own installed game and combines it with our own packages. The build runs on the player's PC. Nothing derived from the game is uploaded or downloaded from us.
3. **The design is ours, built on what we learned from DDT.** We studied how DDT works: a partner runs as a second player instance, driven by remote input, and the runtime data is built on the player's PC. We wrote our own build and our own code from that understanding. No code is copied or ported from DDT.
   - **Dynamite's format is not used.** DDT's controller packages come from Dynamite (GPLv3 with Commons Clause). That licence does not fit our terms, so we do not reuse its format or packages. Dynamite is read for understanding only.
   - Anything we do reuse must be under a licence we can accept (HP-POL-003 section 3), kept with its licence and credited. Commons Clause code is read only.
4. **Our own build tools may be used on the player's machine.** Tools with closed or unclear licences (for example FoxBrowser) are used only on the developer's own machine and are never distributed.
5. **No Konami online services.** ADR 0006 stays in force. Nothing in this model touches MGO, FOB, anti-cheat or Konami servers.
6. **In force once accepted (project lead, 2026-12-08).** CLAUDE.md hard rule 1 and HP-POL-003 section 2 are to be updated to match in a follow-up change. Until that change lands, the old wording still reads as the rule; this record governs the local-build model.

## Provenance
DDT and Dynamite are credited as prior art in research/prior-art/. The research notes record what we read and when. This record does not claim the approach was discovered independently; it is our design, informed by DDT.

## Consequences
- Probes and the Workbench can carry our own packages and scripts. Game-derived output is produced on the tester's machine only.
- Every build step that touches game files must run locally. The Workbench must say so to testers, and must not store that output in our releases.
- The website's policy text waits for acceptance. Until then the site says nothing new.
- Each player needs their own legal copy of the game (HP-POL-003 section 2 already says so).
- A legal opinion is still wanted before any public release of the launcher's local-build step. It is not a blocker for research or probes on the owner's machine.

## Alternatives considered
- **Keep the old rule and host nothing:** safest on paper, but leaves the second-player plan without a delivery route.
- **Host game-derived packages (JOPACK) on GitHub:** simplest for players, but conflicts with hard rule 1 and with how DDT avoids it. Rejected for now.
- **Build on the Dynamite code directly:** rejected. Dynamite's licence includes Commons Clause, which we cannot accept, and clean-room policy forbids copying.
