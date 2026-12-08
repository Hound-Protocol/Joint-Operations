# 0026: Versioning by tier: Bronze, Silver, Platinum, Release
Status: Accepted (points 3 and 5 amended by [0028](0028-stage-labels-and-version-rule.md)) · Date: 2026-12-08 · Deciders: project lead

## Context
Our version numbers are split across several lines: the mod's `0.x` and `1.0` (HP-SOP-003), probe names such as `7-1A` (CLAUDE.md), and separate Workbench and loader versions. The mod's public numbering does not say how far the game works. The project lead wants one scheme that shows progress in stages, with a short name for the next Workbench.

## Decision
1. **Tiers replace the mod's version line.** The mod is named by tier, not by `0.x` or `1.0`. The website keeps its own `Site X.Y.Z` line (HP-SOP-003). This record does not change it.
2. **Four stages, in order:**
   - **Bronze:** establish two players in the game.
   - **Silver:** more players.
   - **Platinum:** polish the game until it fully works. Beta.
   - **Release:** complete.
3. **Name format: `Tier N-X`.** `N` is the main action. `X` is a sub-step: a variant or adjustment within that action.
   - The next Workbench is **Bronze 1-A**.
4. **A higher number means features were added.** When `N` goes up, the build adds a feature or a set of features.
5. **Letters mean hotfixes or adjustments.** A letter suffix on the same number is a fix to that build, for example `Bronze 1-A-a`. A letter alone does not add a feature.
6. **The word "probe" is retired** as the name for a test build. Tier names replace it in new releases, tools and documents.

## Consequences
- Once accepted, these need updating in one pass: CLAUDE.md (probe naming and kit versioning), HP-SOP-003 (mod version line and release steps), `workbench/Cargo.toml` and `core.rs` (version and `PROBE` naming), `tools/release.py`, and the Workbench release tags.
- Until accepted, the existing rules stay in force. Bronze 1-A is the name of the next Workbench in plans, not yet a release tag.
- Existing builds keep their current names. The tiers apply from Bronze 1-A on.
- A feature set that must ship as one step gets one `N`. Sub-steps use letters.

## Follow-up (to do after acceptance)
- Update CLAUDE.md, HP-SOP-003, `workbench/Cargo.toml`, `core.rs`, `tools/release.py` and the Workbench release tags to the tier names.
- Decide the open questions below; they are not blocking Bronze 1-A.

## Open questions for the lead
- Does Platinum always precede Release, or can a Release follow Silver directly?
- Is Bronze complete when two players work, or when a stated test passes?
- Is the first public tag `Release 1.0`, or a plain `Release`?
- Are the existing `7-1A` builds renamed, or kept as history only?

## Alternatives considered
- **Keep `0.x` and probe names:** familiar, but does not say how far the game works.
- **Tiers alongside `0.x`:** two schemes for one product. Rejected for now.
