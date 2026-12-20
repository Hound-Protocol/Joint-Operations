# Priority 2 — DDT integration audit

**Status:** Historical audit snapshot · follow-up status requires revalidation  
**Original audit status at baseline:** Audit complete · remediation not yet applied  
**Audit baseline:** `main` at `d6d5a04fe3f9cde4e225cc354008e9369652287f` (16 December 2026)  
**Compared source:** JO's `ddt/` tree against upstream DDT commit `3a03cec1df72ea2e53e2ebbeb5c52d4551820515`  
**Method:** Repository tree/blob comparison, source/configuration review, release-workflow review, documentation and provenance review. This is a static audit. No game was launched; no new native build, CTest run, two-PC acceptance run or release was performed for this audit.

> **Historical-snapshot notice (20 December 2026):** this report records findings against its 16 December baseline. “Remediation not yet applied” describes that snapshot only; it is not a verified statement about every finding on current `main`. Re-check each item against current source, workflow and release history before treating it as an active blocker or opening corrective work.

## Executive assessment

The DDT takeover is technically substantial and is already the active Silver runtime foundation. JO has not merely copied a launcher: the vendored tree includes the Lua co-op scripts, native C++ runtime, CMake build, tests, diagnostics and engineering documentation. The fork contains meaningful JO work, particularly the native Linux launcher, package/update integration and brand changes.

The integration boundary is not yet clean enough to call independently reproducible or release-safe. The current source has a deterministic package-name mismatch in the Windows release workflow, an omitted MinHook submodule pointer, incomplete source-archive dependency capture, and a release path that builds the 0.15.5 weapon-writer candidate without binding publication to the outstanding two-PC acceptance gate. Runtime code changes are also outside the normal automatic PR CI.

**Recommendation:** retain DDT as the runtime foundation; do not re-import or rewrite it. First repair provenance, dependency and release gates, then progressively separate JO-owned platform/launcher integration from inherited gameplay runtime. Keep working gameplay intact while each boundary is tested.

## Snapshot comparison

The tree comparison used upstream DDT commit `3a03cec1df72ea2e53e2ebbeb5c52d4551820515`, recorded by `ddt/IMPORT.md`.

| Measure | Result |
|---|---:|
| Tracked files under JO `ddt/` | 1,763 |
| Tracked upstream files at import commit | 1,721 |
| JO-only paths | 51 |
| Upstream-only paths | 9 |
| Existing paths with different Git blob IDs | 42 |

Most JO-only files are the Linux launcher/platform layer, associated tests and assets, package tooling and import records. The nine upstream-only paths include the rename of `AGENTS.md` to `AGENTS.upstream.md`, seven upstream gameplay screenshots, and the previous evidence JSON. The 42 modified blobs include launcher presentation and update/install code, but also gameplay/equipment files such as `native/equipment_stock_writer.cpp`, `native/game_script_observer.cpp`, and related contracts. The fork therefore contains both cosmetic/platform work and behavior-sensitive runtime changes.

This comparison identifies changed files, not semantic correctness. A changed blob may be a branding edit, a test update or a behavior change; each needs review at code level before integration or release.

## Findings

### P2-DDT-01 — Windows release workflow uses an obsolete package filename

**Severity: Release blocker · Confirmed by static source comparison**

Current `ddt/CMakeLists.txt` declares version `0.15.5`. Current `ddt/tools/ci-package-player.ps1` also sets `$version = '0.15.5'` and produces:

```text
JointOperations-ddt-0.15.5-ci.zip
```

But `.github/workflows/ddt-release.yml` copies:

```text
ddt/out/player/JointOperations-ddt-0.15.4-ci.zip
```

The current workflow therefore asks for an artifact name the current package script no longer creates. The copy step will fail on the next run of this workflow using current `main`. This was consistent at the Silver 1-F release commit, where CMake and the package script both used 0.15.4; the version bump to 0.15.5 was not propagated to the workflow.

**Required correction**
- Derive the package artifact path from the built package manifest or a single version source; do not repeat the version literal in three places.
- Make the workflow assert that exactly one expected player zip exists before packaging.
- Add a test that deliberately checks the package script output name against the release workflow's expected input.

