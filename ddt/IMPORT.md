# Import of Diamond Dogs Together

This folder is a snapshot of **Diamond Dogs Together (DDT)** by Taylor (GitHub `TrollTaylor`), taken as it is. Joint Operations builds on this code under its own name and symbols ([ADR 0041](../Lexicon/decisions/0041-continue-ddt.md); credits in [CREDITS.md](../CREDITS.md)).

| | |
|---|---|
| Source | https://github.com/TrollTaylor/diamond-dogs-together |
| Commit | `3a03cec1df72ea2e53e2ebbeb5c52d4551820515` (adds the GPL-3.0 licence file; its parent `047e87ed` is the commit used for the archive tools in `native/archive/third_party/ddt`) |
| Licence | GNU GPL version 3 (`ddt/LICENSE`), added by the author on 2026-12-15 |
| Imported | 2026-12-15, as a snapshot. The upstream git history is not merged. |

## What was changed on the way in
Nothing in the code at the first import. The differences from upstream at that time:

| Change | Why |
|---|---|
| `AGENTS.md` renamed to `AGENTS.upstream.md` | It holds DDT's own agent rules. Agents working here follow our `CLAUDE.md`, not those rules. Read it as history. |
| Not imported: `docs/readme/*.jpg` (7 gameplay screenshots), `docs/readme/logo.png`, `native/launcher/resources/ddt_logo.png`, `native/launcher/resources/ddt_launcher.ico` | Game art and the Diamond Dogs emblem are Konami's (hard rules 1 and 7). A new JO brand is made by hand. The README images are missing links until replaced. |

## Files added by Joint Operations
| File | What |
|---|---|
| `native/launcher/resources/ddt_launcher.ico`, `native/launcher/resources/ddt_logo.png` | Our own icon (the JO Workbench icon, `workbench/assets/icon.ico`) at the paths the launcher build expects, so it compiles without the Diamond Dogs emblem. |

