# 0044: Code analysis with Claude Code and a Ghidra MCP server, on the analyst's own PC
Status: Accepted · Date: 2026-12-19 · Deciders: project lead · Amends [0023](0023-code-analysis-with-ghidra.md) point 3

## Context
ADR 0023 point 3 says the exe, Ghidra projects and anything decompiled stay on the analyst's computer, and decompiled code is never pasted into chat. A Ghidra MCP server lets Claude Code, running on that same computer, read functions and decompiled text from the analyst's own Ghidra project. This speeds up the code analysis the restart needs (ADR 0043). A project member (Choom) suggested it and the lead accepted it on 2026-12-19.

Facts (CONFIRMED from the tool's README, 2026-12-19; not yet tested by us): GhidraMCP (`LaurieWired/GhidraMCP`) is Apache-2.0, targets Ghidra 12.1.4, and adds a Ghidra plugin plus a Python bridge that Claude Code registers as an MCP server.

While a session runs, what Claude Code reads from Ghidra is sent to the model service as part of that session. That is a real data path, and this record accepts it for the limits below.

## Decision
1. **Local sessions only.** The analyst runs Claude Code and the Ghidra MCP server on their own PC, against their own legal copy of `mgsvtpp.exe`. The exe and the Ghidra project never leave that PC.
2. **No decompiled text in project channels.** Decompiled code, disassembly dumps and project files are never committed, released, or posted in issues, pull requests, Discord, the website or project documents. This keeps ADR 0023 point 3 and `CLAUDE.md` hard rule 1 for everything except the analyst's own local Claude Code session.
3. **Remote and scheduled agent sessions get no game files.** Cloud sessions, CI and scheduled tasks never receive the exe or a Ghidra project.
4. **What we share is facts,** as in ADR 0023 point 4: addresses, what a function does in plain words, call order, field lists. Exact offsets and unfinished probe notes go to the private lab (ADR 0038). Labels CONFIRMED, OBSERVED, INFERRED, UNKNOWN stay.
5. **Changes inside Ghidra are local.** Renames, comments and structure definitions stay in the analyst's project. Nothing here writes to the running game. Hooks and any game-touching step still need the lead's go (ADR 0023 point 7).
6. **No debug build and no leaked symbols** (ADR 0023 point 5).
7. **Any analyst may use it** on the same terms. Each uses their own PC and copy. The tool and its version are named in the research note that uses it.
8. **Not shipped.** GhidraMCP is a development tool. It is not part of any release or package, so it is not listed in `THIRD_PARTY_NOTICES.md`.

## Consequences
- Analysis gets faster. Findings still need a probe on a real game before code relies on them (ADR 0023 consequences).
- Decompiled text from the analyst's session reaches the model service. This is accepted by the lead for the limits above. No lawyer has reviewed it; ADR 0025 still asks for a legal opinion before a public release.
- `CLAUDE.md` hard rule 1 and HP-POL-003 section 2 should say that local analyst sessions are the one exception. A follow-up pull request does that when the lead asks.
- ADR 0023 point 3 gets a pointer to this record.

## Alternatives considered
- **Keep ADR 0023 point 3 unchanged:** the safest wording, and slower analysis. Rejected by the lead.
- **Analysis only by the analyst, findings relayed to the agent as facts:** the old way. One question per round trip. Kept as the way to share results.