**Acceptance:** a clean workflow run from the exact candidate commit builds and packages Windows and Linux assets, verifies the source archive and hashes, and publishes only when all checks pass.

### P2-DDT-02 — MinHook is declared as a submodule but the JO tree does not contain its gitlink

**Severity: High · Confirmed by tree comparison**

`ddt/.gitmodules` declares `third_party/minhook` at `https://github.com/TsudaKageyu/minhook.git`. Upstream DDT's tree contains the corresponding gitlink pinned to commit `c3fcafdc10146beb5919319d0683e44e3c30d537`. JO's `ddt/third_party/` tree does not contain a MinHook entry at all.

This matters because `ddt/CMakeLists.txt` calls `add_subdirectory(third_party/minhook)` and links MinHook into multiple native runtime and test targets. JO's GitHub build/release workflows compensate by cloning MinHook and checking out the commit manually. The local `ddt/tools/build.ps1` script does not provision or validate that dependency, while the nested DDT README still tells contributors to clone Taylor's upstream repository with submodules.

A clean JO clone therefore does not receive MinHook from the declared submodule metadata, and the documented upstream build command is not a valid JO build path.

**Required correction**
- Restore a real gitlink at `ddt/third_party/minhook` pinned to the reviewed revision, or replace the submodule with one documented, deterministic dependency-fetch step used by local builds, CI and source packaging.
- Make the build fail early with a clear dependency message when MinHook is absent or at the wrong revision.
- Ensure no workflow silently builds against a different MinHook revision.

**Acceptance:** a clean JO checkout can initialize all dependencies and run the documented configure/build/test flow without manually reconstructing the Actions runner.

### P2-DDT-03 — The published source archive omits a build dependency

**Severity: High · Confirmed by workflow construction; legal interpretation not made**

The release workflow manually clones MinHook into the runner workspace, so the Windows binary build can find it. Later, the same workflow creates the source download using `git archive HEAD`. Because the JO tree has no tracked MinHook gitlink or vendored MinHook source, and the runner clone is not part of `HEAD`, the generated source archive does not contain the MinHook source that the native build requires.

This conflicts with the assumptions in `ddt/THIRD_PARTY_NOTICES.md`, which describes the upstream DDT source bundle as including the MinHook source at the pinned revision. The JO release workflow is not using that upstream source-bundle process. The player package includes the MinHook licence notice, but the source archive path is not a self-contained snapshot of the inputs needed to reproduce the Windows build.

This is recorded as a source reproducibility and corresponding-source review finding, not as a definitive legal conclusion. A release-specific GPL review should confirm the exact corresponding-source contents and distribution obligations.

**Required correction**
- Build the source archive from a defined source manifest that includes the exact MinHook source revision and its licence.
- Include a machine-readable manifest with JO source commit, dirty/clean state, MinHook commit, compiler/toolchain, CMake options, build profile, runtime archive identity, binary hashes and package file list.
- Keep the source archive and the binary package tied to the same immutable build record.
- Update `ddt/THIRD_PARTY_NOTICES.md` to describe the actual JO release layout, not upstream DDT's release URL or bundle layout.

**Acceptance:** extracting the published source archive on a clean supported build host provides every non-system source dependency and reproduces the documented build configuration; an independent source-package audit verifies all notices/licences.

### P2-DDT-04 — Release builds include the 0.15.5 weapon-writer candidate without an enforced acceptance receipt

**Severity: High · Confirmed configuration path; candidate runtime not yet qualified**

The DDT release workflow uses `./tools/build.ps1 -ReleaseGun -ConfigureOnly`. In `ddt/tools/build.ps1`, `-ReleaseGun` enables these compile-time options:

- `MGS_LOCAL_OFFLINE_EQUIPMENT_TEST`
- `MGS_LOCAL_STOCK46_PRELOAD_TEST`
- `MGS_LOCAL_STOCK46_WRITER_TEST`

The release path then uses `ddt/tools/ci-package-player.ps1`, which explicitly creates a package with `build.source = ci_build_no_receipt`; it does not require the passing Release receipt used by DDT's `tools/package.ps1 -Friend` process.

