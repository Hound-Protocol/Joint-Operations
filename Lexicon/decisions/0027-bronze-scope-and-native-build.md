# 0027: Bronze 1 scope and native build
Status: Accepted · Date: 2026-12-08 · Deciders: project lead · Point 4 replaced by [0033](0033-lua-allowed.md), point 6 amended by [0041](0041-continue-ddt.md)

## Context
ADR 0026 sets the tiers. ADR 0028 names the first Bronze version **Bronze 1 (ALPHA)**; **Bronze 1-A** is a hotfix, not the initial build name. Bronze is where two players work. The project needs one agreed scope and one architecture before the build starts. Packline (Lexicon/packline.md) is the networking design we build on.

## Decision
1. **Bronze 1 goal:** two players in open free roam, each with a character the other can see and move, everything synchronised and working reliably. Silver (more players) does not start until this passes.
2. **Mission order:** open free roam first, then missions.
3. **Pairing:** a player taps F9 to connect to a linked Steam ID. The second character then appears at the known coordinates.
4. **Native build, no Lua layer in Bronze.** The loader owns the hooks, the transport (Packline), the HUD and the logs. A Lua layer is only added later if a mission script needs one.
5. **Packline is the networking layer,** built to Lexicon/packline.md (host authority, one host with clients, three lanes).
6. **Dependencies:** no Infinite Heaven or Dynamite code in the release. MIT pieces may be bundled with credit.
7. **Bundle:** our own packages are installed automatically, with no manual steps. Game-derived data is built on each player's PC under ADR 0025.
8. **Workbench and HUD:** the reshape in the Bronze plan (removals listed there). Probe-specific routines for camera finding are removed.

## Consequences
- Probe-specific tools for finding the camera are retired from the Workbench and HUD.
- Bronze complete = a two-machine free-roam test of 60 minutes with no unexplained desync, passed by the project lead.
- Each step in the Bronze plan is gated; no step starts before the previous gate is passed.

## Alternatives considered
- **Lua layer from the start:** adds a runtime and a second debugging path before we need one. Rejected for Bronze.
- **Missions first:** depends on mission scripts we haven't audited. Rejected in favour of free roam.
