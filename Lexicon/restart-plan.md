# Restart plan: our own runtime

Status: Draft for the lead · Date: 2026-12-19 · Decision: [ADR 0045](decisions/0045-restart-own-runtime.md)

This plan says what we know, what we do not, who writes what, and the first small steps. It is a proposal. The lead decides. Nothing here touches the game by itself: every game-touching step needs the lead's go and a way back. Exact offsets and field layouts stay in the private lab (ADR 0038); this public plan names no offsets.

Labels: **CONFIRMED** (shown by a test or a read file), **OBSERVED** (seen once or in one setup), **INFERRED** (reasoned, not shown), **UNKNOWN**.

## 1. What we know

Every topic has one home document: [Knowledge map](knowledge-map.md) and the [research index](../research/README.md). This table is the short version for the restart.

| Topic | What we know | Label | Where |
|---|---|---|---|
| Player slots | The retail game keeps player count in scene data. Free roam has one body, title and helicopter scenes have two | OBSERVED (static analysis) | `research/native-player2-architecture.md`, `research/fox2-player2-structural-investigation.md` |
| Second body, direct tries | Our probe series E3a to E3k (Bazzite only): some changes crash, others run without the second body appearing | OBSERVED | private lab, ADR 0038 |
| Who sets the wanted body list | Not found | UNKNOWN | private lab |
| Second body, data route | DDT's locally built package route showed two bodies in Mother Base and free roam | OBSERVED (DDT's records, plus our two-PC test of 2026-12-15) | `research/prior-art/ddt-offline-route-comparison.md` |
| Network path | Steam Networking Messages through the game's Steam API works in link tests | CONFIRMED | `research/steam-interfaces.md`, `Lexicon/packline.md` |
| Loader | IHHook (MIT) is a `dinput8.dll` proxy with Lua C API, hooks and, in the kapuragu fork r25, a `plugins` folder. Lists 1.0.15.4 | CONFIRMED (README read); not tested by us | `research/modding-ecosystem.md` |
| Sync model | Each PC keeps its own simulation. We share selected facts and events, with the host deciding key outcomes | CONFIRMED (design); enemy behaviour still differs | `Lexicon/current-status.md` |
| Silver 1-H findings | Uniform follows the host on join, chat can disappear, a dart knockdown can stay awake on the other PC, tranquilizer ammo stuck, achievements from shared save | OBSERVED (tester reports and logs) | `research/test-runs/` |
| Three or more players | Not demonstrated. DDT's four-slot package exists, a read-only census was built, no live result | UNKNOWN | `research/more-than-two-players-theory.md`, `ddt/docs/four-slot-census.md` |
| Linux and Proton gameplay | Launcher checks passed. No recorded gameplay acceptance | UNKNOWN | `Lexicon/current-status.md` |

The Silver 1-H findings are lessons for the new runtime, whoever wrote the old code.

## 2. Who writes what

Rule (ADR 0045 point 4): no copied code from DDT, Dynamite or tpp-mod. Ideas and methods are welcome, in our own words. The routes below are proposals; the lead decides each row.

| Part | Proposed route | Why |
|---|---|---|
| Loader and version check | IHHook plugin, own proxy as fallback. Keep the MIT notice | ADR 0004. Available, licence clear |
| Session, lobby, transport | Our own, from the Steam Messages path we proved | We know it and own the design |
| HUD, nametags, chat | Our own. Our existing HUD is Bronze code | Chat problems seen in 1-H are a design input |
| Second body | Our own route, built from the probe records and DDT's method written up in our own words | The open problem. DDT is read for how, then we write our own code from notes |
| Sync (world, enemies, vehicles) | Our own, small modules, each with a host test first | Rebuilds the W0 to W2 basis and keeps feature-level evidence |
| Archive and format tools | Keep `native/archive` as it is | Already ours and covered by Taylor's permission (ADR 0040) |
| Launcher | Our own new launcher. The Silver launcher in `ddt/native/launcher` stays frozen with `ddt/` | It is DDT-origin code, so it cannot move into the new tree |
| Packline | Decide after the net design is written | Bronze tooling, still builds |

## 3. First milestones

Each step is small, reversible and logged. The lead gives a go before each game-touching step.

| Step | What | Game-touching | Done when |
|---|---|---|---|
| M0 | Our plugin loads through IHHook on 1.0.15.4, stays dormant unless the process is `mgsvtpp.exe`, checks the game version, writes one log line | Yes (loads only) | Windows and Proton on Bazzite both show the line, nothing else changes |
| M1 | Read-only look at how the player slots are set up in Mother Base. Log only. Details go to the lab | Yes (read only) | A written record with labelled findings |
| M2 | Pick the route for the second body from M1 and DDT's method. Write a short plan with a way back | No | The lead approves the plan |
| M3 | Second body appears in Mother Base on one PC | Yes | Two copies, one PC, screenshots and log |
| M4 | Connect the session layer and move one partner body between two PCs | Yes | A two-PC test in `research/test-runs/` |

After M4, bring back features in the order the testers need them: nametag, chat, enemy life states, shared save, vehicles.

## 4. Decisions needed from the lead

1. Is IHHook a separate install the player adds, or do we bundle it with its MIT notice? MIT allows both.
2. Who owns the member's prototype work, and does it become part of the repository or stay a comparison?
3. Hotfixes for Silver 1-H during the restart: allowed or not?
4. Folder name for the new tree (proposal: `jo/`) and the CI check that enforces the no-copy rule. DECIDED on 2026-12-20: no copied code. Open: only the name.
5. When do the files named in ADR 0045 get updated to say "own runtime"?
