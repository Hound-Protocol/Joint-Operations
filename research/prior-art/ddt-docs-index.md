# Diamond Dogs Together docs: index of every document

Author: TrueMan, with Claude (AI agent) · Date: 2026-12-12 · Method: public docs folder of TrollTaylor/diamond-dogs-together, read only, sparse copy of the docs folder (no code). Own words. No code, addresses or hashes copied. Companion notes: [lessons and 16-player table](ddt-lessons.md), [first audit](diamond-dogs-together-implementation-audit.md), [second pass](ddt-docs-second-pass.md).

## How to read this
- **Read depth** is honest: *full* means the whole file, *opening* means the title and first paragraphs only. Rows marked *opening* are triage, not a study.
- **Tags:** ADOPT (a method or idea we take, in our own way), HAVE (we already have the equivalent or it confirms our findings), LATER (Silver or Platinum), AVOID (conflicts with our hard rules or is derived from Dynamite code), N/A.
- The repo is a mix of two eras. The early documents (September 2026) port Dynamite's online-session route. From early October the project dropped that route for an offline two-body route with its own link. We follow the second era only.
- 70 entries: 68 Markdown files and two folders.

| Document | KB | Topic | Read depth | Tag | What we take or why not |
|---|---|---|---|---|---|
| STATUS.md | 1209 | Living status log, 252 dated sections, 10,000 lines | opening + headings | AVOID (format) | Too large to use. Keep the habit of dated entries with build id and a pass receipt; cap ours and archive old entries. |
| CAMPAIGN-ROADMAP.md | 28 | Plan to play the whole campaign in co-op | opening | LATER | Story missions are not co-op there. Ladder from free roam outward matches our tiers. |
| campaign-design.md | 21 | Four-player campaign design (proposal) | opening | LATER | Design only. Nothing verified. |
| characters.md | 39 | Each player picks a character via the game's temporary player type | opening | LATER | Silver polish. Uses an engine mechanism, no data copy. |
| offline-partner-spike-plan.md | 41 | Offline two-body spike plan: bits, all-instance mode, copy parts, per-tick Warp | decision summary + ranked approaches | ADOPT | Same route as ours. Experiment ladder with odds. Parts-copy call is our best lead for slot 1 parts. Never set the online flag (null synchronizer). |
| native-puppet.md | 265 | Partner body driven by the remote player's real input | headings + rates, wire, body safety, risks | ADOPT | Input drive plus coarse Warp reconciliation; versioned input frames; sender's real rates; guards from real sessions. |
| partner-anim-appearance.md | 64 | Partner animation, movement, appearance (offline) | opening | LATER | Polish after the body exists. |
| anim-round1-actions.md | 27 | Non-weapon action animations | opening | LATER | Silver polish. Agent track record format (static only, hidden tests). |
| anim-round1-integ.md | 13 | Integration record for round 1 | opening | LATER | Shows a hand-over record written when an agent's quota ran out. Good habit. |
| anim-round1-seat.md | 35 | Remote driver seated in vehicles | opening | LATER | Vehicles are Silver or later. |
| anim-round1-weapons.md | 27 | Partner weapon animations | opening | LATER | Silver polish. |
| anim-round2-throws.md | 120 | Throws, C4 and arm holds | opening | LATER | Silver polish. |
| anim-truth.md | 16 | Puppet draws what the other player really does | opening | ADOPT (idea) | Send the sender's actual action state, not a guess from position. |
| player-package-selection.md | 11 | Which package list the mission loads; exact-source Lua patch of the pack list | full | ADOPT | Data route: wrap the pack-list builder, add one controller package. Check name, size, suffix and full hash on every request. |
| player-runtime-bundle.md | 7 | Four-slot runtime bundle, installed and mounted | full | ADOPT | Four reserved slots loaded a scene. Not four playable bodies. Memory budget scaling is a hypothesis. |
| four-player-allocation-assets.md | 4 | Staged two-to-four allocation files | full | ADOPT (idea) | Counts live in scene data. Raising only the controller arrays is not enough: the game-object package also says 2. |
| player-session-initialization.md | 5 | Player construction reads the online bit early | full | HAVE | Matches JO-INV-13: the online bit changes allocation. We never set it. |
| runtime-archive-builder.md | 10 | Launcher builds the runtime archive on the player's PC from their own files | first part + formats | ADOPT (design) | Own writers for the archive, package and data formats, with pinned source hashes and an atomic write. Fits ADR 0025. Large work package. |
| custom-archive-loading.md | 9 | Mounting an extra archive in the game | first part | ADOPT (design) | Mount needed a flag that gives a readable stream. Four failed trials show the cost of guessing. Check the returned handle, not just non-null. |
| script-bootstrap.md | 4 | Exact-source Lua bootstrap with an execution receipt | full | ADOPT | Verify name, length, suffix and hash on every selection. Receipt: the injected code makes the game parse a unique string. |
| script-load-bridge.md | 5 | Pass-through hook on the Lua loader, then replacement policy | full | HAVE | Same as our T2 observer. Replacement capped at 4 MiB, no Lua state kept. |
| allocation-bridge.md | 6 | Scoped routing of one allocator | full | N/A | Needed only for the game's online path. We do not allocate on the game heap. |
| game-heap-trial.md | 6 | Paired allocate and free trial on the game heap | opening | N/A | Same reason. |
| local-package.md | 6 | Developer package with owned install and backups | opening | HAVE | Our Workbench does this. Keep hash-checked backups. |
| lab-protocol.md | 35 | Contract between loader and lab scripts: config, trigger files, status files | headings + config + trigger section | ADOPT | Scripts create a trigger file, native code consumes it. Native writes a status file atomically. Steps are switchable at run time. |
| single-pc-testing.md | 20 | Two game copies on one PC: mutex suffix, save redirect, controller routing, loopback | first part | ADOPT (design) | Our one-PC lab. They faked a Steam identity and used a stand-in master server. We will not. |
| test-boot.md | 11 | Fast boot to a chosen spot, time and weather; hidden worker | first part | ADOPT (design) | Deterministic start for unattended runs. Gated so a player build can never skip a screen. |
| friend-test.md | 21 | Package for the first two-PC test | first part | HAVE | Install, uninstall, collect-logs with a plain guide. The Workbench covers this. |
| two-pc-play.md | 45 | Two-PC play: share-save, handoff, join code, Steam link | first part + headings | ADOPT (checks) | Both players must be in the same scene first. Saves at the story start continue into a mission co-op cannot join. |
| two-pc-test-2026-10-23.md | 20 | Record of the first real two-PC session | first 12 KB | ADOPT (template) | Free roam failed where Mother Base worked. Vehicle and gun sync bugs. Record shape: status table, works now, per-bug evidence with log lines. |
| link-protocol.md | 33 | Own authenticated link: pairing secret, handshake, versioned wire format | sections 3, 4, 9 + headings | ADOPT (ideas) | Strict decoder. A reject reply only to full-size packets (no amplification). Key never logged. Open risks listed up front. |
| steam-online.md | 71 | Steam transport via the Steam networking messages interface | headings | HAVE | Same transport family as Packline channel 11. Read in full before Sockets work (Silver). |
| steam-packet-adapter.md | 7 | Packet I/O adapter over the older Steam interface | opening | N/A | Superseded by the messages interface. |
| typed-payload-format.md | 14 | Typed player input and pose payloads | opening | HAVE | Same idea as our PLAYER message. Versioned frames. |
| world-sync-design.md | 226 | Shared world: host-committed facts, local AI and perception | goal, authority model, will-not-do list | ADOPT (Silver) | One writer for discrete facts; each PC runs its own world; first terminal state wins. Cost grows with events, not players. |
| world-sync-protocol.md | 217 | World sync phases W0 to W4 | headings only | LATER | Silver. Read when we start world sync. |
| join-fix-phase1-spec.md | 71 | Make a scene mismatch visible; remove the helicopter trap | opening | ADOPT (idea) | Show the partner's mission and location and a linked state in the HUD. |
| join-fix-phase2-spec.md | 90 | Automatic save handoff, chosen by scored candidates | judge verdict | ADOPT (method) | Candidates scored 0 to 10 on stated criteria. The judge found a dead code path in the winner. Use for risky designs. |
| save-handoff.md | 27 | Copy the host's progress to a guest who cannot meet the host | opening | LATER | Needed once two real testers have different saves. |
| debug-menu.md | 50 | F9 debug menu | opening | LATER | Our HUD and Workbench cover most. Spawn and teleport helpers are useful for tests. |
| partner-nametag.md | 19 | Name tag above the partner | opening | LATER | Silver polish. |
| teammate-markers.md | 3 | Teammate marker icon | opening | LATER | Silver polish. |
| mounts.md | 152 | Horse and walker riders | opening | LATER | Platinum. |
| vehicle-ws3.md | 36 | Driver seated in unnamed vehicles | opening | LATER | Platinum. |
| vehicles-companions-design.md | 597 | Vehicles and companions design | opening | LATER | Platinum. Very large; read only when needed. |
| respawn.md | 6 | Two-player death and respawn rules | opening | LATER | Silver. |
| player-team-rules.md | 2 | Player roles | opening | LATER | Silver. |
| dynamite-host-port.md | 5 | Native host admission via the game's online code | opening | AVOID (route) | Online-session route. Hard rule 3. |
| dynamite-integration.md | 7 | Reuse of Dynamite code in the current build | opening | AVOID (code) | GPL with Commons Clause. We copy nothing. |
| client-join.md | 5 | Guest connection via the game's online code | opening | AVOID (route) | Same. |
| host-session-trial.md | 6 | Host session preflight | opening | AVOID (route) | Same. Their early path, later dropped for the offline route. |
| manual-join.md | 3 | Ctrl+F8 join timing | opening | AVOID (route) | Same. |
| full-close.md | 3 | Mission-condition bypass for close | opening | AVOID (route) | Same. |
| preparing-disconnect.md | 2 | Preparing-member teardown | opening | AVOID (route) | Same. |
| session-feedback.md | 5 | In-game host and guest messages | opening | LATER | Plain messages for connection state are a good HUD idea. |
| session-lifecycle.md | 8 | Disconnect handling and teardown | opening | LATER | Read for our own JOIN/LEAVE teardown. |
| termination-boundary.md | 3 | Teardown signal depended on a capped trace | opening | ADOPT (lesson) | Never tie cleanup to a bounded diagnostic counter. |
| mission-thread-handoff.md | 5 | Which thread tears down | opening | LATER | Read when we write teardown. |
| outgoing-scene-cleanup.md | 3 | Cleanup ownership on scene change | opening | LATER | Same. |
| combat-role-rules.md | 5 | Sight, damage, hostage roles | opening | AVOID (code) | Dynamite-derived patches. |
| enemy-targeting.md | 4 | Nearest-player targeting | opening | LATER | The idea scales to N players. Their code is Dynamite-derived. |
| equipment-loading.md | 2 | Remote equipment loading | opening | AVOID (code) | Dynamite-derived. |
| equipment-use.md | 4 | Equipment-use restriction | opening | AVOID (code) | Dynamite-derived. |
| marker-loading.md | 4 | Saved-marker loading guard | opening | AVOID (code) | Dynamite-derived. |
| result-rules.md | 3 | Result submission suppression | opening | AVOID (code) | Dynamite-derived. |
| shared-damage.md | 5 | Guest damage rule | opening | AVOID (code) | Dynamite-derived. |
| soldier-rules.md | 3 | Soldier action updates | opening | AVOID (code) | Dynamite-derived. |
| trap-rules.md | 3 | Trigger predicates | opening | AVOID (code) | Dynamite-derived. |
| evidence/ (3 files) | 336 | Two JSON evidence files and a readme | listing only | N/A | Contains run data. Not read. |
| readme/ (images) | 1800 | Screenshots and logo | listing only | N/A | Not used. |

## Counts

| Tag | Documents |
|---|---|
| ADOPT | 19 |
| AVOID | 16 |
| HAVE | 6 |
| LATER | 24 |
| N/A | 5 |

Documents read in full or by section: 23. The rest were triaged by title and opening, so the index may miss detail in them.
