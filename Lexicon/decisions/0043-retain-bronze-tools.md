# 0043: Retain Bronze tools as archived, manually buildable diagnostics
Status: Accepted · Date: 2026-12-20 · Deciders: project lead

## Context

The current Silver player runtime is based on the adopted DDT source tree under [ADR 0041](0041-continue-ddt.md). The following repository components are historical Bronze-era tools, not the current Silver player runtime:

- `native/loader/`: earlier native loader, Packline experiments and diagnostics;
- `native/xinput/`: controller/XInput diagnostic stand-in;
- `native/linktest/`: pre-game Steam connection test, sharing its link implementation with the earlier loader;
- `workbench/`: Rust JO_Workbench used to install, configure and inspect the earlier Bronze tooling.

They retain engineering and test value. The current [Workbench Actions workflow](../../.github/workflows/workbench.yml) is explicitly manual (`workflow_dispatch`); the ordinary [Checks workflow](../../.github/workflows/checks.yml) performs repository/docs checks on pull requests and does not build the Bronze stack. The legacy Bronze work order and root contributor instructions retain local build/test commands for changes to those paths. Removing the tools would discard reproducible diagnostics and require a separate migration of their remaining build and packaging relationships.

## Decision

1. **Keep the four components in the repository as archived historical tooling.** They are not part of the current Silver player runtime and must not be described as current player features or required runtime dependencies.
2. **Keep their manual build and reproducibility path.** The Workbench workflow remains manually invoked; it is not added to normal pull-request CI. Existing local build/test instructions apply when a contribution changes these archived paths, not as a claim that every pull request builds them.
3. **Do not retire or delete them as part of routine hygiene.** Preserve source, relevant tests, notices and historical documentation. No gameplay or Silver runtime behaviour is changed by this decision.
4. **Maintenance is limited and explicit.** Fix a reproducibility/build break, licence/notice issue, security concern or hard-rule violation when necessary. New Bronze feature development is out of scope unless the lead accepts a separate proposal.
5. **Any future retirement requires a superseding ADR and a reviewed migration plan.** That plan must inventory consumers and workflow references, preserve the relevant diagnostic/test evidence, update docs and packaging, and state what replaces each capability before deletion.

## Consequences

- Repository history and diagnostic reproducibility are preserved without suggesting that Bronze is still the active product.
- The manual workflow remains separate from the PR health-check lane.
- The duplicated historical assets are not removed solely to reduce repository size; removal can be considered only as part of a future approved retirement/migration.
- New contributors and AI agents can distinguish the historical stack from the current DDT-based Silver runtime.

## Alternatives considered

- **Delete the tools now:** rejected because the Workbench still references and packages the loader, XInput stand-in and link test, and no replacement/migration has been established.
- **Continue treating the stack as actively maintained product tooling:** rejected because the current Silver player runtime and player release path are in the DDT tree.
- **Move the tools out of the repository immediately:** rejected; it would break the current historical build workflow and discard useful provenance without a tested replacement.
