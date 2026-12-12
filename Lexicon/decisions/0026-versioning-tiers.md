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
3. **Name format and hotfix rules:** as amended by [ADR 0028](0028-stage-labels-and-version-rule.md), the first Bronze version is **Bronze 1** and a letter suffix denotes a tested hotfix (`Bronze 1-A`, `Bronze 1-B`). Letters are not sub-steps.
4. **A higher number means features were added.** When `N` goes up, the build adds a feature or a set of features.
5. **Hotfix letters do not add a feature set.** Their exact use and tag format are defined by ADR 0028.
6. **The word "probe" is retired** as the name for a test build. Tier names replace it in new releases, tools and documents.

## Consequences
- ADR 0028 amended the name format and hotfix rule. The current implementation uses tier tags, the Workbench's tier-aware update check and the release tooling; see [the Bronze work order](../work-orders/bronze-1a.md) for implementation status.
- Existing `probe-*` and `7-1A` builds remain unchanged as history. Tier tags apply to new releases.
- Bronze completion is defined by ADR 0027: two machines, 60 minutes of free roam, no unexplained desync, passed by the project lead.

## Resolved questions
The stage order, Bronze completion gate, release tag convention and treatment of old probe builds are recorded in ADR 0028 and HP-SOP-003. This older record is retained as the original versioning decision.

## Alternatives considered
- **Keep `0.x` and probe names:** familiar, but does not say how far the game works.
- **Tiers alongside `0.x`:** two schemes for one product. Rejected for now.
