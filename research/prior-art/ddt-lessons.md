# Diamond Dogs Together: what we learn, and the 16-player table

Author: TrueMan, with Claude (AI agent) · Date: 2026-12-12 · Method: the docs folder of TrollTaylor/diamond-dogs-together, read only (see the [index](ddt-docs-index.md) for what was read and how deeply). Own words. No code, addresses or hashes copied. Methods only, as the lead decided.

## Licence and our rule
No stated licence on main. Parts are derived from Dynamite (GPLv3 with Commons Clause). We copy nothing. We learn methods, and we build our own code from our own probes. Credit: TrollTaylor and contributors.

## 1. The big picture
- **They dropped the game's online route.** Their first documents port Dynamite's online-session route. Their one-PC lab could not form a session, because that route needs the game's online login. From early October they run offline, with their own link and a copied save. This supports our hard rule 3 and ADR 0034.
- **Free roam was the hard scene.** Mother Base worked first. In the first real two-PC session (2026-10-22/23), guns and vehicles failed in Africa free roam, where the first bind comes late and the data differs. Our target is free roam, so we should test it first and expect scene-specific bugs.
- **Time scale.** About six weeks passed between the first allocation experiments and the first real two-PC session. That session found roughly eight problems at once. We should plan the same: the first live run is a discovery run, not a pass or fail.
- **Their scope stayed at two players.** A four-slot allocation loaded a scene, but four playable bodies were never shown. Memory scaling is a hypothesis in their notes. Nothing there supports 16.
- **Process cost.** Their status file grew to 1.2 MB and 252 sections. It is no longer usable as a status. We keep ours short.

## 2. Methods we adopt (each in our own way)
| # | Method | What they do | Our version | Where it lands |
|---|---|---|---|---|
| M1 | Evidence labels with odds | Each claim is verified, researched, seen in a log, or speculation. The plan gives a probability for each rung. | We have labels. Add a stated confidence to each rung of the experiment ladder. | `second-body-drive-first.md` |
| M2 | Trigger files and status files | Scripts create a trigger file, native code reads and deletes it. Native code rewrites a status file atomically. | Named step switches in `jointops.ini` and a trigger file, off by default. A `status.json` for tools. | `jo_steps.h` |
| M3 | Execution receipt | Injected Lua makes the game parse a unique string. Native code sees it and knows the script ran. No Lua state is kept. | A pure receipt matcher with tests. | `jo_receipt.h` |
| M4 | Exact-source check | Chunk name, length, suffix and full hash, rechecked on every selection, also after caching. | Our observer logs length and hash of each chunk. A matcher function for later use. | `jo_sha256.h`, observer line |
| M5 | Seeded link impairment | Jitter, even or burst loss, duplication and reordering, all repeatable from a seed. | A pure model plus Packline scenario tests. | `jo_impair.h` |
| M6 | One-PC lab | Mutex suffix for the second copy, redirected saves, one controller per copy, loopback only. | Config and validation first, no Steam identity faking. Linux and Windows. | ADR 0036, `jo_lab.h` |
| M7 | Real-run record | Status table, "works now", per-bug evidence with log line numbers, "likely cause (to verify)", then proof level. | A template for live runs. | `research/test-runs/TEMPLATE-live-run.md` |
| M8 | Scored candidates | A judge scores each design on stated criteria. The judge found a dead path in the winner. | Use for risky choices, such as the slot route. | ADR 0035 |
| M9 | Fast boot for tests | Skip logos, go to a chosen spot, time and weather. Gated so a player build can never do it. | Add to the ADR 0030 harness plan. | work order |
| M10 | Body safety by reconciliation | Drive by input. Correct with a Warp only when the error is large, at most once per 2 s. Guards against walking off an edge the remote did not cross. | Part of D5, after D3 and D4. | work order |
| M11 | Send real rates | The second body ran at the base rate while the remote player's rate was about 20 percent higher. | Add the sender's movement rates to the PLAYER message later (additive, ADR 0031 gate). | work order |
| M12 | Versioned frames with a probe | A sender uses the old frame until it sees the peer send the new one. | Already our ADR 0031 rule. Add the probe step. | ADR 0031 |
| M13 | Strict decode and small replies | Fixed header, size limits, and a mismatch reply only to a full-size packet, so a spoofed small packet cannot reflect traffic. | Apply to the harness UDP transport. | `pk_peer`, harness |
| M14 | Same scene before pairing | Both players must be in the same scene. A save at the story start continues into a mission co-op cannot join. | Add to the test protocol now. A scene exchange in the link later (additive). | test protocol |
| M15 | Never tie cleanup to a capped counter | Their teardown signal stopped after a trace cap. | Rule for our teardown. | `Lexicon/packline.md` later |

## 3. The slot route: two ways, one decision
Our scene data holds the player count. DDT changed it by **data**: build a runtime archive on the player's PC from their own files, mount it, and let a patched pack list add a controller package with more slots. They proved this live in Mother Base and in free roam, for two bodies. Our plan so far changes it by **hooks and Lua** (D4-A): a settings hook plus an early Lua chunk. That is not proven.

| | A: hooks and Lua | B: data route |
|---|---|---|
| Proven live by anyone | No | Yes, two bodies, Mother Base and free roam |
| New code | Small (hook exists, one chunk) | Large (archive, package and data writers, a mount call) |
| Touches game memory | Yes (patches) | Less: engine loads the data itself |
| Scales to more slots | Count is Lua data | Count is a build parameter |
| Cross-platform | Yes | Yes, if the writers are portable |
| Risk | Unknown who loads slot 1's parts | Mount trials failed four times for them before the stream flag was found |

Decision, under the lead's delegation: **try A first** at the next live steps, because the observer is ready and A is cheap to test. **Design B in parallel** as the fallback and as the route that scales. Record the choice in ADR 0035. The deciding facts come from the 23:30 run.

## 4. 16-player readiness
What DDT assumes about two players, and what Packline needs for N.

| Area | DDT (two players) | For N up to 16 |
|---|---|---|
| Declared count | Two, or a four-slot experiment | Total up to 16 is valid; realize at most 4 bodies; show the rest as markers (D6) |
| Topology | One host and one guest, one secret | Host-assigned slots (Packline already does this). A session key from the host, not one secret per pair. |
| Link capacity | Packets up to 1,200 bytes | One aggregated host packet per tick. 16 players at about 40 bytes each fits in one packet. Test it. |
| World facts | Host commits, guest reports what it caused | Same rule with N reporters. First terminal state wins, which scales. |
| Perception | Each PC's guards see only its own player | Costs the same per PC at any N. |
| Memory | Block size doubled for four slots, unmeasured | Measure with 2, 3, 4 realized. Cap by measurement. |
| Scene match | Both in the same scene, save handoff | Handoff to each joiner does not scale well. Require the same scene instead. |
| Lab | Two copies on one PC | N mutex names, N save folders, N loopback ports. Start with 2, design for N. |
| Authentication | Pre-shared secret and HMAC tag | Steam identity on the Steam path. Keys only for the harness. |

## 5. What not to copy
- The game's online session path, a stand-in master server or a faked Steam identity (hard rule 3).
- Any Dynamite-derived patch or definition (GPLv3 with Commons Clause, ADR 0025).
- Their status-file habit. Short and current beats complete.
