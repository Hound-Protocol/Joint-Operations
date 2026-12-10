# 0028: Stage labels and the version rule
Status: Accepted · Date: 2026-12-08 · Deciders: project lead

## Context
ADR 0026 named the tiers and used a `Tier N-X` format, where `X` was a sub-step. The project lead has now set the meaning more precisely: the stage says how stable the build is, the number says how far development has moved, and a letter says a fix was made and tested again.

## Decision
1. **Stage labels** (shown next to the name in the Workbench and on the website):
   - **Bronze = ALPHA**: two players can play together.
   - **Silver = BETA**: more players.
   - **Platinum = PRE-RELEASE**: polish until the game fully works.
   - **Release = RELEASE**.
2. **Number = version.** It goes up when a major feature is added or development moves forward. The first Workbench is **Bronze 1**.
3. **Letter = hotfix.** If something still does not work within what we implemented, we fix it and test again. The first fix to Bronze 1 is **Bronze 1-A**, then **1-B**, and so on.
4. **Tags** use the lower-case tier and number: `bronze-1`, and a fix `bronze-1a`. Stage labels are not part of tags.
5. **Old probe releases** (`probe-…`) are history. They never count as newer than a tier release. Workbenches offer only tier releases as updates.

## Consequences
- This amends ADR 0026 points 3 and 5: letters are hotfixes, not development sub-steps. The tier names and their order remain unchanged.
- The tier-tag release tooling and Workbench update check are implemented; S1 is recorded as complete in the [Bronze work order](../work-orders/bronze-1a.md).
- Old probe tags remain available as history and are not offered as newer tier releases.

## Alternatives considered
- **Keep `1-A` as a sub-step of version 1:** rejected by the lead. Letters are for fixes only.
- **Probe-style tags with a tier name in the title:** rejected. A tier tag keeps the update check simple.