The current candidate is 0.15.5. The 0.15.5 weapon-readiness/equipment-writer work has a separate two-PC acceptance gate recorded in `ddt/docs/native-puppet.md` and the P1-11 plan. The 0.15.5 candidate has not been accepted for stable player distribution by that gate. This audit does not claim that Silver 1-F contains 0.15.5; its published loader was 0.15.4 and its release notes say the in-game loader was unchanged.

The release workflow can build and package the candidate despite the absence of a two-PC acceptance receipt. The source comments describe runtime gating, but the publishing workflow does not itself enforce the required acceptance evidence.

**Required correction**
- Separate the player-release build profile from research/diagnostic compile options. Do not rely solely on runtime gates to protect unaccepted experiments.
- Require the P1-11 acceptance record for the exact source commit and exact build profile before any player release containing the writer.
- Make the release manifest declare every enabled CMake option; reject unexpected `MGS_LOCAL_*` flags.
- Keep tester prereleases clearly separated from normal player releases, with explicit opt-in and matching host/guest candidate builds.

**Acceptance:** the release workflow refuses to publish a player package with an unaccepted weapon-writer configuration; the accepted build's source SHA, flags, logs and two-PC result are attached to the release record.

### P2-DDT-05 — DDT native build and tests are not part of automatic PR CI

**Severity: High · Confirmed workflow triggers**

The root `.github/workflows/checks.yml` runs on pull requests and pushes to `main`, but validates project data, generated documentation, internal links, licence headers, records and the no-game-files rule. It does not configure or compile `ddt/` and does not run DDT's CTest suite.

The dedicated `ddt-build.yml` and `ddt-tests.yml` workflows are `workflow_dispatch` only. A change to inherited native runtime code can therefore be merged without an automatic Windows build or the DDT test suite being run by the default required checks.

**Required correction**
- Add a Windows CI workflow for DDT code changes, with a pinned dependency setup, compile and fast test suite.
- Run the full native suite on release candidates and changes to native runtime/build/test files.
- Keep tests requiring game files or a qualified hidden worker explicitly segregated; ordinary CI should not silently turn fixture results into gameplay acceptance.
- Add Linux launcher build/tests when Linux launcher code or its dependencies change.

**Acceptance:** a DDT runtime pull request has an automatic build and relevant tests tied to its exact head SHA; release candidates additionally carry full test and manual gameplay acceptance evidence.

### P2-DDT-06 — Nested DDT instructions still point contributors and players to upstream DDT

**Severity: Medium · Confirmed stale documentation**

The root JO README correctly points to JO's current release. However, `ddt/README.md` still:
- directs downloads to Taylor's DDT releases;
- describes updates through Taylor's DDT launcher/release flow;
- instructs contributors to clone Taylor's repository and initialize its submodules;
- describes the old upstream package/source naming process.

`ddt/THIRD_PARTY_NOTICES.md` likewise describes source bundle names and source links tied to the upstream release process. The actual JO workflow publishes tier-named assets and has JO-specific Windows/Linux package logic.

This makes the nested project documentation unsafe as a standalone contributor/player guide and can lead a developer to build or download the wrong project.

**Required correction**
- Label inherited design notes as historical where they are not current.
- Replace install/download/build instructions with the JO website, current Silver release and JO checkout instructions.
- Preserve upstream attribution and original history; do not erase provenance or redirect updates to another project's release page.
- Review all links under `ddt/` for upstream release/install references, not only the README.

**Acceptance:** no active player or contributor instruction under `ddt/` sends users to upstream DDT for JO binaries, updates or build steps. Historical notes remain clearly marked.

### P2-DDT-07 — Central import record does not enumerate all changed gameplay-sensitive files

**Severity: Medium · Confirmed documentation gap**

`ddt/IMPORT.md` records the source commit, initial snapshot exclusions, launcher changes and the updater migration. The tree comparison identifies 42 modified existing paths, including native equipment writer, script observer and related runtime contracts. The central import record does not provide a complete per-file map of those post-import changes and their originating JO change/contract/evidence.

Individual changes may be explained in the changelog, PRs or subsystem documents, but that relationship is not captured in one auditable import manifest.

