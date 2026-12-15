# 0041: Joint Operations builds on Diamond Dogs Together
Status: Accepted · Date: 2026-12-15 · Deciders: project lead · Amends 0027 (point 6), 0040 (point 2) and HP-POL-003 section 3

## Context
Diamond Dogs Together (DDT) is an MGSV 1.0.15.4 co-op mod by Taylor (GitHub `TrollTaylor`). He no longer maintains it. His repository says so and points people to this project. On 2026-12-15 he added a GPL-3.0 licence file (upstream commit `3a03cec1`) and told the lead that we may take the code and keep working on it. The lead holds the messages (see ADR 0040).

DDT is far ahead of our own code on the second player. It is about 740 source files. About 30 of them are marked in its own notices as adapted from Dynamite (unknown321) or tpp-mod.

ADR 0027 point 6 and ADR 0040 point 2 kept all Dynamite-derived parts out. The lead has now decided that the project builds on DDT as a whole, under its own name.

## Decision
1. **Joint Operations stays Joint Operations,** with our own name, logo and symbols. DDT's name, emblem and branding are not used. We adopt the code of the whole DDT repository, finish it and maintain it as ours, with credit. The project organisation (policies, documents, roadmap, website) is written around that.
2. **No file is left out for provenance reasons.** Files adapted from Dynamite and tpp-mod come in with their upstream licence text, their source revision and a mark in `THIRD_PARTY_NOTICES.md`. We keep every original notice and credit.
3. **Credit.** Taylor, unknown321 (Dynamite), the tpp-mod authors and every other upstream author are credited in `CREDITS.md`, the README and the website. Dynamite has its own page there.
4. **Licences stay per file.** Our own code remains GPL-3.0-only with the additional permission in `LICENSING.md`. Dynamite-derived files keep GPLv3 with the Commons Clause as received: they may not be sold. We take no donations (ADR 0039) and sell nothing. Nobody may sell a build that contains them. No lawyer has reviewed this; ADR 0025 already requires a legal opinion before a public release.
5. **Hard rules still win over provenance.** Code that touches Konami's online services, sets `S_IS_ONLINE`, fakes a session, or acts on FOB, MGO or anti-cheat paths in a way ADR 0006, 0033, 0034 or 0036 forbid is not built or enabled, whoever wrote it. Such files stay in the tree, marked "not enabled", until a review passes and the lead gives an explicit go. Every state-changing game call still needs the lead's go after a reviewed plan with a way back.
6. **Import as a snapshot in small pull requests,** each with a contract, a source commit and a line in `THIRD_PARTY_NOTICES.md`. Taylor's git history is not merged; the notices name his commit and the README names him.
7. **Our HUD and Packline stay.** DDT parts are adopted where they fill a gap or are better. Overlaps are settled in the import plan, one at a time, with host tests first.
8. **Everything else stays:** no game files (ADR 0025), nothing public without the lead's approval, no generative-AI art, no force pushes.

## Consequences
- The clean-room rule now applies to every project except DDT, Dynamite and tpp-mod. Infinite Heaven, SaveMGO and others stay read only unless their licence allows reuse.
- `CLAUDE.md`, HP-POL-003, the README, the roadmap, the notices and the website need updates. This record starts them.
- Our private lab findings (ADR 0038) still go to the lab first.
- The Bronze plan is re-planned against DDT's working two-player route. The lead decides when.

## Alternatives considered
- **Keep Dynamite-derived files out (ADR 0040 point 2):** simpler legally, but leaves DDT unfinished and cannot reproduce its working behaviour. Rejected by the lead.
- **Ask unknown321 for a separate grant first:** good manners, and still planned as a courtesy, but the Commons Clause allows use without selling, so it is not a blocker.
