# 0045: Joint Operations restarts its own runtime and stops building on DDT
Status: Proposed · Date: 2026-12-19 · Deciders: project lead · Supersedes 0041 · Amends 0004 (made the primary route), 0042 (history only)

The lead stated this decision on 2026-12-19 and sharpened point 4 on 2026-12-20 (no copied code, ideas welcome). This text waits for the lead's review.

## Context
ADR 0041 (2026-12-15) adopted Diamond Dogs Together (DDT) as the base of Joint Operations. Silver 1-A to 1-H were built on it. On 2026-12-19 the lead decided to stop building on DDT and to restart the runtime as our own work, from what we know. A project member also reports a small own prototype. IHHook is MIT-licensed, so loading native code through it needs no separate permission.

What we know today:
- DDT, Dynamite and tpp-mod are readable and credited. DDT is GPL-3.0. Dynamite is GPLv3 with the Commons Clause (not for sale).
- IHHook, in both `TinManTex/IHHook` and `kapuragu/IHHook`, shows an MIT licence on its GitHub page (checked 2026-12-19; the licence file text itself is not yet read and pinned). The kapuragu fork (r25) lists 1.0.15.4 support and loading of `.dll` and `.asi` plugins from a `plugins` folder. This is CONFIRMED from its README, not tested by us.
- Our own research and probe records (`research/`, `Lexicon/knowledge-map.md`, the private lab) stay ours.
- The second-body problem that stopped us before DDT is still open without DDT's data route.

## Decision
1. **Restart.** Joint Operations writes its own runtime, hooks and session code, using what we know. DDT is no longer the base of the project. ADR 0041 is superseded.
2. **`ddt/` is frozen, not deleted.** No new features go into `ddt/`. It stays as read-only reference and as the source of Silver 1-A to 1-H. Silver 1-H stays the last DDT-based release. Any change to `ddt/`, including a hotfix, needs the lead's go. Whether to remove it later is a separate decision.
3. **Learn from everything.** Our research, DDT, Dynamite and tpp-mod may be studied. Their ideas, methods and findings may be used, described in our own words, with credit.
4. **No copied code from DDT, Dynamite or tpp-mod in the new tree.** The new runtime lives in its own source folder. Nothing in it is copied, ported, translated or closely paraphrased from DDT, Dynamite or tpp-mod, and it includes no header from `ddt/`. Whoever reads their code writes plain notes first; the implementation is written from the notes, as for any other project (HP-POL-003). A check in CI enforces this: it fails on includes or paths that point into `ddt/` and on long matches against code in `ddt/` and its third-party folders. IHHook (MIT) is the one exception, because it is the loader we build on (point 5). The folder name and the check come in a follow-up pull request.
5. **Loader.** Native code loads as a plugin through IHHook (MIT). Our own `dinput8.dll` proxy is the fallback (ADR 0004). We keep IHHook's copyright and licence notice and pin the exact commit used. Infinite Heaven, the Lua mod, is a separate work and stays read-only. Only one `dinput8.dll` can exist, so the DDT launcher's proxy is not used in new builds.
6. **Nothing else changes.** The hard rules in `CLAUDE.md` stay: no game files (ADR 0025), nothing touches Konami's online services, secrets never pass through an agent, nothing public without the lead's approval, no generative-AI art, no force pushes. The loader stays dormant unless the process is `mgsvtpp.exe`. Every step that touches the game needs the lead's go and a way back.
7. **Credit stays.** Taylor, unknown321, the tpp-mod authors and the IHHook authors remain credited in `CREDITS.md`, for what we used and what we learned.
8. **Packline and our HUD** are Bronze work. Whether each one returns is decided one at a time in the restart plan.

## Consequences
- There is no new playable build until the restart reaches a working second body. Testers keep Silver 1-H meanwhile.
- The second-body problem is again the main blocker. See [the restart plan](../restart-plan.md).
- Files that still say "builds on DDT" need updating in small pull requests: `CLAUDE.md`, `README.md`, `ROADMAP.md`, `Lexicon/current-status.md`, `Lexicon/handoff.md`, `THIRD_PARTY_NOTICES.md`, `CREDITS.md`, the release notes template and the website. The lead decides when. This record starts the work and does not change them.
- The DDT release workflow (`DDT release`) stays as it is until the lead decides otherwise.
- Taylor's permission for `native/archive/third_party/ddt` (ADR 0040) is unchanged.

## Alternatives considered
- **Keep building on DDT (ADR 0041):** fastest way to a playable build. Rejected by the lead.
- **Fork DDT and rewrite it piece by piece:** keeps a working base, but the result stays tied to DDT's design. Not chosen.
- **Adapt DDT code under GPL-3.0 where it fits:** allowed by the licence and faster. Rejected by the lead on 2026-12-20 in favour of our own code and our own design.
- **Own runtime on IHHook, from what we know (chosen).**