**Required correction**
- Generate a source comparison manifest against the imported DDT commit.
- For each modified or added runtime file, record its JO change/PR, owning subsystem, original upstream path/revision, reason, test coverage and whether the change is shipped, candidate-only or research-only.
- Keep generated diffs reviewable and do not manually copy hundreds of upstream lines into the documentation.

**Acceptance:** a reviewer can trace every JO-modified DDT runtime file back to its source baseline, change record and current validation status.

### P2-DDT-08 — Launcher compatibility naming and JO branding are intentionally mixed

**Severity: Low · Known transition debt**

The launcher is branded Joint Operations in its main UI, but the Windows executable remains `DiamondDogsTogether.exe`, the installed folder remains `mgs-coop/`, and some internal errors/notices still use DDT names. The import record says this was retained partly for installer/update compatibility and because tests/tools still expect those strings.

Do not rename these paths casually: package manifests, updater cleanup, existing installs and rollback logic depend on them.

**Required correction**
- Maintain an explicit compatibility map for the legacy executable, folder, loader and manifest identifiers.
- Change player-visible strings only after a migration/compatibility test proves that updates, uninstall and rollback still work.
- Treat a physical executable/folder rename as its own migration, not a bulk text replacement.

**Acceptance:** new branding is consistent in player-visible surfaces without breaking existing Silver installs or update/uninstall behavior.

## Positive integration findings

- The source snapshot is identifiable: `ddt/IMPORT.md` records the upstream repository and exact import commit; ADR 0041 records the continuation decision.
- The upstream DDT source and its derivative sources retain their licence texts and attribution records. Root `THIRD_PARTY_NOTICES.md`, `CREDITS.md` and component notices provide a useful legal/provenance foundation; those records still need the source-bundle correction above.
- The core co-op runtime is kept under `ddt/`; root Bronze-era loader/Workbench materials are identified elsewhere in project documentation as historical rather than current Silver runtime.
- The launcher update code now targets Hound Protocol's release feed and expects JO tiered Windows/source assets, rather than automatically following upstream DDT releases.
- The Silver 1-F release record is explicit about what the Linux package does and does not prove: automated/hidden-window launcher validation was recorded, while real Linux desktop/gameplay acceptance remained open.
- No game executable, Steam DLL, runtime archive or other game-derived binary is tracked in the repository. The release process is designed to build the runtime archive locally from each player's own MGSV installation.

## Priority 2 remediation order

| Order | Work | Why first |
|---:|---|---|
| 1 | Fix P2-DDT-01 package-name mismatch | Current release workflow is blocked on current 0.15.5 source. |
| 2 | Resolve P2-DDT-02 dependency representation | Clean-checkout builds need a deterministic dependency path. |
| 3 | Resolve P2-DDT-03 source archive and build manifest | Binary/source provenance must be reproducible before the next release. |
| 4 | Enforce P2-DDT-04 release acceptance gate | Keep the 0.15.5 weapon candidate from bypassing its two-PC qualification. |
| 5 | Add P2-DDT-05 automatic DDT CI | Make runtime changes continuously build/test on PRs. |
| 6 | Complete P2-DDT-06 and P2-DDT-07 documentation/provenance | Remove upstream confusion and make future maintenance auditable. |
| 7 | Address P2-DDT-08 as part of the launcher migration | Avoid breaking existing installs for cosmetic naming consistency. |

## Audit close-out criteria

Priority 2 should be marked complete only when:
1. The release package name and workflow input are driven by one version/manifest source and the release workflow passes from a clean checkout.
2. MinHook is reproducibly pinned and present in local builds, CI builds and the published corresponding-source archive.
3. The binary package manifest identifies exact source commit, dependency revisions, compiler/toolchain, enabled build flags, artifact hashes and package contents.
4. The player-release path enforces the current two-PC acceptance gates for every behavior-sensitive native feature it contains.
5. Native DDT build/tests run automatically for relevant PRs, and manual gameplay evidence remains separate from fixture/CI results.
6. Active docs inside `ddt/` consistently describe Joint Operations while retaining accurate upstream attribution.

**What this audit does not establish:** it does not re-prove the existing two-PC playable baseline, validate the unpublished 0.15.5 candidate in-game, verify Linux gameplay, certify 3+ players, or provide a legal opinion. Those remain governed by the current status matrix, P1 acceptance gates and the project's legal review process.
