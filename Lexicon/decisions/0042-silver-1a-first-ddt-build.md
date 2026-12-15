# 0042: Silver 1-A is the first Joint Operations build on DDT
Status: Accepted · Date: 2026-12-15 · Deciders: project lead

## Context
ADR 0041 made Joint Operations a continuation of Diamond Dogs Together (DDT). The first build of that code compiles and passes most of DDT's own host tests, but nobody has run it in a game yet. The lead wants a download on the website now.

## Decision
1. The first public build is **Silver 1-A** (tag `silver-1a`, stage BETA), published as a pre-release. The lead set this name. It sits in the Silver tier because the DDT base is a beta-level mod, not a Bronze prototype. ADR 0028 is not changed otherwise: later fixes to Silver 1 get the letters 1-B and so on.
2. The release says plainly that it is an untested first test build and tells players to use a copy of the game folder.
3. The release is built by the manual `DDT release` workflow and started by the lead (hard rule 6). It carries the Windows player zip, the GPL source zip and SHA-256 hashes. It contains no game files.
4. Updates come in three kinds: **Major** (Sundays 20:00 to 23:00 Lisbon time, delays announced), **Utility** (any day) and **Hotfix** (as soon as possible).
5. Linux (Proton) is not promised. It may work, but networking may need work.

## Consequences
- The launcher is still named `DiamondDogsTogether.exe` and our HUD and Packline are not merged yet; both come in later fixes.
- The legal opinion that ADR 0025 asks for before a public release has not been done. The lead accepted the release without it.
- The roadmap now has Silver 1 as the active phase.

## Alternatives considered
- **Wait for the first game test:** rejected by the lead.
- **Call the build Bronze 1-B:** rejected by the lead; the DDT base is a beta.