## Launcher look (Joint Operations)
Changed after the first launcher start on Windows (lead's request, 2026-12-15). No behaviour changes; the exe and file names stay `DiamondDogsTogether`.
| Change | Where |
|---|---|
| Window title, About page, sidebar and update texts say Joint Operations; the About page credits Diamond Dogs Together (Taylor) first | `native/launcher/launcher_main.cpp`, `launcher_app.cpp`, `resources/ddt_launcher.rc` |
| Website palette, square corners, capital headings | `native/launcher/launcher_theme.hpp`, `launcher_theme.cpp`, `launcher_app.cpp` |
| Embedded fonts Share Tech Mono and Barlow Semi Condensed (OFL 1.1, from the website) | `native/launcher/fonts/`, `launcher_fonts_data.cpp` (made by `tools/launcher/embed_fonts.py`) |
| Not changed yet: the launcher core's messages (errors, notices) still say "Diamond Dogs Together", because tests and tools check that wording. Part of the later rename. | `native/launcher/core/` |

## Launcher simulator
`tools/launcher/simulator/` holds `template.html`, `build_simulator.py` and the built `launcher-simulator.html` (fonts and logo embedded, works offline). It copies the launcher's theme values so the look can be tuned live; it is a design preview, not the launcher.

## Build record
| | |
|---|---|
| Build | GitHub Actions workflow "DDT build" (`.github/workflows/ddt-build.yml`), Windows runner, MSVC, started by hand. Binaries are kept as workflow artifacts for 14 days and are not committed. |
| First successful run | 2026-12-15, `windows-2022`. Settings: every local experiment off (`-DisableLocalExperiments`). Loader SHA-256 `b1058b3f50a33073e07d8b0788099b19c92a6a8b6aa5ffa8fc6adc49924d2286`, launcher SHA-256 `1d64bad4395fdfde208b124c54f46ff1ceeafce50909556246f33452974cb8ab`. |
| Release settings build | 2026-12-15, workflow run with `-ReleaseGun` (the offline-equipment, preload and writer pieces on, like Taylor's own release; every other local experiment off). Loader SHA-256 `e0e211797a389d31f15d5bf6769248d8fe1d0999ec47e901fb0da121c668ea6c`, launcher SHA-256 `94fc63f7d0bb8efa79e9dbd186978c61177a2800cac433d054ac2707e3ce220a`. The workflow uses these settings from now on. |
| Two runner workarounds | The runner's Windows SDK has a folder DDT's script cannot read, so the workflow moves it away. The runner's newer MSVC adds warnings that DDT's strict flags would fail on, so warnings do not fail the build there. No DDT code was changed for either. |
| Not run | Nothing was installed into a game. DDT's own tests were not run here. |

## Changes to DDT code by Joint Operations
| Change | Why |
|---|---|
| The launcher's update check and its release-page link now use `Hound-Protocol/Joint-Operations` instead of Taylor's repository (`core_update.cpp`, `launcher_ui_logic.cpp`, the matching test expectations, `package-readme-player.txt`, `check-release.ps1`). | A build of ours must never fetch an update from another project's release page. That import-time limitation was superseded by the tier-aware updater work recorded as F190 in CHANGELOG.md. The launcher now identifies the Silver tier/tag, compares version and hotfix order, and looks for the Joint Operations Windows/Linux assets. The local update-cycle test is recorded in the changelog; keep checking the published asset names and hashes on each release. |
| MultiHUD look for the in-game status line, toasts and a new SYNC panel (`debug_overlay.cpp` `DrawMultiHud`, `coop_hud.cpp` `FormatSyncRows`, `SetMultiHud`, the `multihud=` key in `coop.ini`, `lab_config.*`, `game_script_observer.cpp`; H shows or hides the panels). | Same sentences and data as DDT's overlay, drawn in the Joint Operations HUD style; `multihud=0` returns to the plain overlay. Not run in a game yet. |
| MultiHUD lean and partner chat (`hud_lean.hpp`, `coop_chat.*`, `debug_overlay.cpp` chat input and panel, `partner_driver.cpp` `PumpChat` and the channel-2 dispatch, `multihud_lean=` and `multihud_chat=` keys in `coop.ini`). | The panels tilt toward the centre; chat uses reliable channel 2 with its own first byte (`T`) and no link-protocol change. Chat is off by default; key presses are held back only while it is open. Not run in a game yet. |

## Files added by Joint Operations (package)
| File | What it is |
|---|---|
| `ddt/tools/ci-package-player.ps1` | Builds the player zip in the layout of DDT's `tools/package.ps1 -Friend`, from a CI build. It skips the hidden-game worker receipt that `-Friend` needs, and says so in `package.json` (`build.source = ci_build_no_receipt`). Game hashes are copied from `package.ps1`. No game files go in. |

## Test record (CI, `DDT tests` workflow, fast scope)
OBSERVED: 253 fast tests, 250 passed, 3 failed on the first run. Two failed because `docs/readme/logo.png` was not imported (Konami/Diamond Dogs art). We added our own logo there (`docs/readme/logo.png`, a copy of `workbench/assets/icon-512.png`), DDT's icon generator (`tools/launcher/make_launcher_assets.py`) is written for Taylor's emblem and refuses ours ("banner face ... not where expected"), so the icon tests keep failing until we replace or drop that generator (open item). The third, `debug_overlay_tests` (check "away sleeper draws a status pill under the tag", 1 of 180 checks), is UNKNOWN: cause not found yet. Full run (fast and slow, 287 tests): 274 passed, 13 failed. Reasons found in the log: seven `lab_scripts_tests` shards could not read the six partner-lab fixture logs because our `.gitignore` (`*.log`) kept them out of the import (fixed by an exception and adding the files; they hold no IPs or Steam IDs); `launcher_icon_tests` and `launcher_assets_current` expect DDT's own icon format (ten sizes, 32-bit) and our icon has other sizes (open item); `friend_package_tests_1` needs `rg` (ripgrep), missing on the runner; `ddt_core_tests_1` and `ddt_local_watch_process` fail on process and journal checks that look runner-specific (UNKNOWN, not investigated); `debug_overlay_tests` is UNKNOWN.

## CI follow-up (2026-12-16)

The test outcomes above are the original import-time record, not the current state of the fixes. Follow-up work on PR #351 addresses the three known issues without weakening the checks:

- The launcher generator now scales the Joint Operations mark as-is; DDT-specific banner detection and banner-letter removal were removed. The Windows launcher CMake configure step regenerates the .ico and in-window PNG from the current source mark before the resource compiler runs. The icon-size, pixel-format and built-executable embedding tests remain enabled.
- The rescue-overlay fixture calls coop_hud::ResetForTest() before setting up its own scenario. Configure() intentionally changes mode without clearing published state; the fixture had depended on state left by earlier tests.
- The weapon-writer contract test now handles an unexpected null refusal reason as a test failure instead of passing it to strcmp. This is a crash guard; the Windows rerun must confirm whether it exposes a more specific assertion or whether another crash path remains.

The fixes are being validated in PR #351's automatic Windows run. Do not treat them as accepted until that run passes.
## Current build and activation boundary
The DDT build workflow now builds the imported Windows launcher/loader source and retains CI artifacts; the release workflow publishes the Silver player packages and source. This import record's first successful build is a CI build record, not proof that every current repository source file is the exact source of a published player binary.

Silver 1-A was the upstream author's exact DDT 0.15.4 package. Silver 1-B through Silver 1-F release notes describe launcher/platform changes and state that the in-game loader remained unchanged. Meanwhile, the current `ddt/` source snapshot reports version 0.15.5 in CMake. Before publishing a changed player runtime, record the exact source commit, build flags, receipt, binary hashes and package contents; do not infer that the current 0.15.5 tree is already in Silver 1-F.

Game-touching changes still require a separate review against the hard rules (no Konami online services, no `S_IS_ONLINE`, no faked sessions: ADR 0006, 0033, 0034, 0036) and the project lead's explicit approval where required. Research-only or lab-only options must not be enabled in a player package by accident.

## Licences inside this folder
- DDT's own code: GPL-3.0 (`ddt/LICENSE`).
- Parts adapted from **Dynamite** (unknown321, revision `c90f252f8200765f66c005d6bf4357fda0c0d98e`): **GPLv3 with the Commons Clause 1.0**. Not for sale. Terms: `ddt/third_party/dynamite/LICENSE`.
- Parts adapted from **tpp-mod**: GPLv3. Terms: `ddt/third_party/tpp-mod/LICENSE`.
- Other components (Dear ImGui, MinHook and so on): their own licences, listed in `ddt/THIRD_PARTY_NOTICES.md`.
- Our licence-header check skips this folder, because these files keep their upstream notices.

## Files DDT's own notices name as adapted from Dynamite
- `ddt/lua/coop/client_join.lua`
- `ddt/lua/coop/damage_lifecycle.lua`
- `ddt/lua/coop/damage_parameters.lua`
- `ddt/lua/coop/death_policy.lua`
- `ddt/lua/coop/enemy_targeting.lua`
- `ddt/lua/coop/equipment_loading.lua`
- `ddt/lua/coop/host_admission.lua`
- `ddt/lua/coop/host_session_trial.lua`
- `ddt/lua/coop/respawn.lua`
- `ddt/lua/coop/session_lifecycle.lua`
- `ddt/native/archive_mount.cpp`
- `ddt/native/combat_role_patch.cpp`
- `ddt/native/damage_patch.cpp`
- `ddt/native/dynamite_session_port.cpp`
- `ddt/native/enemy_targeting.cpp`
- `ddt/native/full_close_patch.cpp`
- `ddt/native/include/mgscoop/client_session_request.hpp`
- `ddt/native/launcher/assets/mgs_coop_four_player_controller.fpkd.bin`
- `ddt/native/player_ghost_patch.cpp`
- `ddt/native/player_team_patch.cpp`
- `ddt/native/respawn_patch.cpp`
- `ddt/native/result_patch.cpp`
- `ddt/native/soldier_patch.cpp`
- `ddt/native/teammate_marker_patch.cpp`
- `ddt/native/trap_patch.cpp`
- `ddt/tools/generate_preparing_disconnect_contract.py`

## Files DDT's own notices name as adapted from tpp-mod
- `ddt/lua/coop/client_join.lua`
- `ddt/lua/coop/host_session_trial.lua`
- `ddt/lua/coop/session_lifecycle.lua`
- `ddt/native/archive_mount.cpp`
- `ddt/native/dynamite_session_port.cpp`
- `ddt/native/include/mgscoop/client_session_request.hpp`

DDT's notices file is the source for these two lists. Other files may contain smaller adaptations; `ddt/THIRD_PARTY_NOTICES.md` is the full record.
