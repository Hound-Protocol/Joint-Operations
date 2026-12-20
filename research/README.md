# Research

Findings are written in our own words. Sources are recorded with URL and date. No copied third-party code. Each note lists its author, date and the confidence of its claims.

## Index
New second-slot test records are kept in a private lab until the milestone ships ([ADR 0038](../Lexicon/decisions/0038-private-lab.md)); seven earlier ones here are now stubs with a public summary.

| Note | Topic | Status |
|---|---|---|
| [game-and-engine.md](game-and-engine.md) | MGSV build, Fox Engine, Lua, engine multiplayer capability | Desk research |
| [launch-and-second-player.md](launch-and-second-player.md) | How the game starts, where our code runs, where a second player can come in (R2, R3 desk part) | Desk research, rig tests planned |
| [native-player2-architecture.md](native-player2-architecture.md) | Retail TPP Player2 subsystem, FOX2 variants, native lifecycle, session/camera leads and unresolved capacity | Static analysis consolidated; runtime proof open |
| [player2-input-and-identity.md](player2-input-and-identity.md) | TppPlayerPad / Quark adapter chain, PlayerInfo identity and independent input questions | Static analysis consolidated; independent input unproven |
| [reserve-soldier-pool.md](reserve-soldier-pool.md) | Infinite Heaven reserve soldier counts, locator resources, CP reuse and online guard | IH archive analysis; clean-retail comparison open |
| [state-inventory.md](state-inventory.md) | What a session must keep in sync, by owner and priority (R4 draft) | Draft; runtime ownership and cost measurements open |
| [modding-ecosystem.md](modding-ecosystem.md) | Infinite Heaven, IHHook, SnakeBite, loading native code | Desk research |
| [steam-networking.md](steam-networking.md) | Steam networking APIs, relay, lobbies, App ID, matchmaking | Desk research |
| [steam-networking-api.md](steam-networking-api.md) | Steam Networking Messages or Sockets for a host-authoritative session (R7 desk part), informs ADR 0018 | Messages path used by Bronze; Sockets spike remains open |
| [steam-interfaces.md](steam-interfaces.md) | Reaching current Steam networking from the game's old Steam API (R13) | Messages reachability proven in link tests; Sockets interface test remains open |
| [proton.md](proton.md) | Loading the mod under Linux and Proton, Bazzite notes | Desk research |
| [file-formats-and-tools.md](file-formats-and-tools.md) | Archives, formats, extraction tools, Lua knowns and unknowns | Desk research |
| [legal-landscape.md](legal-landscape.md) | EU reverse-engineering law, Konami, license conflicts | Desk research, not legal advice |
| [funding-and-distribution.md](funding-and-distribution.md) | Code signing and releases (the funding part was removed: no donations, ADR 0039) | Desk research |
| [ai-system.md](ai-system.md) | How the enemy AI notices, reports and hunts, and what changes with several players (R15) | Desk research, rig test planned |
| [browser-launch.md](browser-launch.md) | Joining from the website: Steam links, launch arguments, `jointops://` (R14) | Desk research |
| [networking-playbook-summary.md](networking-playbook-summary.md) | Sync models and netcode techniques (R11) | Done |
| [exe-analysis.md](exe-analysis.md) | Facts from Ghidra on the 1.0.15.4 exe: sections, Lua session bindings, switched-off sync starts, leads by name (ADR 0023) | Ongoing |
| [mgo-and-fob-network.md](mgo-and-fob-network.md) | MGO3 and FOB networking: public facts, the 2026 lobby flaw, and a static read of `mgsvmgo.exe` (sections, strings, who references them) | Desk research plus facts from Ghidra |
| [prior-art/dynamite.md](prior-art/dynamite.md) | Study of Dynamite, an existing MGSV multiplayer mod | Done |
| [prior-art/diamond-dogs-together.md](prior-art/diamond-dogs-together.md) | DDT two-player co-op overview and prior-art findings | Desk research |
| [prior-art/diamond-dogs-together-implementation-audit.md](prior-art/diamond-dogs-together-implementation-audit.md) | Native Player2 partner puppet, input isolation, job scheduling, world sync and four-player evidence limits | Source audit complete; JO runtime proof open |
| [prior-art/ddt-docs-second-pass.md](prior-art/ddt-docs-second-pass.md) | Second pass over DDT's docs: independent confirmation, five things to adopt, what is not yet read | Read only; adoption planned |
| [prior-art/ddt-docs-index.md](prior-art/ddt-docs-index.md) | Index of every DDT document: depth read, tag, what we take | Sweep done 2026-12-12 |
| [mgo-vs-tpp-player-systems.md](mgo-vs-tpp-player-systems.md) | Which MGO3 player systems also exist in TPP, and what that means for more players | Static, from our notes |
| [more-than-two-players-theory.md](more-than-two-players-theory.md) | Five-layer theory for three or more players and the test ladder | Theory, nothing built |
| [prior-art/ddt-lessons.md](prior-art/ddt-lessons.md) | DDT lessons: 15 methods, the slot-route decision, the 16-player table | Read only; adoption in progress |
| [prior-art/ddt-offline-route-comparison.md](prior-art/ddt-offline-route-comparison.md) | DDT's offline second-player route (package, Lua switches, realize bits) compared with JO-INV-13 | Desk comparison; unproven on our build |


| [fox2-player2-structural-investigation.md](fox2-player2-structural-investigation.md) | JO-INV-12: retail FOX2 structure, count-field mapping and runtime package-load trace | Count-field mapping confirmed for two supplied pairs; engine semantics and runtime load trace open |
| [fox2-player2-count-evidence-addendum.md](fox2-player2-count-evidence-addendum.md) | JO-INV-12 addendum: reconciles the 2,128-byte and 2,224-byte pairs, FoxKit count mapping and remaining runtime questions | Evidence logged; Ghidra semantics trace next |
| [quark-player2-ownership.md](quark-player2-ownership.md) | JO-INV-13: Quark registration, TppPlayerPad implementation and per-Player2 input ownership | Open; static and runtime ownership proof required |

## Selected dated test-run evidence

| Run | What it records | Evidence boundary |
|---|---|---|
| [2026-12-12 Linux route scan](test-runs/2026-12-12-linux-route-scan.md) | Read-only Bazzite/Proton route scan; the apparent player-like class was inferred to be Camera, and the Player2 manager remained unknown | One run; camera interpretation is static/inferred, not runtime-proven |
| [2026-12-13 Linux manager probe](test-runs/2026-12-13-linux-manager-probe.md) | Public summary of read-only manager-shape differences between free roam and the helicopter screen | Full offsets/field layouts remain in the private lab under ADR 0038; not tested on a second PC |
| [2026-12-19 P1-11 candidate run](test-runs/2026-12-19-p1-11-candidate-run.md) | Two-PC test of `0.15.5+20d61a4`; candidate not accepted, 30010/30020 failed, 30050 not run | Do not infer a Mother Base result or accepted runtime behaviour |

## Template for new notes
Full guide: [HP-GDE-013 Writing Research Notes](../Lexicon/guides/HP-GDE-013-research-notes.md).
```
# Title
Author: · Date: · Game build: · Status:

## Question
## Findings (each with confidence: confirmed / likely / unknown)
## What this means for us
## Sources
```
