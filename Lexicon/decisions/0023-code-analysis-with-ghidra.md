# 0023: Our own route to a second player, with code analysis in Ghidra
Status: Accepted · Date: 2026-12-05 · Deciders: project lead · Point 3 amended by [0044](0044-ghidra-mcp-local-analysis.md)

## Context
The probes (test runs 1–15) watch the game from outside: memory that changes, threads, saves, the link. To show a second player we need to know how the game's code moves and creates the player, and that cannot be watched; it has to be read.

Another MGSV co-op mod shows two players by switching on the game's online FOB mode in normal missions. It runs through the online FOB path with its own replacement for Konami's server, asks players to roll back the game version, inherits FOB's PvP rules, and stops at 2 players. Its author used a debug version of the game with function names.

## Decision
1. **Our own route.** Our link over Steam, our reading of the player's state, and a second player created locally by the engine and driven by the partner's data. Nothing goes through Konami's online services (rule 3), so FOB's online path is not used.
2. **Code analysis with Ghidra.** The lead (and later contributors) analyse the retail `mgsvtpp.exe` 1.0.15.4 with Ghidra, on their own computers, starting from what the probes found (the position, the area number, the frame counter) and the names the exe keeps as text.
3. **What stays local.** The exe, Ghidra projects and anything decompiled stay on the analyst's computer. Decompiled code is never committed, published, or pasted into chat, Discord or issues (rule 1).
4. **What is shared: facts.** Addresses, what a function does in plain words, which addresses it reads and writes, call order, structure layouts as field lists ("+0x40: position, three floats"). Facts go into `research/` like probe findings.
5. **No debug build.** The leaked internal version of the game is not downloaded, held or used. Public write-ups and wikis count as public facts.
6. **Learning from other mods, clean room.** Their code may be read to learn facts (what the game needs, where). Whoever reads it writes plain-language notes without code; the implementation is written from the notes, not from their code. Their code is not copied, ported or paraphrased (HP-POL-003).
7. **Writing into the game needs its own green light.** The first hooks (our code running at points in the game's code) come with Probe 7, approved separately.

## Consequences
- The road to a first meeting is longer than through FOB, but there is no PvP layer underneath, no online dependency, no game rollback, and no 2-player limit by design.
- Analysis speed depends on people with Ghidra; findings flow to the agent as facts, so each question is a round trip.
- Every finding is checked by a probe before code relies on it.

## Alternatives considered
- **FOB's online two-player path:** fastest to a first meeting, but it touches Konami's online systems and carries FOB's limits. Rejected.
- **Using the debug build:** faster analysis, but holding a Konami file we have no right to, and tainted findings. Rejected.
- **Probes only, no code analysis:** cannot reach creating a character. Not enough.
