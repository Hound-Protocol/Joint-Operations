# Contract specs

Generated from `data/contracts.json` by `tools/contracts_md.py`. Edit the JSON, then run the tool.

Every contract has a goal, a deliverable and acceptance criteria. The Quality Department checks each criterion before merging. Difficulty (Easy, Medium, Hard) tells you how demanding a contract is. It is information only: anyone can take any contract. Core contracts are designated for critical-path work and reserved for the Development Department. Each completed contract earns points toward the contractor's grade in its field (E to S++). See [Contributing](../CONTRIBUTING.md) and [departments](https://github.com/Hound-Protocol/hound-protocol-web/blob/main/Lexicon/departments.md).

Joint Operations has a playable Silver 1 (BETA) release. This file remains the planned contract catalogue; a listed item is not automatically live or claimable. A contract is claimable only after the project lead publishes it as an open GitHub issue and activates the live issue board ([HP-SOP-010](guides/HP-SOP-010-publishing-contracts.md)). Foundation entries (IDs starting with F) record earlier project setup work and should not be treated as open tasks unless a current matching issue is published and open. The active delivery priorities are in [Current status & Priority 1](current-status.md).

| ID | Contract | Module | Difficulty | Depends on | Status | People |
|---|---|---|---|---|---|---|
| C01 | Pin game build and set up Windows test rig | testing | 🟢 Easy | — | planned | — |
| C02 | Proton test rig and setup guide | testing | 🟡 Medium | C01 | planned | — |
| C03 | Survey public MGSV modding tools and docs | hooks | 🟡 Medium | — | planned | — |
| C04 | Document mod loading path (Windows) | launcher | 🔴 Hard · Core | C03 | planned | — |
| C05 | Document mod loading path (Proton) | launcher | 🟡 Medium · Core | C04 | planned | — |
| C06 | Player and companion representation notes | hooks | 🔴 Hard · Core | C04 | planned | — |
| C07 | Mother Base roster notes | hooks | 🟡 Medium | C04 | planned | — |
| C08 | State inventory and sync priorities | session | 🟡 Medium | C06 | planned | — |
| C09 | Spike: GameNetworkingSockets, Steam Messages vs Sockets | net | 🔴 Hard | — | planned | — |
| C10 | Simulate 16 clients and measure bandwidth | net | 🟡 Medium | C09 | planned | — |
| C11 | Partner simulator and UDP test transport for one-PC multiplayer tests | testing | 🔴 Hard | — | planned | — |
| C12 | Bad-network test profiles (clumsy, tc netem) | testing | 🟢 Easy | — | planned | — |
| C13 | Summarize networking playbook in our own words | docs | 🟢 Easy | — | done | — |
| C14 | Draft Steam App ID and rights position | legal | 🟡 Medium | — | planned | — |
| C15 | Publish Phase 1 contracts as GitHub issues | web | 🟢 Easy | — | planned | — |
| C16 | Lobby app wireframes | lobby | 🟡 Medium | — | planned | — |
| C17 | Mod API draft v0 | modapi | 🔴 Hard | C08 | planned | — |
| C18 | Join and leave feasibility notes | hooks | 🔴 Hard | C06 | planned | — |
| C19 | Engine session spike: can 3+ players join? | session | 🔴 Hard · Core | C04 | planned | — |
| C20 | Steam interfaces from inside the game (rig test) | net | 🟡 Medium · Core | C04 | planned | — |
| C21 | Join links: Steam lobby links and launch arguments | launcher | 🟡 Medium | C20 | planned | — |
| C22 | Website accessibility pass | web | 🟢 Easy | — | planned | — |
| C23 | HUD design for the detection status | lobby | 🟡 Medium | — | planned | — |
| C24 | Session Browser against a mock registry | web | 🟡 Medium | — | planned | — |
| C25 | Player FAQ | docs | 🟢 Easy | — | planned | — |
| C26 | Engine terms glossary | docs | 🟡 Medium | C03 | planned | — |
| C27 | Steam Deck and Bazzite test checklist | testing | 🟡 Medium | C02 | planned | — |
| C28 | Alert phases and enemy perception notes | hooks | 🔴 Hard | C03 | planned | — |
| C29 | Mission flow and checkpoint notes | hooks | 🟡 Medium | C03 | planned | — |
| C30 | Third-party notices | legal | 🟢 Easy | — | planned | — |
| F01 | Bans (LV0) across linked accounts and the public roster | web | 🟡 Medium | — | done | Forge77 (with Claude) |
| F02 | Handbook folders and button previews | web | 🟡 Medium | — | done | Forge77 (with Claude) |
| F03 | Contribution guidelines in the Handbook | docs | 🟢 Easy | — | done | Forge77 (with Claude) |
| F04 | Link previews with their own thumbnail for every page | web | 🟡 Medium | — | claimed | Forge77 (with Claude) |
| F05 | Profile page entrance animation | web | 🟢 Easy | — | claimed | Forge77 (with Claude) |
| F06 | Records key and the owner's signed card | legal | 🟢 Easy | — | claimed | Forge77 |
| F07 | Branch protection on main | legal | 🟢 Easy | — | claimed | Forge77 |
| F08 | Steam sign-in for sessions, linked to the Hound ID | lobby | 🔴 Hard | — | planned | — |
| F09 | Handbook wording: Policies are Rules & Standards | docs | 🟢 Easy | — | done | Forge77 (with Claude) |
| F10 | Guest pass list for every LV7: active, expired, revoked, delete | web | 🟢 Easy | — | done | Forge77 (with Claude) |
| F11 | Certificates of service | web | 🟡 Medium | — | done | Forge77 (with Claude) |
| F12 | Hotfix: contract board fits the frame, headers aligned, smaller sign-in window | web | 🟢 Easy | — | done | Forge77 (with Claude) |
| F13 | Handbook open animation, owner on the roster | web | 🟢 Easy | — | done | Forge77 (with Claude) |
| F14 | Deploy without the package mirror; incidents close themselves | web | 🟢 Easy | — | done | Forge77 (with Claude) |
| F15 | Tester's Field Manual | docs | 🟢 Easy | — | done | Forge77 (with Claude) |
| F16 | Dev Log inside Documentation; Access Credential cards | web | 🟢 Easy | — | done | Forge77 (with Claude) |
| F17 | Steady drawers; Docs and Handbook open on their overview | web | 🟢 Easy | — | done | Forge77 (with Claude) |
| F18 | Classification stamps; the Dev Log as a document | web | 🟢 Easy | — | done | Forge77 (with Claude) |
| F19 | LV1 for visitors, guest pass requests, messages | web | 🟡 Medium | — | done | Forge77 (with Claude) |
| F20 | About: Start here triangle; FAQ as a document | web | 🟢 Easy | — | done | Forge77 (with Claude) |
| F21 | Messages clear themselves; one clearance message | web | 🟢 Easy | — | done | Forge77 (with Claude) |
| F22 | Site 1.0.0: two version lines, security policy, accessibility, relay health | web | 🟡 Medium | — | done | Forge77 (with Claude) |
| F23 | Every section readable at LV1; acting asks for LV2 | web | 🟢 Easy | — | done | Forge77 (with Claude) |
| F24 | Keep me signed in on this device (opt-in, 24 h) | web | 🟢 Easy | — | done | Forge77 (with Claude) |
| F25 | Guest Pass 2.0: short GC links, four clearances, one device, extensions, history | web | 🔴 Hard | — | done | Forge77 (with Claude) |
| F26 | Site 1.3.1: clearer clearance windows and firewall help | web | 🟢 Easy | — | done | Forge77 (with Claude) |
| F27 | Site 1.4.0: Docs opens on a choice of zones, distinct zone buttons | web | 🟢 Easy | — | done | Forge77 (with Claude) |
| F28 | Site 1.5.0: position marker beside the right ruler | web | 🟢 Easy | — | done | Forge77 (with Claude) |
| F29 | Site 1.6.0: Join Discord button in Discord documents | web | 🟢 Easy | — | done | Forge77 (with Claude) |
| F30 | Site 1.7.0: Hound Protocol's projects on the Team page | web | 🟢 Easy | — | done | Forge77 (with Claude) |
| F31 | Site 1.7.1: move the projects section to the Hound Protocol website | web | 🟢 Easy | — | done | Forge77 (with Claude) |
| F32 | Site 2.2.0: Probe section on the Download page | web | 🟢 Easy | — | done | Forge77 (with Claude) |
| F33 | Site 2.2.1: probe reports go to #probe-reports | web | 🟢 Easy | — | done | Forge77 (with Claude) |
| F34 | Site 2.4.0: sign in with GitHub, Steam or Discord (ADR 0022) | web | 🟡 Medium | — | done | Forge77 (with Claude) |
| F35 | Probe 5-0B: link light and connection test before the game | testing | 🟡 Medium | — | done | Forge77 (with Claude) |
| F36 | Probe 5-0C: one-click updates, kit versioning, new link window and sounds, loader hardening | testing | 🔴 Hard | — | done | Forge77 (with Claude) |
| F37 | Site 2.4.1: Download page reads versioned probe tags and mentions Update now | web | 🟢 Easy | — | done | Forge77 (with Claude) |
| F38 | Probe 5-1A: link quality test, automatic link, partner picker, mistake catchers, single-file kit | testing | 🔴 Hard | — | done | Forge77 (with Claude) |
| F39 | Site 2.4.2: Download page offers one-file kits | web | 🟢 Easy | — | done | Forge77 (with Claude) |
| F40 | Probe 5-1A fixed build 0.9.1: dropped-link re-search, Proton exit, F9 notice, last-game check | testing | 🟡 Medium | — | done | Forge77 (with Claude) |
| F41 | Probe 6-0A: under the hood (code layout, fingerprint, wrapper, rhythm, load address, threads, runtime code, Lua, saves) | testing | 🔴 Hard | — | done | Forge77 (with Claude) |
| F42 | Site 2.4.3: Download page keeps a probe open next to the newest | web | 🟢 Easy | — | done | Forge77 (with Claude) |
| F43 | Probe 6-0B: rhythm via XInput, still-and-move routine, page-level fingerprint, Proton saves, Workbench 0.11.0 | testing | 🔴 Hard | — | done | Forge77 (with Claude) |
| F44 | Probe 6-1A: prove it (guided routine, verdicts, live position, partner distance, auto report) | testing | 🔴 Hard | — | done | Forge77 (with Claude) |
| F45 | Probe 6-2A: who writes the position | testing | 🔴 Hard | — | done | Forge77 (with Claude) |
| F46 | Site 2.4.4: retire Probe 5-1A from the Download page | web | 🟢 Easy | — | done | Forge77 (with Claude) |
| F47 | Probe overlay: in-game HUD design | docs | 🟢 Easy | — | done | Forge77 (with Claude) |
| F48 | Loader 0.6.0: the probe HUD | testing | 🔴 Hard | — | done | Forge77 (with Claude) |
| F49 | Loader 0.6.1 / Workbench 0.13.2: HUD feedback from the first tests | testing | 🟡 Medium | — | done | Forge77 (with Claude) |
| F50 | Probe 6-2B: same field, same spot (loader 0.7.0, Workbench 0.14.0) | testing | 🟡 Medium | — | done | Forge77 (with Claude) |
| F51 | Probe 6-2C: the player object and chat (loader 0.8.0, Workbench 0.15.0) | testing | 🔴 Hard | — | done | Forge77 (with Claude) |
| F52 | Probe 7: camera maths, read-only look-around, memory diff | testing | 🔴 Hard | — | done | Forge77 (with Claude) |
| F53 | Probe 7-1A: camera hunt, class census, pose and clock (read-only) | hooks | 🔴 Hard | — | done | Forge77 (with Claude) |
| F54 | HUD: complete controls list and panel-vanish fix | launcher | 🟡 Medium | — | done | Forge77 (with Claude) |
| F55 | Probe 7-1A fixed build: named routine panel, Saira HUD, F10 and frame fixes | launcher | 🟡 Medium | — | done | Forge77 (with Claude) |
| F57 | Packline core, first slice: framing, first messages, smoothing (host tests) | net | 🟡 Medium | — | planned | — |
| F56 | Bronze route scan (S5a): read-only check of TppPlayer2 and fixed pointers | launcher | 🟡 Medium | — | planned | — |
| F58 | Fix CodeQL format-argument alerts 22 and 23 | hooks | 🟢 Easy | — | done | Forge77 (with Claude) |
| F59 | Site 2.5.0: fix CodeQL alerts in the website code (router, markdown filter, esc) | web | 🟢 Easy | — | done | Forge77 (with Claude) |
| F60 | Fix dependency advisories (zip 9, serde_json 1.0.157), Workbench 0.25.1 | launcher | 🟢 Easy | — | done | Forge77 (with Claude) |
| F64 | Loader 0.18.0 and Workbench 0.26.0 (Bronze 1) | launcher | 🟢 Easy | — | done | Forge77 (with Claude) |
| F65 | Route scan step 2 (loader 0.18.1) | launcher | 🟡 Medium | — | done | Forge77 (with Claude) |
| F66 | Route scan step 3 (loader 0.18.2) | launcher | 🟡 Medium | — | done | Forge77 (with Claude) |
| F67 | Research note: MGO3 and FOB network facts | docs | 🟢 Easy | — | done | Forge77 (with Claude) |
| F68 | Static read of mgsvmgo.exe: facts into research | docs | 🟡 Medium | — | done | Forge77 (with Claude) |
| F69 | Web API and identity draft (ADR 0029) and test harness plan (ADR 0030) | docs | 🟡 Medium | — | done | JDevWebb (with Claude) |
| F71 | Bronze S3: Workbench reshape | launcher | 🟡 Medium | — | claimed | Forge77 (with Claude) |
| F70 | Bronze S4: Packline session handshake and slots | net | 🟡 Medium | — | claimed | Forge77 (with Claude) |
| F72 | Bronze S4: Packline Events lane (delivery, JOIN/LEAVE) | net | 🟡 Medium | — | claimed | Forge77 (with Claude) |
| F74 | Packline: one snapshot per tick (false desync mismatch) | net | 🟢 Easy | — | done | Forge77 (with Claude) |
| F76 | Draft ADR 0032 (Packline umbrella) | docs | 🟢 Easy | — | done | Forge77 (with Claude) |
| F79 | Fix cut-off no-partner hint text | hooks | 🟢 Easy | — | done | Forge77 (with Claude) |
| F80 | Manager probe: watch for changes | hooks | 🟢 Easy | — | done | Forge77 (with Claude) |
| F81 | Manager probe: realization maps | hooks | 🟢 Easy | — | done | Forge77 (with Claude) |
| F82 | ADR 0033: Lua layer allowed | docs | 🟢 Easy | — | done | Forge77 (with Claude) |
| F83 | Research: DDT offline route comparison | docs | 🟢 Easy | — | done | Forge77 (with Claude) |
| F84 | Manager probe: info masks, slots, grid chain | testing | 🟡 Medium | — | done | Forge77 (with Claude) |
| F85 | Manager probe: stage controller, borrow byte, map steps | testing | 🟢 Easy | — | done | Forge77 (with Claude) |
| F87 | ADR 0034: engine hooks and unusual routes allowed | docs | 🟢 Easy | — | done | Forge77 (with Claude) |
| F86 | DDT note: parts 7 to 9 and first live probe | docs | 🟢 Easy | — | done | Forge77 (with Claude) |
| F88 | Work order: second body, drive first | docs | 🟢 Easy | — | done | Forge77 (with Claude) |
| F89 | Hook planner: pinned inline hook, byte level | hooks | 🟡 Medium | — | done | Forge77 (with Claude) |
| F90 | Observer hooks: player-instance setup and Lua chunk load (log only) | hooks | 🟡 Medium | — | done | Forge77 (with Claude) |
| F91 | Chunk identity: SHA-256 in the observer's Lua line, exact-match helper | hooks | 🟡 Medium | — | done | Forge77 (with Claude) |
| F96 | Seeded link impairment model and Packline tests over bad links | net | 🟡 Medium | — | done | Forge77 (with Claude) |
| F95 | Run summary tool: one standard summary of a live run | testing | 🟢 Easy | — | done | Forge77 (with Claude) |
| F94 | Plan update: ladder, slot-route decision, one-PC lab, run record template | docs | 🟢 Easy | — | done | Forge77 (with Claude) |
| F93 | Execution receipt helper (pure) | hooks | 🟢 Easy | — | done | Forge77 (with Claude) |
| F92 | Step switches: named run-time on/off steps (pure module) | hooks | 🟢 Easy | — | done | Forge77 (with Claude) |
| F97 | ADR 0037: launcher, signed updates, web join | docs | 🟢 Easy | — | done | Forge77 (with Claude) |
| F98 | Launcher core: find game on any setup, verify, install, rollback (pure, host-tested) | launcher | 🟡 Medium | — | done | Forge77 (with Claude) |
| F99 | Launcher window in the site style with console, step marks, Done | launcher | 🟡 Medium | — | done | Forge77 (with Claude) |
| F100 | jointops:// link handler for Windows and Linux | launcher | 🟡 Medium | — | done | Forge77 (with Claude) |
| F101 | Signed update manifest and release step | launcher | 🟡 Medium | — | done | Forge77 (with Claude) |
| F102 | Website banner: first-time install package | web | 🟡 Medium | — | done | Forge77 (with Claude) |
| F104 | Rename Lexicon/ to Lexicon/ and keep the website working | docs | 🟢 Easy | — | done | Forge77 (with Claude) |
| F103 | Release manifest builder, signing script, launcher update apply and uninstall window | launcher | 🟡 Medium | — | done | Forge77 (with Claude) |
| F105 | Note: Shak's player-count samples | docs | 🟢 Easy | — | done | Forge77 (with Claude) |
| F106 | Notes: MGO3 vs TPP player systems, more-than-two-players theory | docs | 🟢 Easy | — | done | Forge77 (with Claude) |
| F107 | Per-hook observer switches | hooks | 🟢 Easy | — | done | Forge77 (with Claude) |
| F108 | Fix T2 observer hang with a thunk | hooks | 🟡 Medium | — | done | Forge77 (with Claude) |
| F109 | T1 observer logs the shape of the settings block (read only) | hooks | 🟢 Easy | — | done | Forge77 (with Claude) |
| F110 | T1 observer: settings identity and name chain | hooks | 🟢 Easy | — | done | Forge77 (with Claude) |
| F111 | T1 observer: holder hash test | hooks | 🟢 Easy | — | done | Forge77 (with Claude) |
| F112 | Loader: free_roam_two swap (E3a), off by default | hooks | 🔴 Hard | — | done | Forge77 (with Claude) |
| F113 | Loader: T2 counts package names inside Lua chunks (read only) | hooks | 🟢 Easy | — | done | Forge77 (with Claude) |
| F114 | Loader: T2 scan counts package name pieces | hooks | 🟢 Easy | — | done | Forge77 (with Claude) |
| F115 | T1 observer: callers of the player-instance setup | hooks | 🟢 Easy | — | done | Forge77 (with Claude) |
| F116 | T1 observer: function starts and Lua stack values | hooks | 🟡 Medium | — | done | Forge77 (with Claude) |
| F117 | T3 observer: arguments of the script function in the caller chain | hooks | 🟡 Medium | — | done | Forge77 (with Claude) |
| F118 | Remove the T3 observer; T1 logs the thread; E3f record | hooks | 🟢 Easy | — | done | Forge77 (with Claude) |
| F119 | T1 observer logs where the setup thread starts; E3g record | hooks | 🟢 Easy | — | done | Forge77 (with Claude) |
| F120 | T1 observer: package name check no longer takes a pointer for text | hooks | 🟢 Easy | — | done | Forge77 (with Claude) |
| F121 | E3h test record: setups run as jobs, chain depends on the thread | docs | 🟢 Easy | — | done | Forge77 (with Claude) |
| F122 | E3a2: partial swap mode (four values) behind free_roam_two_mode=1 | hooks | 🟡 Medium | — | done | Forge77 (with Claude) |
| F123 | E3i test record: four-value swap survives, manager gets two elements | docs | 🟢 Easy | — | done | Forge77 (with Claude) |
| F124 | E3a3: per-word swap modes 2 and 3 (four values plus word 3 or word 5) | hooks | 🟡 Medium | — | done | Forge77 (with Claude) |
| F125 | E3j test record: word 3 added to the swap, no crash, no change in who is wanted | docs | 🟢 Easy | — | done | Forge77 (with Claude) |
| F126 | E3k test record: word 5 added to the swap crashes the game | docs | 🟢 Easy | — | done | Forge77 (with Claude) |
| F127 | Manager probe: 1 s look rate and same-object check (read only) | launcher | 🟢 Easy | — | done | Forge77 (with Claude) |
| F128 | Website: close the test-kit panel, point to Discord (Site 2.5.4) | web | 🟢 Easy | — | done | Forge77 (with Claude) |
| F129 | Docs: replace the old 0.1 name with Bronze 1 in living text | docs | 🟢 Easy | — | done | Forge77 (with Claude) |
| F130 | Website: Bronze 1 wording instead of 0.1 (Site 2.5.5) | web | 🟢 Easy | — | done | Forge77 (with Claude) |
| F131 | Website: handbook PDFs print the public address, not 127.0.0.1 (Site 2.5.6) | web | 🟢 Easy | — | done | Forge77 (with Claude) |
| F132 | Website: add Aaron Zhivkov, Security Unit Chief, to the team roster (Site 2.5.7) | web | 🟢 Easy | — | done | Forge77 (with Claude) |
| F133 | Roadmap audit: record finished work, fix stale lines | docs | 🟢 Easy | — | done | Forge77 (with Claude) |
| F134 | Site 2.5.8: flat background, security chief wording | web | 🟢 Easy | — | done | Forge77 (with Claude) |
| F135 | Site 2.5.9: new Hound Protocol logo | web | 🟡 Medium | — | done | Forge77 (with Claude) |
| F136 | Site 2.5.10: route once per hash change, Chromium test on every PR | web | 🟡 Medium | — | done | Forge77 (with Claude) |
| F137 | Roadmap: mark the active phase | docs | 🟢 Easy | — | done | Forge77 (with Claude) |
| F138 | Site 2.5.11: active phase in the footer, tidy-up | web | 🟢 Easy | — | done | Forge77 (with Claude) |
| F139 | Site 2.5.12: new Joint Operations logo | web | 🟡 Medium | — | done | Forge77 (with Claude) |
| F140 | Site 2.5.13: signed staff cards verify on profiles | web | 🟡 Medium | — | done | Forge77 (with Claude) |
| F141 | Site 2.5.14: clearer Hound Protocol description | web | 🟢 Easy | — | done | Forge77 (with Claude) |
| F142 | Record E3l baseline read (2026-12-14) | testing | 🟢 Easy | — | done | Forge77 (with Claude) |
| F143 | Loader: E3m manager watch, read only (who writes the wanted ids) | hooks | 🟡 Medium | — | done | Forge77 (with Claude) |
| F144 | Record E3m manager watch run (2026-12-14) | testing | 🟢 Easy | — | done | Forge77 (with Claude) |
| F145 | Loader: E3n controller watch (extra slot and slot states), read only | hooks | 🟢 Easy | — | done | Forge77 (with Claude) |
| F146 | E3n2: controller watch windows re-open per manager, 60 s, thread diagnostics | testing | 🟡 Medium | — | done | Forge77 (with Claude) |
| F147 | Research: E3n controller watch run record | docs | 🟢 Easy | — | done | Forge77 (with Claude) |
| F148 | Licence headers on all source files | legal | 🟡 Medium | — | done | Forge77 (with Claude) |
| F149 | Research: E3o controller watch run record | docs | 🟢 Easy | — | done | Forge77 (with Claude) |
| F150 | E3p: watch re-arm every 500 ms and count threads that lost the watch | testing | 🟢 Easy | — | done | Forge77 (with Claude) |
| F151 | Private lab repository for new second-slot research | docs | 🟡 Medium | — | done | Forge77 (with Claude) |
| F152 | Research: E3p run (full record in the private lab) | docs | 🟢 Easy | — | done | Forge77 (with Claude) |
| F153 | E3q: registers and thread start at the first watch hits | hooks | 🟡 Medium | — | done | Forge77 (with Claude) |
| F154 | Move probe and watch code to the private lab | hooks | 🟡 Medium | — | done | Forge77 (with Claude) |
| F155 | No donations: remove the donation plan from the docs (ADR 0039) | legal | 🟢 Easy | — | done | Forge77 (with Claude) |
| F156 | Site 2.5.15: no donation search terms, no funding role text | web | 🟢 Easy | — | done | Forge77 (with Claude) |
| F157 | ADR 0040: reuse of DDT author's code with permission | legal | 🟢 Easy | — | done | Forge77 (with Claude) |
| F158 | ADR 0040 update: lift the DDT release block | legal | 🟢 Easy | — | done | Forge77 (with Claude) |
| F159 | Archive tools: adopt Taylor's QAR/FPK/FOX2 code, own jo-arc tool | launcher | 🟡 Medium | — | done | Forge77 (with Claude) |
| F160 | jo-arc write commands: fpk-remove, fpk-add, qar-build | launcher | 🟢 Easy | — | done | Forge77 (with Claude) |
| F161 | Credit the DDT author and Dynamite; record the licence plan (ADR 0040 update) | docs | 🟢 Easy | — | done | Forge77 (with Claude) |
| F162 | Adopt DDT as a whole: ADR 0041, policy, credits | docs | 🟡 Medium | — | done | Forge77 (with Claude) |
| F163 | Import DDT snapshot into ddt/ (ADR 0041) | docs | 🟡 Medium | — | done | Forge77 (with Claude) |
| F164 | Wording: Joint Operations keeps its own name and symbols (ADR 0041) | docs | 🟢 Easy | — | done | Forge77 (with Claude) |
| F165 | Windows build workflow for the DDT snapshot | testing | 🟡 Medium | — | claimed | Forge77 (with Claude) |
| F167 | DDT build workflow: SDK folder workaround | testing | 🟢 Easy | — | done | Forge77 (with Claude) |
| F166 | First hard-rule review of the DDT snapshot | docs | 🟡 Medium | — | done | Forge77 (with Claude) |
| F168 | DDT build with release settings; build record | testing | 🟢 Easy | — | done | Forge77 (with Claude) |
| F169 | DDT launcher: update address points to our repository | launcher | 🟢 Easy | — | done | Forge77 (with Claude) |
| F170 | DDT CI builds the player zip | launcher | 🟢 Easy | — | done | Forge77 (with Claude) |
| F171 | DDT tests in CI | testing | 🟢 Easy | — | done | Forge77 (with Claude) |
| F172 | DDT: own logo source and test record | testing | 🟢 Easy | — | done | Forge77 (with Claude) |
| F173 | DDT release workflow, silver-1a notes | launcher | 🟢 Easy | — | done | Forge77 (with Claude) |
| F174 | Roadmap and ADR 0042 for Silver 1-A | docs | 🟢 Easy | — | done | Forge77 (with Claude) |
| F175 | Website 2.6.0: download opens | web | 🟢 Easy | — | done | Forge77 (with Claude) |
| F176 | silver-1a is Taylor's unchanged DDT 0.15.4 | launcher | 🟢 Easy | — | done | Forge77 (with Claude) |
| F177 | Website 2.6.1: download page tidy | web | 🟢 Easy | — | done | Forge77 (with Claude) |
| F178 | Website 2.6.2 and release titles | web | 🟢 Easy | — | done | Forge77 (with Claude) |
| F179 | Website 2.6.3: roadmap synchronization status | web | 🟢 Easy | — | done | Forge77 (with Claude) |
| F180 | Silver 1-A: first Windows PC launcher smoke test | testing | 🟢 Easy | — | done | Forge77 |
| F181 | Site 2.6.4: version in preview image URLs | web | 🟢 Easy | — | done | Forge77 (with Claude) |
| F182 | Launcher look: Joint Operations name, website palette and fonts | launcher | 🟢 Easy | — | claimed | Forge77 (with Claude) |
| F183 | Workflow: launcher screenshots | testing | 🟢 Easy | — | claimed | Forge77 (with Claude) |
| F184 | Launcher interface simulator | launcher | 🟢 Easy | — | done | Forge77 (with Claude) |
| F185 | Launcher simulator: HUD style and new logo | launcher | 🟢 Easy | — | done | Forge77 (with Claude) |
| F186 | Website: docs search keeps its highlight (Site 2.6.5) | web | 🟢 Easy | — | done | Forge77 (with Claude) |
| F187 | Launcher: finds Steam and MGSV on Wine, Proton and any drive; installs itself into the game folder | launcher | 🟢 Easy | — | done | Forge77 (with Claude) |
| F188 | Launcher: chosen Steam folder wins; one folder under two spellings counts once | launcher | 🟢 Easy | — | done | Forge77 (with Claude) |
| F189 | Launcher: Play finds the Steam account under Wine without registry keys | launcher | 🟢 Easy | — | done | Forge77 (with Claude) |
| F190 | Launcher: Update follows the tier releases (silver-1d, silver-1e ...) | launcher | 🟡 Medium | — | done | Forge77 (with Claude) |
| F191 | Native Linux launcher (jo-launcher) | launcher | 🔴 Hard | — | done | Forge77 (with Claude) |
| F192 | Website 2.6.6: Linux download label | web | 🟢 Easy | — | done | Forge77 (with Claude) |
| F193 | Silver HUD simulator | launcher | 🟡 Medium | — | done | Forge77 (with Claude) |
| F194 | Team page: Community Manager role for Aaron Zhivkov | web | 🟢 Easy | — | done | Forge77 (with Claude) |
| F195 | Download page: Launcher name without DDT | web | 🟢 Easy | — | done | Forge77 (with Claude) |
| F196 | Launcher version 0.9.0 | launcher | 🟢 Easy | — | done | Forge77 (with Claude) |
| F197 | Silver HUD simulator: chat | web | 🟢 Easy | — | done | Forge77 (with Claude) |
| F198 | MultiHUD in the DDT overlay (status, toasts, SYNC) | hooks | 🟡 Medium | — | done | Forge77 (with Claude) |
| F199 | MultiHUD lean in the DDT overlay | hooks | 🟡 Medium | — | done | Forge77 (with Claude) |
| F201 | Silver 1-G release notes | docs | 🟢 Easy | — | done | Forge77 (with Claude) |
| F200 | Partner chat in the MultiHUD (channel 2, off by default) | hooks | 🔴 Hard | — | done | Forge77 (with Claude) |
| F202 | P1-11 acceptance record and 0.15.4 baseline | testing | 🟢 Easy | — | done | Forge77, OutlawMugen (with Claude) |
| F203 | Website 2.6.9: Silver 1-G, Launcher 0.9.0, roadmap phase fix | web | 🟢 Easy | — | done | Forge77 (with Claude) |
| F207 | HUD colour fix and chat on by default | hooks | 🟢 Easy | — | done | Forge77 (with Claude) |
| F208 | Nametag redesign (Silver look) and vehicle height | hooks | 🟢 Easy | — | done | Forge77 (with Claude) |
| F209 | Hide the partner puppet when the link is lost | session | 🟢 Easy | — | done | Forge77 (with Claude) |
| F211 | CQC strike clip candidates for the partner puppet | hooks | 🟡 Medium | — | done | Forge77 (with Claude) |
| F212 | Read-only truck boarding watch (door_watch) | hooks | 🟢 Easy | — | done | Forge77 (with Claude) |
| F213 | Four-slot census (lab, read-only) | hooks | 🟡 Medium | — | done | Forge77 (with Claude) |
| F210 | Friendly hit drop reasons in the log | session | 🟢 Easy | — | done | Forge77 (with Claude) |
| F205 | Animals and prisoners sync: design and stage 1 (#409) | net | 🟡 Medium | — | done | Forge77 (with Claude) |
| F206 | Vehicle sound diagnostics: why the client hears no partner vehicle | hooks | 🟢 Easy | — | done | Forge77 (with Claude) |
| F204 | Proton: say which Steam gate failed (loader 0.9.1, first step) | hooks | 🟡 Medium | — | done | Forge77 (with Claude) |
| F214 | Silver 1-G Hotfix v1 release notes | docs | 🟢 Easy | — | done | Forge77 (with Claude) |
| F215 | Silver 1-H release notes | docs | 🟢 Easy | — | done | Forge77 (with Claude) |
| F216 | P1-11 candidate run record, 2026-12-19 | testing | 🟢 Easy | — | done | OutlawMugen (with Claude) |
| F217 | Draft ADR 0045 and restart plan (own runtime, no DDT base) | docs | 🟢 Easy | — | done | Forge77 (with Claude) |

## C01
**Pin game build and set up Windows test rig**  
Module: testing · Difficulty: 🟢 Easy · Skills: Windows, docs

**Goal.** Have one Windows machine that runs the exact game build we target, set up the same way every time.

**Deliverable.** research/environment.md (Windows section)

**Acceptance criteria**
- Game build 1.0.15.4 confirmed: exe file version and SHA-256 of mgsvtpp.exe recorded
- Steam auto-update risk noted, and how to stay on the pinned build
- Clean setup steps from install to main menu, reproducible by a second person
- No game files or extracted assets in the repository

Background: [R1](phase1-research-plan.md)

## C02
**Proton test rig and setup guide**  
Module: testing · Difficulty: 🟡 Medium · Skills: Linux, Proton · Depends on: C01

**Goal.** Have a Linux machine with Proton that runs the same build, with a setup guide.

**Deliverable.** research/environment.md (Proton section)

**Acceptance criteria**
- Distro, Steam client build and Proton version recorded
- Rig checklist in research/proton.md completed, results written down
- A dummy dinput8.dll writes a log line under Proton with the documented launch option
- Proton Experimental and latest GE-Proton both tried, differences noted

Background: [R1](phase1-research-plan.md), [r-proton](../research/proton.md)

## C03
**Survey public MGSV modding tools and docs**  
Module: hooks · Difficulty: 🟡 Medium · Skills: Research

**Goal.** Confirm on a rig the tool list from desk research, and find the community docs we can learn from.

**Deliverable.** research/file-formats-and-tools.md (rig-verified)

**Acceptance criteria**
- Each listed tool opened on build 1.0.15.4, with tool version and result
- License of each tool recorded (reuse allowed, use only, or unknown)
- Locations of mission scripts and player-related Lua listed (archive paths only, no content)

Background: [r-formats](../research/file-formats-and-tools.md), [r-modding](../research/modding-ecosystem.md)

## C04
**Document mod loading path (Windows)**  
Module: launcher · Difficulty: 🔴 Hard (Core: Development Department) · Skills: Reverse engineering, C++ · Depends on: C03

**Goal.** Know exactly how our native code gets into the game on Windows, alone and alongside IHHook.

**Deliverable.** `research/loading.md`

**Acceptance criteria**
- A test DLL loads as a dinput8 proxy and logs its start
- A test plugin loads through IHHook's plugins folder (if the interface is suitable), or the reason it is not
- Load order and timing relative to the game's Lua start recorded
- Recommendation for ADR 0004 with evidence

Background: [R2](phase1-research-plan.md), [adr-0004](decisions/0004-loader.md), [r-launch](../research/launch-and-second-player.md)

## C05
**Document mod loading path (Proton)**  
Module: launcher · Difficulty: 🟡 Medium (Core: Development Department) · Skills: Reverse engineering, Linux · Depends on: C04

**Goal.** The same loading path, confirmed under Proton.

**Deliverable.** research/loading.md (Proton section)

**Acceptance criteria**
- Both load paths from C04 tested under Proton
- Any differences in timing, file paths or logging recorded
- Exact launch options players need, ready to paste

Background: [R2](phase1-research-plan.md), [r-proton](../research/proton.md), [r-launch](../research/launch-and-second-player.md)

## C06
**Player and companion representation notes**  
Module: hooks · Difficulty: 🔴 Hard (Core: Development Department) · Skills: Reverse engineering · Depends on: C04

**Goal.** Understand how the player character and companions are created and controlled, and whether more controllable characters can exist.

**Deliverable.** `research/players.md`

**Acceptance criteria**
- Lua and native entry points involved in player and buddy spawn listed (names and archive paths, no copied code)
- Whether a second controllable character can exist in free roam: yes, no or unknown, with evidence
- How FOB and MGO create additional players, as far as observable
- Confidence marked for every claim

Background: [R3](phase1-research-plan.md), [adr-0007](decisions/0007-host-authority.md), [r-launch](../research/launch-and-second-player.md), [r-state](../research/state-inventory.md)

## C07
**Mother Base roster notes**  
Module: hooks · Difficulty: 🟡 Medium · Skills: Reverse engineering · Depends on: C04

**Goal.** Understand how Mother Base staff are stored and selected, so clients can join as roster staff.

**Deliverable.** `research/roster.md`

**Acceptance criteria**
- Where roster data lives at runtime and in the save, as far as observable
- How a staff member is chosen for deployment and what defines their look and skills
- Proposal for mapping client slots to roster staff

Background: [R5](phase1-research-plan.md), [adr-0007](decisions/0007-host-authority.md)

## C08
**State inventory and sync priorities**  
Module: session · Difficulty: 🟡 Medium · Skills: Netcode, research · Depends on: C06

**Goal.** List every piece of state that must sync, ranked by cost and value.

**Deliverable.** `research/state-inventory.md`

**Acceptance criteria**
- Table of state items: owner (host or client), update rate, size estimate, priority
- Covers players, enemies, vehicles, world objects, mission flags, time and weather, plus the shared detection status and who has joined it (ADR 0012)
- Bandwidth estimate per player at 16 players
- Reviewed by the networking module owner

Background: [R4](phase1-research-plan.md), [r-netcode](../research/networking-playbook-summary.md), [r-state](../research/state-inventory.md)

## C09
**Spike: GameNetworkingSockets, Steam Messages vs Sockets**  
Module: net · Difficulty: 🔴 Hard · Skills: C++, networking

**Goal.** Prove the transport outside the game: open-source GameNetworkingSockets and Steam networking side by side.

**Deliverable.** tools/spikes/net/ and research/networking-spike.md

**Acceptance criteria**
- Builds on Windows and Linux from a clean checkout with written steps
- Reliable and unreliable messages between two machines on both paths
- Messages vs Sockets compared: API fit, NAT behavior, latency
- Confirms or overturns the proposed ADR 0018 (Sockets) for ADR 0003

Background: [R7](phase1-research-plan.md), [adr-0003](decisions/0003-transport.md), [r-steam](../research/steam-networking.md), [r-steam-api](../research/steam-networking-api.md), [adr-0018](decisions/0018-steam-networking-sockets.md)

## C10
**Simulate 16 clients and measure bandwidth**  
Module: net · Difficulty: 🟡 Medium · Skills: C++, tooling · Depends on: C09

**Goal.** Measure what 16 clients cost.

**Deliverable.** `research/performance.md`

**Acceptance criteria**
- Simulator runs 1 host and 15 clients on one machine
- Bandwidth and CPU at 2, 4, 8 and 16 players, with the state model from C08
- Results under the bad-network profiles from C12

Background: [R9](phase1-research-plan.md)

## C11
**Partner simulator and UDP test transport for one-PC multiplayer tests**  
Module: testing · Difficulty: 🔴 Hard · Skills: C++

**Goal.** Exercise the JO session and event protocol on one PC without a second Steam account or a mock Steam DLL.

**Deliverable.** `tools/harness/partner-simulator/`

**Acceptance criteria**
- A partner simulator exchanges the current Packline handshake, movement and event messages through the harness UDP test transport.
- Tests cover join, leave, timeout, reconnect, event acknowledgement and loss without a second Steam account.
- The simulator and UDP test path are harness/development-only and never enter player releases.

Background: [R8](phase1-research-plan.md)

## C12
**Bad-network test profiles (clumsy, tc netem)**  
Module: testing · Difficulty: 🟢 Easy · Skills: Tooling

**Goal.** Repeatable bad-network conditions for testing.

**Deliverable.** `tools/netprofiles/`

**Acceptance criteria**
- Profiles for good, average and bad connections (latency, jitter, loss)
- Scripts for clumsy (Windows) and tc netem (Linux)
- One-line usage in research/test-harness.md

Background: [R8](phase1-research-plan.md)

## C13
**Summarize networking playbook in our own words**  
Module: docs · Difficulty: 🟢 Easy · Skills: Writing

**Goal.** Summarize the networking playbook in our own words.

**Deliverable.** `research/networking-playbook-summary.md`

**Acceptance criteria**
- Done. Kept here as an example of a finished small contract

Background: [r-netcode](../research/networking-playbook-summary.md)

## C14
**Draft Steam App ID and rights position**  
Module: legal · Difficulty: 🟡 Medium · Skills: Research

**Goal.** A written position on using MGSV's Steam App ID, our license and donations.

**Deliverable.** Lexicon/legal.md update

**Acceptance criteria**
- Position on App ID 287700 with sources, and the question drafted for Valve support
- License recommendation matched to ADR 0005
- Donation policy matched to the funding stance
- Marked clearly as not legal advice

Background: [R10](phase1-research-plan.md), [adr-0005](decisions/0005-license.md), [r-legal](../research/legal-landscape.md)

## C15
**Publish Phase 1 contracts as GitHub issues**  
Module: web · Difficulty: 🟢 Easy · Skills: GitHub

**Goal.** Move the planned contracts onto GitHub so people can claim them.

**Deliverable.** GitHub issues with labels

**Acceptance criteria**
- One issue per contract with goal, deliverable and acceptance checklist
- Labels contract, module:<name> and size:<S/M/L> set
- Dependencies linked by issue number
- The website board switches to live issues

Background: [contributing](../CONTRIBUTING.md)

## C16
**Lobby app wireframes**  
Module: lobby · Difficulty: 🟡 Medium · Skills: UI design

**Goal.** Wireframes for the lobby and session screens.

**Deliverable.** Lexicon/design/lobby/ (images plus notes)

**Acceptance criteria**
- Host flow: create session, invite, start
- Player flow: join, gear selection, deploy
- Fits ADR 0008 stage 1 (invite links)
- Works with keyboard and gamepad

Background: [adr-0008](decisions/0008-browser-launch.md)

## C17
**Mod API draft v0**  
Module: modapi · Difficulty: 🔴 Hard · Skills: API design · Depends on: C08

**Goal.** First draft of the API other mods use to work with Joint Operations.

**Deliverable.** `Lexicon/modapi.md`

**Acceptance criteria**
- Events, sync hooks and versioning rules drafted
- Two example use cases written out
- Compatibility stance on Infinite Heaven

Background: [r-modding](../research/modding-ecosystem.md)

## C18
**Join and leave feasibility notes**  
Module: hooks · Difficulty: 🔴 Hard · Skills: Reverse engineering · Depends on: C06

**Goal.** Can players join and leave mid-session in a way that fits the game world?

**Deliverable.** `research/join-leave.md`

**Acceptance criteria**
- In-game arrival and departure mechanisms listed (helicopter, Fulton, others)
- Feasibility for mid-mission join and leave, with known unknowns
- What happens to a leaving client's staff member

Background: [R6](phase1-research-plan.md)

## C19
**Engine session spike: can 3+ players join?**  
Module: session · Difficulty: 🔴 Hard (Core: Development Department) · Skills: Reverse engineering, networking · Depends on: C04

**Goal.** Find out whether the engine's own multiplayer layer can run a free-roam session with three or more players. This decides ADR 0002.

**Deliverable.** `research/engine-session-spike.md`

**Acceptance criteria**
- Time-boxed to two weeks, with a result either way
- Whether a session with 3+ players starts: yes, no or partly, with logs
- What blocks it, if anything
- No Konami online services contacted at any point

Background: [R12](phase1-research-plan.md), [adr-0002](decisions/0002-integration-strategy.md), [r-engine](../research/game-and-engine.md), [r-launch](../research/launch-and-second-player.md)

## C20
**Steam interfaces from inside the game (rig test)**  
Module: net · Difficulty: 🟡 Medium (Core: Development Department) · Skills: C++, Steamworks · Depends on: C04

**Goal.** Run the R13 rig test: confirm that current Steam networking interfaces are reachable from inside the game on Windows and Proton.

**Deliverable.** research/steam-interfaces.md (results section)

**Acceptance criteria**
- All six test steps in the note run on Windows and Proton
- Pass or fail recorded per step, with Steam client and Proton versions
- Which callback approach works
- ADR 0003 updated with the result

Background: [R13](phase1-research-plan.md), [r-steam-interfaces](../research/steam-interfaces.md), [adr-0003](decisions/0003-transport.md), [adr-0018](decisions/0018-steam-networking-sockets.md)

## C21
**Join links: Steam lobby links and launch arguments**  
Module: launcher · Difficulty: 🟡 Medium · Skills: Testing, Linux · Depends on: C20

**Goal.** Run the R14 rig tests for joining from a website.

**Deliverable.** research/browser-launch.md (results section)

**Acceptance criteria**
- Whether launch arguments reach the game through Konami's launcher
- steam:// and a dummy jointops:// link tested from native and Flatpak browsers on Linux
- Results feed ADR 0008

Background: [R14](phase1-research-plan.md), [r-browser-launch](../research/browser-launch.md), [adr-0008](decisions/0008-browser-launch.md)

## C22
**Website accessibility pass**  
Module: web · Difficulty: 🟢 Easy · Skills: HTML, CSS, screen readers

**Goal.** Make every page of the website usable by keyboard and screen reader, with readable contrast.

**Deliverable.** Pull request with fixes, and a short report in research/accessibility.md

**Acceptance criteria**
- Every page and control reachable and usable with the keyboard alone
- Text contrast meets WCAG AA on all pages
- Tested with one screen reader (NVDA, Orca or VoiceOver); findings written down
- No visual regressions in the browser smoke test

Background: [brand](https://github.com/Hound-Protocol/hound-protocol-web/blob/main/Lexicon/brand.md)

## C23
**HUD design for the detection status**  
Module: lobby · Difficulty: 🟡 Medium · Skills: UI design, MGSV

**Goal.** Design how each player sees the one shared detection status and whether they are part of it.

**Deliverable.** Mockups (vector or hand-built, no generative AI art) and notes in Lexicon/design/alert-hud.md

**Acceptance criteria**
- Shows Hidden, Searched for and Detected, and which players are in the alert
- Fits the game's own HUD style without copying Konami assets
- Readable at 1080p and on Steam Deck
- Reviewed against ADR 0012

Background: [adr-0012](decisions/0012-shared-alert.md)

## C24
**Session Browser against a mock registry**  
Module: web · Difficulty: 🟡 Medium · Skills: JavaScript, JSON

**Goal.** Make the website's Session Browser read sessions from a mock of the planned session registry API.

**Deliverable.** A mock registry JSON and the Session Browser changes, behind the existing data hook

**Acceptance criteria**
- Mock follows the registry sketch in ADR 0008
- Search, region filter, sorting and Hide full work on mock data
- Empty and error states stay calm and clear
- Smoke test passes in all three engines

Background: [adr-0008](decisions/0008-browser-launch.md), [r-browser-launch](../research/browser-launch.md)

## C25
**Player FAQ**  
Module: docs · Difficulty: 🟢 Easy · Skills: Writing

**Goal.** Answer the questions new players will ask, in plain words.

**Deliverable.** Lexicon/faq.md, linked from the Player Guide

**Acceptance criteria**
- At least 15 questions: install, hosting, joining, saves, Linux, safety, Konami servers
- Answers match the Player Guide and the ADRs
- Follows the documentation style guide (HP-GDE-005)

Background: [glossary](glossary.md)

## C26
**Engine terms glossary**  
Module: docs · Difficulty: 🟡 Medium · Skills: Research, writing · Depends on: C03

**Goal.** Explain the Fox Engine and MGSV terms the project uses, in our own words.

**Deliverable.** New section in Lexicon/glossary.md

**Acceptance criteria**
- Covers file formats, mission phases, Mother Base units and the terms used in research notes
- Every entry written in our own words, sources linked
- No copied text from other projects

Background: [r-engine](../research/game-and-engine.md), [r-formats](../research/file-formats-and-tools.md)

## C27
**Steam Deck and Bazzite test checklist**  
Module: testing · Difficulty: 🟡 Medium · Skills: Linux, Steam Deck · Depends on: C02

**Goal.** A repeatable checklist for testing on Steam Deck and Bazzite.

**Deliverable.** Section in Lexicon/guides/HP-GDE-004 (Quality and Testing Guide)

**Acceptance criteria**
- Covers install, launch option, controller, performance overlay and suspend/resume
- Run once on real hardware, results recorded
- Known issues listed with workarounds

Background: [r-proton](../research/proton.md)

## C28
**Alert phases and enemy perception notes**  
Module: hooks · Difficulty: 🔴 Hard · Skills: Reverse engineering, Lua · Depends on: C03

**Goal.** Find how the game's alert phases and enemy perception work, and whether they can be driven per player.

**Deliverable.** `research/alert-system.md`

**Acceptance criteria**
- Describes how alert phases change and what triggers them
- Finds where enemy perception picks its target
- States whether per-player targeting with one shared detection status (ADR 0012) looks possible, with evidence
- Clean-room: notes in our own words, no game files

Background: [r-ai](../research/ai-system.md), [adr-0012](decisions/0012-shared-alert.md), [R3](phase1-research-plan.md), [R4](phase1-research-plan.md)

## C29
**Mission flow and checkpoint notes**  
Module: hooks · Difficulty: 🟡 Medium · Skills: Reverse engineering, MGSV · Depends on: C03

**Goal.** Map how a mission starts, checkpoints, fails and ends, so the host can drive it for everyone.

**Deliverable.** `research/mission-flow.md`

**Acceptance criteria**
- Covers deploy, checkpoints, mission fail, extraction and results screen
- Notes which steps a client must follow and which only the host runs
- Clean-room: own words, no game files

Background: [adr-0007](decisions/0007-host-authority.md), [r-engine](../research/game-and-engine.md)

## C30
**Third-party notices**  
Module: legal · Difficulty: 🟢 Easy · Skills: Licenses

**Goal.** List every third-party component we ship and its license.

**Deliverable.** THIRD_PARTY_NOTICES.md

**Acceptance criteria**
- Covers fonts, libraries and tools that end up in releases or on the website
- Each entry has name, version, license and link
- Checked against the project license decision (ADR 0005)

Background: [adr-0005](decisions/0005-license.md), [legal](legal.md)

## F01
**Bans (LV0) across linked accounts and the public roster**  
Module: web · Difficulty: 🟡 Medium · Skills: 

**Goal.** Keep banned people out by GitHub account number across GitHub, Discord and Steam, and list every signed card by clearance.

**Deliverable.** HP-SOP-012, ADR 0019, relay ban check, Team roster

**Acceptance criteria**
- Relay refuses banned GitHub accounts
- Roster lists signed cards by clearance

## F02
**Handbook folders and button previews**  
Module: web · Difficulty: 🟡 Medium · Skills: 

**Goal.** Colour-coded folders for guides, policies and procedures, and a small preview on every button that opens a Handbook document.

**Deliverable.** Handbook and site-wide previews

**Acceptance criteria**
- Sheets fly between folder and grid
- Preview as wide as the button

## F03
**Contribution guidelines in the Handbook**  
Module: docs · Difficulty: 🟢 Easy · Skills: 

**Goal.** One guide that explains exactly how to contribute, linking to Can I Contribute first.

**Deliverable.** HP-GDE-019

**Acceptance criteria**
- Linked from How it works on Contribute

## F04
**Link previews with their own thumbnail for every page**  
Module: web · Difficulty: 🟡 Medium · Skills: 

**Goal.** Every shared link shows its own title, description and a thumbnail drawn by code from our brand.

**Deliverable.** Share pages and generated thumbnails at build time

**Acceptance criteria**
- Each section, guide and document has a share link with its own preview
- Restricted documents get a neutral preview

## F05
**Profile page entrance animation**  
Module: web · Difficulty: 🟢 Easy · Skills: 

**Goal.** Opening the Profile animates its parts in, not only right after signing in.

**Deliverable.** Profile view

**Acceptance criteria**
- No pop-in when opening the Profile

## F06
**Records key and the owner's signed card**  
Module: legal · Difficulty: 🟢 Easy · Skills: 

**Goal.** Create the project's records signing key on the owner's computer and issue the first signed card (HND-0001).

**Deliverable.** records-key.json and staff.json

**Acceptance criteria**
- Key made and kept offline
- HND-0001 verifies on the website

## F07
**Branch protection on main**  
Module: legal · Difficulty: 🟢 Easy · Skills: 

**Goal.** Nobody pushes straight to main; checks and review are required.

**Deliverable.** GitHub settings (github-setup.md)

**Acceptance criteria**
- Checks, Browsers and Contributor standing required, no bypass

## F08
**Steam sign-in for sessions, linked to the Hound ID**  
Module: lobby · Difficulty: 🔴 Hard · Skills: 

**Goal.** Joining a session needs a Steam sign-in linked to the person's GitHub account, so bans reach Steam too.

**Deliverable.** Session registry sign-in (ADR 0008, ADR 0019)

**Acceptance criteria**
- Steam ID linked to the GitHub account
- Banned Steam IDs refused

## F09
**Handbook wording: Policies are Rules & Standards**  
Module: docs · Difficulty: 🟢 Easy · Skills: 

**Goal.** The Policies folder reads Rules & Standards.

**Acceptance criteria**
- Folder description updated

## F10
**Guest pass list for every LV7: active, expired, revoked, delete**  
Module: web · Difficulty: 🟢 Easy · Skills: 

**Goal.** All LV7 profiles list their guest passes by status and can delete expired ones.

**Acceptance criteria**
- Org owners can manage passes
- Expired passes can be deleted

## F11
**Certificates of service**  
Module: web · Difficulty: 🟡 Medium · Skills: 

**Goal.** A signed, printable summary of a person's work that anyone can check.

**Deliverable.** records.py certify, #/verify/HPC-NNNN, ADR 0020

**Acceptance criteria**
- Signature and every record checked in the browser
- Tampering breaks the check

## F12
**Hotfix: contract board fits the frame, headers aligned, smaller sign-in window**  
Module: web · Difficulty: 🟢 Easy · Skills: 

**Goal.** The five fields fit side by side with aligned headers; the GitHub window is as small as GitHub allows.

**Acceptance criteria**
- No board column cut off at 1280px and up
- Header bottom lines aligned

## F13
**Handbook open animation, owner on the roster**  
Module: web · Difficulty: 🟢 Easy · Skills: 

**Goal.** Opening a sheet animates from the Handbook into the reading view; every card holder, the owner included, is on the roster.

**Acceptance criteria**
- Others fade, the sheet centers, pause, zoom in
- Owner's LV7 card on the Team roster

## F14
**Deploy without the package mirror; incidents close themselves**  
Module: web · Difficulty: 🟢 Easy · Skills: 

**Goal.** The website deploys reliably and broken-main incidents close once main is green.

**Deliverable.** pages.yml builds Handbook PDFs in Playwright's image; broken-main.yml closes incidents on success.

**Acceptance criteria**
- A release deploys to the website
- Open broken-main incidents close when Checks pass on main

## F15
**Tester's Field Manual**  
Module: docs · Difficulty: 🟢 Easy · Skills: 

**Goal.** Anyone asked to test knows what to click, what to try to break and how to measure.

**Deliverable.** HP-GDE-020, linked from the Quality Guide and Reporting a Problem.

**Acceptance criteria**
- Covers the website and the game from 0.1
- Benchmark methods with a baseline and recorded numbers

## F16
**Dev Log inside Documentation; Access Credential cards**  
Module: web · Difficulty: 🟢 Easy · Skills: 

**Goal.** One place for all documentation, and cleaner cards.

**Deliverable.** Dev Log as a Documentation zone; cards without chip, renamed, stronger logo.

**Acceptance criteria**
- No Dev Log tab; the Docs tab shows three zones
- Cards read Access Credential

## F17
**Steady drawers; Docs and Handbook open on their overview**  
Module: web · Difficulty: 🟢 Easy · Skills: 

**Goal.** Documentation always starts in the same place and nothing shifts size.

**Deliverable.** Drawer frame fixed; Docs → Overview; Handbook folders first; 1 s sheet opening.

**Acceptance criteria**
- Open and closed drawers have the same frame
- Handbook shows folders first with a hint

## F18
**Classification stamps; the Dev Log as a document**  
Module: web · Difficulty: 🟢 Easy · Skills: 

**Goal.** Readers see at a glance how a Library document is classified; the Dev Log is a plain document.

**Deliverable.** Stamp and warning in the dossier header; Lexicon/devlog.md; Dev Log zone removed.

**Acceptance criteria**
- Not classified / low / high clearance stamps with colours
- Old #/devlog links open the document

## F19
**LV1 for visitors, guest pass requests, messages**  
Module: web · Difficulty: 🟡 Medium · Skills: 

**Goal.** Visitors know their clearance; known people can ask for a guest pass; everyone sees what changed for them.

**Deliverable.** Gate and welcome window, request flow with LV7 approval, messages and profile details in the top bar, 24 h sign-in, relay routes.

**Acceptance criteria**
- LV1 sees No access on gated sections
- A named request can be approved and opens by itself
- Sign-in ends after 24 hours

## F20
**About: Start here triangle; FAQ as a document**  
Module: web · Difficulty: 🟢 Easy · Skills: 

**Goal.** About gets people to the right place fast.

**Deliverable.** Pyramid of four buttons; Lexicon/faq.md.

**Acceptance criteria**
- Overview on top, three guides beneath
- FAQ in the Library

## F21
**Messages clear themselves; one clearance message**  
Module: web · Difficulty: 🟢 Easy · Skills: 

**Goal.** Messages stay tidy and say only what is true.

**Deliverable.** Timer bar and auto-clear; settled-clearance check; old-relay message.

**Acceptance criteria**
- A message clears 20 s after the menu shows it
- Signing in as owner announces only LV7

## F22
**Site 1.0.0: two version lines, security policy, accessibility, relay health**  
Module: web · Difficulty: 🟡 Medium · Skills: 

**Goal.** Version numbers say what they mean; the site is safer, more accessible and checks its relay.

**Deliverable.** Site X.Y.Z line and tags, CSP, a11y fixes, /health, relay and screenshot tests, phone top bar, View Profile.

**Acceptance criteria**
- Release site-v1.0.0 published, not Latest
- No CSP violations on any section
- Relay tests run in Checks

## F23
**Every section readable at LV1; acting asks for LV2**  
Module: web · Difficulty: 🟢 Easy · Skills: 

**Goal.** Visitors see the whole public site; authority stays with sign-in for actions.

**Deliverable.** LV1_OPEN covers all sections; LV2 needed window for claims and downloads.

**Acceptance criteria**
- No No-access window on any section at LV1
- Downloading or claiming at LV1 asks for LV2

## F24
**Keep me signed in on this device (opt-in, 24 h)**  
Module: web · Difficulty: 🟢 Easy · Skills: 

**Goal.** Signed-in people keep their session across tabs when they choose to.

**Deliverable.** Opt-in box in the sign-in window; local storage with the 24 h cap; sign-out in every tab.

**Acceptance criteria**
- Off by default
- Signing out in one tab signs out all tabs

## F25
**Guest Pass 2.0: short GC links, four clearances, one device, extensions, history**  
Module: web · Difficulty: 🔴 Hard · Skills: 

**Goal.** Guest passes that are short to send, claimed once by name, bound to one device, extendable by LV7, with a full history.

**Deliverable.** Relay version 4 and the website's claim window, LV7 desk and history.

**Acceptance criteria**
- A second device is told the pass is in use, and by whom
- Only LV7 approves an extension, one at a time
- Every pass stays in the history

## F26
**Site 1.3.1: clearer clearance windows and firewall help**  
Module: web · Difficulty: 🟢 Easy · Skills: 

**Goal.** Fix the clearance window wording and buttons, explain blocked relays, open sign-in to every GitHub account

**Acceptance criteria**
- Wording fixed; buttons in two rows; blocked relay named with the address to allow; handbook lists addresses; sign-in guide says Any account

## F27
**Site 1.4.0: Docs opens on a choice of zones, distinct zone buttons**  
Module: web · Difficulty: 🟢 Easy · Skills: 

**Goal.** Make the Library and Handbook buttons hard to overlook, and ask users to pick one first

**Acceptance criteria**
- Docs opens on two large zone buttons with icons and textures; zone buttons inside are raised with Switch labels; deep links still work; phone layout stacks

## F28
**Site 1.5.0: position marker beside the right ruler**  
Module: web · Difficulty: 🟢 Easy · Skills: 

**Goal.** Show where you are on long pages, since the scrollbar is hard to see

**Acceptance criteria**
- Marker beside the right ruler, never over its lines, corners or content; hides when the page fits, on phones and narrow screens

## F29
**Site 1.6.0: Join Discord button in Discord documents**  
Module: web · Difficulty: 🟢 Easy · Skills: 

**Goal.** A clear, animated Join Discord button under the opening of every Discord document

**Acceptance criteria**
- Button about 30% wide, centred, Discord blurple, own animated icon; in HP-GDE-008, HP-SOP-008, HP-POL-005 and the Discord Blueprint; print shows the address

## F30
**Site 1.7.0: Hound Protocol's projects on the Team page**  
Module: web · Difficulty: 🟢 Easy · Skills: 

**Goal.** Describe Hound Protocol's two mods and announce its first video game, briefly

**Acceptance criteria**
- Team page lists the game (coming soon, name classified), Joint Operations and Lost Planet 2; description updated on the menu, README, team doc and org profile guide

## F31
**Site 1.7.1: move the projects section to the Hound Protocol website**  
Module: web · Difficulty: 🟢 Easy · Skills: 

**Goal.** Keep this site about Joint Operations; projects belong on the Hound Protocol website

**Acceptance criteria**
- Team page, menu, README, team doc and org guide back to the 1.6.0 wording; Hound Protocol website shows the game and two mods

## F32
**Site 2.2.0: Probe section on the Download page**  
Module: web · Difficulty: 🟢 Easy · Skills: JavaScript, CSS

**Goal.** Testers find, download and run the newest probe from the website, with steps and a way to send reports.

**Deliverable.** joint-operations-web Download page: probe panel fed by the newest probe-* GitHub pre-release

**Acceptance criteria**
- Panel shows the newest probe-* pre-release with Windows and Linux files and its steps
- No release: panel says so, links Discord; page design unchanged otherwise

## F33
**Site 2.2.1: probe reports go to #probe-reports**  
Module: web · Difficulty: 🟢 Easy · Skills: JavaScript

**Goal.** Testers know exactly where to post probe reports.

**Deliverable.** Download page probe steps name #probe-reports

**Acceptance criteria**
- Both probe step lists name #probe-reports

## F34
**Site 2.4.0: sign in with GitHub, Steam or Discord (ADR 0022)**  
Module: web · Difficulty: 🟡 Medium · Skills: 

**Goal.** Visitors can sign in; GitHub is the Hound ID, Steam and Discord are player identities

**Deliverable.** hp-auth Worker, sign-in page, ADR 0022, docs


## F35
**Probe 5-0B: link light and connection test before the game**  
Module: testing · Difficulty: 🟡 Medium · Skills: 

**Goal.** Show testers whether the Steam link works, before and during the game, and record why when it does not

**Deliverable.** loader 0.0.9, jo-linktest, Workbench 0.7.0, test run 7 record


## F36
**Probe 5-0C: one-click updates, kit versioning, new link window and sounds, loader hardening**  
Module: testing · Difficulty: 🔴 Hard · Skills: 

**Goal.** Testers update with one click; the link window is clear on every display; the loader is safer in a crash

**Deliverable.** loader 0.0.10, Workbench 0.8.0, overlay preview tool


## F37
**Site 2.4.1: Download page reads versioned probe tags and mentions Update now**  
Module: web · Difficulty: 🟢 Easy · Skills: 

**Goal.** The Download page shows fixed builds of a probe and points kit owners to one-click updates

**Deliverable.** 13-download.js, browser test


## F38
**Probe 5-1A: link quality test, automatic link, partner picker, mistake catchers, single-file kit**  
Module: testing · Difficulty: 🔴 Hard · Skills: 

**Goal.** Measure game-like traffic between two players and make the link test work without coordination

**Deliverable.** loader 0.1.0, Workbench 0.9.0, linktest via Proton, site Download buttons


## F39
**Site 2.4.2: Download page offers one-file kits**  
Module: web · Difficulty: 🟢 Easy · Skills: 

**Goal.** Testers download one file per system, no unzipping

**Deliverable.** 13-download.js, browser test


## F40
**Probe 5-1A fixed build 0.9.1: dropped-link re-search, Proton exit, F9 notice, last-game check**  
Module: testing · Difficulty: 🟡 Medium · Skills: 

**Goal.** Fix what test run 12 found and show testers what their report says

**Deliverable.** Workbench 0.9.1 and loader 0.1.1, published as probe-5-1a-v0.9.1

**Acceptance criteria**
- Builds reproducible, Workbench tests pass, pre-release published

## F41
**Probe 6-0A: under the hood (code layout, fingerprint, wrapper, rhythm, load address, threads, runtime code, Lua, saves)**  
Module: testing · Difficulty: 🔴 Hard · Skills: 

**Goal.** Learn how the game's code is built and behaves before any change to it

**Deliverable.** Loader 0.2.0 and Workbench 0.10.0, published as probe-6-0a

**Acceptance criteria**
- Builds reproducible, tests pass, a solo dry run by the lead

## F42
**Site 2.4.3: Download page keeps a probe open next to the newest**  
Module: web · Difficulty: 🟢 Easy · Skills: 

**Goal.** Testers can still get Probe 5-1A while Probe 6-0A is newest

**Deliverable.** probesOpen in config.json, Still open panel, smoke test

**Acceptance criteria**
- Smoke test passes in three engines

## F43
**Probe 6-0B: rhythm via XInput, still-and-move routine, page-level fingerprint, Proton saves, Workbench 0.11.0**  
Module: testing · Difficulty: 🔴 Hard · Skills: 

**Goal.** Find what changes when the player moves, measure the frame rhythm, and fix what test run 13 found

**Deliverable.** Loader 0.3.0, xinput1_3 stand-in, Workbench 0.11.0, published as probe-6-0b

**Acceptance criteria**
- Reproducible builds, Workbench tests, publish

## F44
**Probe 6-1A: prove it (guided routine, verdicts, live position, partner distance, auto report)**  
Module: testing · Difficulty: 🔴 Hard · Skills: 

**Goal.** Find and prove where the player's position and state live, with tests that must agree

**Deliverable.** Loader 0.4.0, Workbench 0.12.0, published as probe-6-1a

**Acceptance criteria**
- Reproducible builds, tests, publish

## F45
**Probe 6-2A: who writes the position**  
Module: testing · Difficulty: 🔴 Hard · Skills: 

**Goal.** Find the game instruction that writes and reads the player's position, and test the camera and local-player places from the exe analysis

**Deliverable.** Loader 0.5.0 with a processor watch on the found position, named camera/local-player places, Workbench 0.13.0

**Acceptance criteria**
- A run logs writer and reader verdict lines, or says plainly why the watch was not taken

## F46
**Site 2.4.4: retire Probe 5-1A from the Download page**  
Module: web · Difficulty: 🟢 Easy · Skills: 

**Goal.** Offer only the newest probe now that 6-2A is out

**Deliverable.** probesOpen emptied, Site 2.4.4

**Acceptance criteria**
- The Download page shows no Still open section

## F47
**Probe overlay: in-game HUD design**  
Module: docs · Difficulty: 🟢 Easy · Skills: 

**Goal.** Design the probe overlay so it sits with MGSV's own HUD

**Deliverable.** `Lexicon/probe-overlay.md`

**Acceptance criteria**
- Design doc merged and listed on the website

## F48
**Loader 0.6.0: the probe HUD**  
Module: testing · Difficulty: 🔴 Hard · Skills: 

**Goal.** Replace the link window with the in-game HUD from Lexicon/probe-overlay.md

**Deliverable.** native/loader/jo_hud.h, loader 0.6.0, loader-v0.6.0 release

**Acceptance criteria**
- Builds reproducibly; preview matches the design; published as loader-v0.6.0

## F49
**Loader 0.6.1 / Workbench 0.13.2: HUD feedback from the first tests**  
Module: testing · Difficulty: 🟡 Medium · Skills: 

**Goal.** Splash, steady controls with a way back, F6 reset, F9 cancel, steady partner distance, 60 fps, PASTE for Steam IDs

**Deliverable.** loader 0.6.1, Workbench 0.13.2

**Acceptance criteria**
- Builds reproducibly, tests pass, previews checked

## F50
**Probe 6-2B: same field, same spot (loader 0.7.0, Workbench 0.14.0)**  
Module: testing · Difficulty: 🟡 Medium · Skills: 

**Goal.** Every PC picks the same position field; partner distance only on the same field; watch the game's position code on every PC

**Deliverable.** Loader 0.7.0, Workbench 0.14.0, probe notes and sitrep


## F51
**Probe 6-2C: the player object and chat (loader 0.8.0, Workbench 0.15.0)**  
Module: testing · Difficulty: 🔴 Hard · Skills: 

**Goal.** Read the position from the game's player object on every PC; check facing; search for a fixed pointer; in-game partner chat; text that fits

**Deliverable.** Loader 0.8.0, Workbench 0.15.0, probe notes, chat preview


## F52
**Probe 7: camera maths, read-only look-around, memory diff**  
Module: testing · Difficulty: 🔴 Hard · Skills: 

**Goal.** Marker on the game's real focal length; read-only address check and data diff

**Deliverable.** Probe 7-0A pre-release

**Acceptance criteria**
- Tests pass, loader build reproducible, pre-release published

## F53
**Probe 7-1A: camera hunt, class census, pose and clock (read-only)**  
Module: hooks · Difficulty: 🔴 Hard · Skills: 

**Goal.** Find the game's real render camera and measure its lag; count objects by class; find stance, speed, clock and mission numbers

**Deliverable.** Probe 7-1A pre-release (loader 0.17.0, Workbench 0.24.0)

**Acceptance criteria**
- Builds reproducible; host test passes; health check green; pre-release published

## F54
**HUD: complete controls list and panel-vanish fix**  
Module: launcher · Difficulty: 🟡 Medium · Skills: 

**Goal.** Controls always fully visible; empty panels no longer take focus from the game

**Deliverable.** Shipped in loader 0.17.0

**Acceptance criteria**
- No 'game in the background' event after a panel empties in the 7-1A reports

## F55
**Probe 7-1A fixed build: named routine panel, Saira HUD, F10 and frame fixes**  
Module: launcher · Difficulty: 🟡 Medium · Skills: 

**Goal.** Fix what the first 7-1A reports showed and make the HUD list every action

**Deliverable.** Loader 0.17.1, Workbench 0.24.1, published as probe-7-1a-v0.24.1

**Acceptance criteria**
- Panel lists every action; Ctrl+Alt+F10 ignored; host tests, builds and checks pass

## F57
**Packline core, first slice: framing, first messages, smoothing (host tests)**  
Module: net · Difficulty: 🟡 Medium · Skills: 

**Goal.** Two players' messages and smoothing, tested without Steam or the game

**Deliverable.** native/loader/jo_packline.h, native/loader/test/packline_test.cpp

**Acceptance criteria**
- 34 host tests pass; no game memory, no network calls

## F56
**Bronze route scan (S5a): read-only check of TppPlayer2 and fixed pointers**  
Module: launcher · Difficulty: 🟡 Medium · Skills: 

**Goal.** Know whether the game's second player object is there before any write

**Deliverable.** native/loader/jo_route.h, route-scan.log when [bronze] route_scan=1

**Acceptance criteria**
- Off by default; writes nothing into the game; log holds counts and offsets only; both native builds pass

## F58
**Fix CodeQL format-argument alerts 22 and 23**  
Module: hooks · Difficulty: 🟢 Easy · Skills: 

**Goal.** Clear two High CodeQL alerts in loader code

**Deliverable.** Casts in loader.cpp and jo_probe6.h

**Acceptance criteria**
- Loader builds; alerts close on the next CodeQL run

## F59
**Site 2.5.0: fix CodeQL alerts in the website code (router, markdown filter, esc)**  
Module: web · Difficulty: 🟢 Easy · Skills: 

**Goal.** Clear the six High CodeQL alerts about the site's JavaScript

**Deliverable.** Hound-Protocol/joint-operations-web fix/codeql-js-alerts, Site 2.5.0

**Acceptance criteria**
- Smoke tests pass; unknown routes show the menu; esc output unchanged

## F60
**Fix dependency advisories (zip 9, serde_json 1.0.157), Workbench 0.25.1**  
Module: launcher · Difficulty: 🟢 Easy · Skills: 

**Goal.** Clear the Dependabot alerts on the Workbench lockfile

**Deliverable.** Cargo.toml, Cargo.lock, one test fix

**Acceptance criteria**
- cargo audit shows no vulnerabilities; 14 tests pass; Windows build passes

## F64
**Loader 0.18.0 and Workbench 0.26.0 (Bronze 1)**  
Module: launcher · Difficulty: 🟢 Easy · Skills: 

**Goal.** Give the Packline, desync and route-scan loader its own version so it can be told from 0.17.1

**Deliverable.** JO_VERSION, LT_VERSION, LOADER_VERSION, KNOWN_JO_LOADERS, Workbench 0.26.0

**Acceptance criteria**
- All three native builds and the Workbench tests pass

## F65
**Route scan step 2 (loader 0.18.1)**  
Module: launcher · Difficulty: 🟡 Medium · Skills: 

**Goal.** Find out whether a second live player object can exist, read only

**Deliverable.** jo_route.h step 2, jo_routeutil.h, host tests, research log entry

**Acceptance criteria**
- Host tests pass, loader builds, log holds only offsets and kinds

## F66
**Route scan step 3 (loader 0.18.2)**  
Module: launcher · Difficulty: 🟡 Medium · Skills: 

**Goal.** Tell player objects from other references to the player class table, read only

**Deliverable.** rsHits, rsNameContext, rsFindRefs32 in jo_route.h; research log entry

**Acceptance criteria**
- Builds, host tests pass, log holds counts only

## F67
**Research note: MGO3 and FOB network facts**  
Module: docs · Difficulty: 🟢 Easy · Skills: 

**Goal.** Record public facts on MGO3/FOB networking and the Ghidra question

**Deliverable.** `research/mgo-and-fob-network.md`

**Acceptance criteria**
- Own words, sourced, links check

## F68
**Static read of mgsvmgo.exe: facts into research**  
Module: docs · Difficulty: 🟡 Medium · Skills: 

**Goal.** Record sections, function counts, grouped strings and key references from the lead's Ghidra read of mgsvmgo.exe

**Deliverable.** `research/mgo-and-fob-network.md`

**Acceptance criteria**
- Facts only, own words, no code or dumps, links check

## F69
**Web API and identity draft (ADR 0029) and test harness plan (ADR 0030)**  
Module: docs · Difficulty: 🟡 Medium · Skills: 

**Goal.** Record the draft session registry API, the identity rules and the test harness plan for the lead's review

**Deliverable.** Lexicon/decisions/0029-web-api-and-identity.md, Lexicon/decisions/0030-test-harness.md, Lexicon/api/openapi.json

**Acceptance criteria**
- Docs only; links check; nothing built or deployed

## F71
**Bronze S3: Workbench reshape**  
Module: launcher · Difficulty: 🟡 Medium · Skills: 

**Goal.** Workbench keeps only install, update, launch, link test and report for Bronze 1

**Deliverable.** Workbench 0.27.0 PR

**Acceptance criteria**
- cargo test and Windows build pass; report carries route-scan.log with masked IDs; lead checks the window

## F70
**Bronze S4: Packline session handshake and slots**  
Module: net · Difficulty: 🟡 Medium · Skills: 

**Goal.** Two games agree who hosts and which slot each has, and notice a silent partner

**Deliverable.** Loader 0.19.0 PR

**Acceptance criteria**
- Host tests pass for join, loss, mismatch, old partner, two hosts and reconnect; lead runs the live two-PC test

## F72
**Bronze S4: Packline Events lane (delivery, JOIN/LEAVE)**  
Module: net · Difficulty: 🟡 Medium · Skills: 

**Goal.** Events reach the partner once, in order, even across a reconnect

**Deliverable.** Loader 0.20.0 PR

**Acceptance criteria**
- Host tests pass; lead runs the live two-PC test

## F74
**Packline: one snapshot per tick (false desync mismatch)**  
Module: net · Difficulty: 🟢 Easy · Skills: 

**Goal.** Stop two sends in the same tick from causing a false desync mismatch

**Deliverable.** pk::TickGate in jo_packline.h, glue use in jo_pkglue.h, host test

**Acceptance criteria**
- Host tests pass; wire format unchanged

## F76
**Draft ADR 0032 (Packline umbrella)**  
Module: docs · Difficulty: 🟢 Easy · Skills: 

**Goal.** Name the supplement parts under Packline

**Deliverable.** `Lexicon/decisions/0032`

**Acceptance criteria**
- links resolve

## F79
**Fix cut-off no-partner hint text**  
Module: hooks · Difficulty: 🟢 Easy · Skills: 

**Goal.** Hint text fits its field

**Deliverable.** jo_hudbronze.h, preview, simulator, golden

**Acceptance criteria**
- host tests and check.py pass

## F80
**Manager probe: watch for changes**  
Module: hooks · Difficulty: 🟢 Easy · Skills: 

**Goal.** Match player counts to scenes

**Deliverable.** jo_mgrprobe(_win).h, test

**Acceptance criteria**
- host tests pass

## F81
**Manager probe: realization maps**  
Module: hooks · Difficulty: 🟢 Easy · Skills: 

**Goal.** See which player ids are realized per scene

**Deliverable.** jo_mgrprobe.h, test

**Acceptance criteria**
- host tests pass

## F82
**ADR 0033: Lua layer allowed**  
Module: docs · Difficulty: 🟢 Easy · Skills: 

**Goal.** Record the lead's decision that Lua may be used, replacing point 4 of ADR 0027

**Deliverable.** Lexicon/decisions/0033-lua-allowed.md, README row, docs index, changelog line

**Acceptance criteria**
- ADR present and linked; link check passes; no other rule changed

## F83
**Research: DDT offline route comparison**  
Module: docs · Difficulty: 🟢 Easy · Skills: 

**Goal.** Compare DDT's design documents with JO-INV-13 and list what we must prove

**Deliverable.** research/prior-art/ddt-offline-route-comparison.md, index entries, changelog line

**Acceptance criteria**
- Own words, no code; links resolve

## F84
**Manager probe: info masks, slots, grid chain**  
Module: testing · Difficulty: 🟡 Medium · Skills: 

**Goal.** Read the info masks, parts-block slots, mode value and grid chain to learn which realizer branch free roam takes (JO-INV-13 part 7 Q6)

**Deliverable.** jo_mgrprobe.h and jo_mgrprobe_win.h reads, 62 host checks, changelog line

**Acceptance criteria**
- Host tests pass; source scan finds no write, call or flag; log shows no heap address

## F85
**Manager probe: stage controller, borrow byte, map steps**  
Module: testing · Difficulty: 🟢 Easy · Skills: 

**Goal.** Apply JO-INV-13 part 8 corrections and add the stage block controller and avatar-borrow byte reads

**Deliverable.** jo_mgrprobe.h and its host tests, changelog line

**Acceptance criteria**
- Host tests pass; source scan clean; no heap address in the log

## F87
**ADR 0034: engine hooks and unusual routes allowed**  
Module: docs · Difficulty: 🟢 Easy · Skills: 

**Goal.** Record the lead's decision on hooks for more players

**Deliverable.** ADR 0034, README row, docs index, changelog

**Acceptance criteria**
- Links resolve; hard rules restated

## F86
**DDT note: parts 7 to 9 and first live probe**  
Module: docs · Difficulty: 🟢 Easy · Skills: 

**Goal.** Record the offline two-body findings in our own words

**Deliverable.** Update section in the DDT comparison note

**Acceptance criteria**
- Links resolve; no code or script text

## F88
**Work order: second body, drive first**  
Module: docs · Difficulty: 🟢 Easy · Skills: 

**Goal.** Write the plan D0 to D6 for a driven second body

**Deliverable.** `Lexicon/work-orders/second-body-drive-first.md`

**Acceptance criteria**
- Links resolve; hook rules from ADR 0034 listed

## F89
**Hook planner: pinned inline hook, byte level**  
Module: hooks · Difficulty: 🟡 Medium · Skills: 

**Goal.** Plan the bytes of a pinned inline hook, host-tested

**Deliverable.** native/loader/jo_hook.h and test/hook_test.cpp

**Acceptance criteria**
- 30 host checks pass; loader builds; nothing is hooked

## F90
**Observer hooks: player-instance setup and Lua chunk load (log only)**  
Module: hooks · Difficulty: 🟡 Medium · Skills: 

**Goal.** Place two pinned pass-through hooks that log names and numbers

**Deliverable.** jo_hook_win.h, jo_hookobs.h, DllMain wiring, host tests

**Acceptance criteria**
- 42 host checks pass; loader builds without warnings; default off; exact-bytes check; nothing changed in arguments

## F91
**Chunk identity: SHA-256 in the observer's Lua line, exact-match helper**  
Module: hooks · Difficulty: 🟡 Medium · Skills: 

**Goal.** Give each Lua chunk an exact identity (name, size, SHA-256) so a later step can check it is the chunk we mean

**Deliverable.** jo_sha256.h, obsFormatChunkId and obsChunkMatches in jo_hookobs.h, T2 wiring, sha256_test

**Acceptance criteria**
- 56 host checks pass incl. FIPS vectors; hook tests still 42; loader builds; hash only, content never logged; default off with observe=0

## F96
**Seeded link impairment model and Packline tests over bad links**  
Module: net · Difficulty: 🟡 Medium · Skills: 

**Goal.** Test Packline on repeatable bad links (loss, burst loss, jitter, reorder, duplicates) before any live two-PC run

**Deliverable.** jo_impair.h, impair_test.cpp, findings in Lexicon/packline.md

**Acceptance criteria**
- model checks pass and are replayable by seed; Packline handshake survives 10 percent loss; known limits of the events lane recorded

## F95
**Run summary tool: one standard summary of a live run**  
Module: testing · Difficulty: 🟢 Easy · Skills: 

**Goal.** Read jointops.log and manager-probe.log and print hooks, chunks, packages and probe facts in a fixed shape

**Deliverable.** tools/run_summary.py with self-test

**Acceptance criteria**
- self-test passes; privacy: Steam IDs masked, no addresses or home folders; text only, never opens dumps; Linux and Windows

## F94
**Plan update: ladder, slot-route decision, one-PC lab, run record template**  
Module: docs · Difficulty: 🟢 Easy · Skills: 

**Goal.** Bring the DDT lessons into the plan

**Deliverable.** work order section 8, ADR 0035, ADR 0036, TEMPLATE-live-run.md

**Acceptance criteria**
- links and indexes pass; no hard rule changed

## F93
**Execution receipt helper (pure)**  
Module: hooks · Difficulty: 🟢 Easy · Skills: 

**Goal.** Know that a Lua fragment we hand to the game reached its parser, without keeping Lua state

**Deliverable.** jo_receipt.h, receipt_test

**Acceptance criteria**
- 22 host checks; token is restricted so it cannot break out of a Lua string; whole-word detection; not wired, game unchanged

## F92
**Step switches: named run-time on/off steps (pure module)**  
Module: hooks · Difficulty: 🟢 Easy · Skills: 

**Goal.** Every state-changing experiment is a named step, off by default, switchable from jointops.ini and a trigger file, with a kill switch

**Deliverable.** jo_steps.h, steps_test

**Acceptance criteria**
- 30 host checks; exact-name match only; unknown names refused; all=off kills; no wiring yet so nothing in the game changes

## F97
**ADR 0037: launcher, signed updates, web join**  
Module: docs · Difficulty: 🟢 Easy · Skills: 

**Goal.** Decide the player entry path

**Deliverable.** ADR 0037

**Acceptance criteria**
- links and index pass

## F98
**Launcher core: find game on any setup, verify, install, rollback (pure, host-tested)**  
Module: launcher · Difficulty: 🟡 Medium · Skills: 

**Goal.** See ADR 0037

**Deliverable.** See ADR 0037

**Acceptance criteria**
- Host tests pass; nothing public without the lead's approval

## F99
**Launcher window in the site style with console, step marks, Done**  
Module: launcher · Difficulty: 🟡 Medium · Skills: 

**Goal.** See ADR 0037

**Deliverable.** See ADR 0037

**Acceptance criteria**
- Host tests pass; nothing public without the lead's approval

## F100
**jointops:// link handler for Windows and Linux**  
Module: launcher · Difficulty: 🟡 Medium · Skills: 

**Goal.** See ADR 0037

**Deliverable.** See ADR 0037

**Acceptance criteria**
- Host tests pass; nothing public without the lead's approval

## F101
**Signed update manifest and release step**  
Module: launcher · Difficulty: 🟡 Medium · Skills: 

**Goal.** See ADR 0037

**Deliverable.** See ADR 0037

**Acceptance criteria**
- Host tests pass; nothing public without the lead's approval

## F102
**Website banner: first-time install package**  
Module: web · Difficulty: 🟡 Medium · Skills: 

**Goal.** See ADR 0037

**Deliverable.** See ADR 0037

**Acceptance criteria**
- Host tests pass; nothing public without the lead's approval

## F104
**Rename Lexicon/ to Lexicon/ and keep the website working**  
Module: docs · Difficulty: 🟢 Easy · Skills: 

**Goal.** All project documents live in the Lexicon folder.

**Deliverable.** Folder renamed, every path and tool updated, website tools accept the new name

**Acceptance criteria**
- check_links, guides_index, contracts_md pass; website builds all 141 document pages from Lexicon

## F103
**Release manifest builder, signing script, launcher update apply and uninstall window**  
Module: launcher · Difficulty: 🟡 Medium · Skills: 

**Goal.** Updates reach players through a signed manifest; the loader can be removed from a window.

**Deliverable.** tools/make_manifest.py, tools/publish_manifest.sh, launcher applies signed updates with rollback, --uninstall window

**Acceptance criteria**
- make_manifest self-test passes; 23 launcher tests pass; Linux and Windows builds

## F105
**Note: Shak's player-count samples**  
Module: docs · Difficulty: 🟢 Easy · Skills: 

**Goal.** Record what the samples teach, in our own words.

**Deliverable.** research note, docs index, research README

**Acceptance criteria**
- check_links passes

## F106
**Notes: MGO3 vs TPP player systems, more-than-two-players theory**  
Module: docs · Difficulty: 🟢 Easy · Skills: 

**Goal.** Notes to refer to for the player-count work.

**Deliverable.** two research notes, docs index, knowledge map, addendum update

**Acceptance criteria**
- check_links passes

## F107
**Per-hook observer switches**  
Module: hooks · Difficulty: 🟢 Easy · Skills: 

**Goal.** Test the observer hooks one at a time after a black-screen run

**Deliverable.** [hooks] t1 and t2 switches in loader

**Acceptance criteria**
- Loader builds; tests pass; default unchanged

## F108
**Fix T2 observer hang with a thunk**  
Module: hooks · Difficulty: 🟡 Medium · Skills: 

**Goal.** The chunk observer must not hang the game

**Deliverable.** Register-preserving thunk for T2; hash and quiet switches

**Acceptance criteria**
- Game reaches the menu and free roam on Bazzite with T1+T2 on; host tests pass

## F109
**T1 observer logs the shape of the settings block (read only)**  
Module: hooks · Difficulty: 🟢 Easy · Skills: 

**Goal.** Learn the layout of the player-instance setup settings and whether its package name can be replaced in place, before any swap is built (E3).

**Deliverable.** Observer lines: kind of each of 12 settings words, the layout that gave the package name, names behind pointers, and whether that memory is writable. Host tests.

**Acceptance criteria**
- Host tests pass; build reproducible; no heap address is ever logged; observe=1 logs the new lines on the player-instance setup calls only.

## F110
**T1 observer: settings identity and name chain**  
Module: hooks · Difficulty: 🟢 Easy · Skills: 

**Goal.** Learn, read only, whether the package name string and settings words repeat between player-instance setups and whether they are writable

**Deliverable.** Observer log lines (identity, name chain) with host tests

**Acceptance criteria**
- Host tests pass; live run logs identity and chain lines with 0 faults

## F111
**T1 observer: holder hash test**  
Module: hooks · Difficulty: 🟢 Easy · Skills: 

**Goal.** Learn, read only, whether the two holder values behind the package text are path hashes

**Deliverable.** Observer holder line with host tests; test record for E2b and E2c

**Acceptance criteria**
- Host tests pass; live run logs holder lines with 0 faults

## F112
**Loader: free_roam_two swap (E3a), off by default**  
Module: hooks · Difficulty: 🔴 Hard · Skills: 

**Goal.** At the free-roam load, change the single-player package request to the two-players one (six values) and see whether the Player2 manager reports two players

**Deliverable.** Switch [hooks] free_roam_two, pure decision and plan helpers with host tests, Windows wiring, changelog

**Acceptance criteria**
- Host tests cover every refusal and the six writes; build is reproducible; switch is off by default; live run is a separate step that needs the lead's go

## F113
**Loader: T2 counts package names inside Lua chunks (read only)**  
Module: hooks · Difficulty: 🟢 Easy · Skills: 

**Goal.** Find where the game chooses the player package, after the E3a crash

**Deliverable.** Streaming needle scan in the chunk hash loop, host tests, changelog, E3a test record

**Acceptance criteria**
- Host tests cover block-border splits; build reproducible; nothing in the game is changed; live run needs the lead's go

## F114
**Loader: T2 scan counts package name pieces**  
Module: hooks · Difficulty: 🟢 Easy · Skills: 

**Goal.** Find which script chooses the player package after the first scan found no full names

**Deliverable.** Scan counts single_player, two_player, game_obj, .fpk; host tests; changelog; E3b record

**Acceptance criteria**
- Host tests cover block-border splits and multi-block calls; build reproducible; read only

## F115
**T1 observer: callers of the player-instance setup**  
Module: hooks · Difficulty: 🟢 Easy · Skills: 

**Goal.** Find which game code calls the player-instance setup for the single and the two-players package

**Deliverable.** Read-only caller chain line in the T1 observer, host tests, E3c test record

**Acceptance criteria**
- Hook tests pass; log shows nearest-first offsets into the game image; nothing in the game is changed

## F116
**T1 observer: function starts and Lua stack values**  
Module: hooks · Difficulty: 🟡 Medium · Skills: 

**Goal.** Show whether the script passes the package choice or native state decides it

**Deliverable.** Read-only function-start, start-bytes and Lua-stack lines in the T1 observer, host tests, E3d test record

**Acceptance criteria**
- Hook tests pass; log lines appear for each setup; nothing in the game is changed

## F117
**T3 observer: arguments of the script function in the caller chain**  
Module: hooks · Difficulty: 🟡 Medium · Skills: 

**Goal.** Read the arguments of the script function that leads to the player-instance setup, and record E3e

**Deliverable.** [hooks] t3=1 observer with host-tested helpers, E3e test record

**Acceptance criteria**
- Host tests pass, build reproducible, the observer changes no game data

## F118
**Remove the T3 observer; T1 logs the thread; E3f record**  
Module: hooks · Difficulty: 🟢 Easy · Skills: 

**Goal.** T3 crashed the game at start (it passed one argument to a function that takes more): remove it, record E3f, log the thread of each setup

**Deliverable.** T3 code removed, thread line in the T1 observer, E3f test record

**Acceptance criteria**
- Host tests pass, build reproducible, no T3 left in the loader

## F119
**T1 observer logs where the setup thread starts; E3g record**  
Module: hooks · Difficulty: 🟢 Easy · Skills: 

**Goal.** Show whether each setup runs on a worker thread, and record E3g

**Deliverable.** Thread start line in the T1 observer, E3g test record

**Acceptance criteria**
- Host tests pass, build reproducible, read only

## F120
**T1 observer: package name check no longer takes a pointer for text**  
Module: hooks · Difficulty: 🟢 Easy · Skills: 

**Goal.** E3g setup #3 logged package=</f2: a pointer value read as text. Make the name check stricter

**Deliverable.** obsLooksLikePackage (host-tested) used by the T1 observer; E3g record corrected

**Acceptance criteria**
- Host tests pass, build reproducible, read only

## F121
**E3h test record: setups run as jobs, chain depends on the thread**  
Module: docs · Difficulty: 🟢 Easy · Skills: 

**Goal.** Record E3h: which thread runs each setup

**Deliverable.** E3h section in the free-roam test record

**Acceptance criteria**
- Links resolve, contracts index up to date

## F122
**E3a2: partial swap mode (four values) behind free_roam_two_mode=1**  
Module: hooks · Difficulty: 🟡 Medium · Skills: 

**Goal.** Bisect the E3a crash: swap name text, holder length, hash and block size only

**Deliverable.** free_roam_two_mode switch (default 0 = E3a), host tests, reproducible build

**Acceptance criteria**
- Host suites pass, default behaviour unchanged, build hash identical twice

## F123
**E3i test record: four-value swap survives, manager gets two elements**  
Module: docs · Difficulty: 🟢 Easy · Skills: 

**Goal.** Record E3i: partial swap in free roam

**Deliverable.** E3i section in the free-roam test record

**Acceptance criteria**
- Links resolve, contracts index up to date

## F124
**E3a3: per-word swap modes 2 and 3 (four values plus word 3 or word 5)**  
Module: hooks · Difficulty: 🟡 Medium · Skills: 

**Goal.** Bisect the E3a crash one settings word at a time

**Deliverable.** free_roam_two_mode 2 and 3, host tests, reproducible build

**Acceptance criteria**
- Host suites pass, modes 0 and 1 unchanged, build hash identical twice

## F125
**E3j test record: word 3 added to the swap, no crash, no change in who is wanted**  
Module: docs · Difficulty: 🟢 Easy · Skills: 

**Goal.** Record E3j: mode 2 in free roam

**Deliverable.** E3j section in the free-roam test record

**Acceptance criteria**
- Links resolve, contracts index up to date

## F126
**E3k test record: word 5 added to the swap crashes the game**  
Module: docs · Difficulty: 🟢 Easy · Skills: 

**Goal.** Record E3k: mode 3 in free roam

**Deliverable.** E3k section in the free-roam test record

**Acceptance criteria**
- Links resolve, contracts index up to date

## F127
**Manager probe: 1 s look rate and same-object check (read only)**  
Module: launcher · Difficulty: 🟢 Easy · Skills: 

**Goal.** See the order and timing of manager changes during a load, and whether the manager and info objects are rebuilt

**Deliverable.** [bronze] manager_probe_fast=1 and an objects line in manager-probe.log; host tests

**Acceptance criteria**
- Host tests pass, build reproducible, nothing in the game is written

## F128
**Website: close the test-kit panel, point to Discord (Site 2.5.4)**  
Module: web · Difficulty: 🟢 Easy · Skills: 

**Goal.** Players were using the probe test kits from the website; close them

**Deliverable.** Download page panel and sessions banner say Bronze 1 (Alpha) is being built and point to Discord; no kit is offered

**Acceptance criteria**
- Smoke test passes for the download page, no kit file or kit steps on the page

## F129
**Docs: replace the old 0.1 name with Bronze 1 in living text**  
Module: docs · Difficulty: 🟢 Easy · Skills: 

**Goal.** One name for the first playable milestone across docs, README and guides

**Deliverable.** Living docs say Bronze 1 or the first playable Bronze build; glossary entry; README About line

**Acceptance criteria**
- Links resolve, indexes up to date, ADRs and devlog unchanged

## F130
**Website: Bronze 1 wording instead of 0.1 (Site 2.5.5)**  
Module: web · Difficulty: 🟢 Easy · Skills: 

**Goal.** One name for the first playable milestone on the site

**Deliverable.** Download, Sessions, Contribute and Team text say Bronze 1 or the first playable Bronze build

**Acceptance criteria**
- Smoke test shows no new failure, no 0.1 milestone wording left in visible site text

## F131
**Website: handbook PDFs print the public address, not 127.0.0.1 (Site 2.5.6)**  
Module: web · Difficulty: 🟢 Easy · Skills: 

**Goal.** The Current version link in every handbook PDF footer is correct

**Deliverable.** PDF footer uses the public site address; team smoke check updated to the simplified Team page

**Acceptance criteria**
- A guide rendered on a local server shows the public address in its footer; smoke test shows no new failure

## F132
**Website: add Aaron Zhivkov, Security Unit Chief, to the team roster (Site 2.5.7)**  
Module: web · Difficulty: 🟢 Easy · Skills: 

**Goal.** Roster lists the Security Unit Chief

**Deliverable.** Team member entry with portrait and bio; Administration members list updated

**Acceptance criteria**
- Team page shows the new member; images stay within the page policy

## F133
**Roadmap audit: record finished work, fix stale lines**  
Module: docs · Difficulty: 🟢 Easy · Skills: 

**Goal.** The roadmap matches what is built and what is not

**Deliverable.** ROADMAP.md and the S6 work-order row updated with evidence

**Acceptance criteria**
- Links resolve, indexes up to date, no open item marked done without evidence

## F134
**Site 2.5.8: flat background, security chief wording**  
Module: web · Difficulty: 🟢 Easy · Skills: 

**Goal.** Remove the azure background glow and use plainer wording for the Security Unit Chief

**Deliverable.** Website release 2.5.8

**Acceptance criteria**
- Stage background is flat, bio has no Mother Base reference, site build passes

## F135
**Site 2.5.9: new Hound Protocol logo**  
Module: web · Difficulty: 🟡 Medium · Skills: 

**Goal.** The website uses the new Hound Protocol logo everywhere the old mark was used

**Deliverable.** Website release 2.5.9: new mark, lockup, light and mono versions, avatar, inline marks; build tool updated

**Acceptance criteria**
- Marks render legibly at 20 px, build script regenerates every brand file, no other design change

## F136
**Site 2.5.10: route once per hash change, Chromium test on every PR**  
Module: web · Difficulty: 🟡 Medium · Skills: 

**Goal.** Fix the double routing that wipes sign-in messages and docs highlights, and run a browser test on every pull request

**Deliverable.** Website release 2.5.10 with the router fix and a quick Chromium job

**Acceptance criteria**
- Chromium smoke test passes on desktop and phone; the job runs on the pull request

## F137
**Roadmap: mark the active phase**  
Module: docs · Difficulty: 🟢 Easy · Skills: 

**Goal.** The website can show the active phase instead of the first phase with open items

**Deliverable.** A Status line under the active phase in ROADMAP.md

**Acceptance criteria**
- Links resolve, indexes up to date

## F138
**Site 2.5.11: active phase in the footer, tidy-up**  
Module: web · Difficulty: 🟢 Easy · Skills: 

**Goal.** The footer shows the active phase; small tidy-ups from the audit

**Deliverable.** Website release 2.5.11

**Acceptance criteria**
- Chromium smoke test passes including the new footer check

## F139
**Site 2.5.12: new Joint Operations logo**  
Module: web · Difficulty: 🟡 Medium · Skills: 

**Goal.** The website, its social cards and the GitHub front page use the new Joint Operations logo

**Deliverable.** Website release 2.5.12: new badge, lockup, favicon, avatar and social cards

**Acceptance criteria**
- Marks render legibly at small sizes; social card has a flat background; smoke test passes

## F140
**Site 2.5.13: signed staff cards verify on profiles**  
Module: web · Difficulty: 🟡 Medium · Skills: 

**Goal.** A correctly signed staff card shows as verified on its Hound ID profile

**Deliverable.** Website release 2.5.13 with the fix and a browser test using a signed test card

**Acceptance criteria**
- The test fails before the fix and passes after; Chromium smoke test passes

## F141
**Site 2.5.14: clearer Hound Protocol description**  
Module: web · Difficulty: 🟢 Easy · Skills: 

**Goal.** One clear description of Hound Protocol everywhere

**Deliverable.** Website release 2.5.14; README and setup guide wording

**Acceptance criteria**
- The same sentence is used on the Team page, home panel, README and setup guide

## F142
**Record E3l baseline read (2026-12-14)**  
Module: testing · Difficulty: 🟢 Easy · Skills: 

**Goal.** Keep the E3l evidence: manager states and all settings words per setup

**Deliverable.** `research/test-runs/2026-12-14-linux-e3l.md`

**Acceptance criteria**
- The record lists setups, manager readings, settings words, and what is inferred or unknown

## F143
**Loader: E3m manager watch, read only (who writes the wanted ids)**  
Module: hooks · Difficulty: 🟡 Medium · Skills: 

**Goal.** Find which game code writes the Player2 manager's info mask, flag word and wanted-id count during a two-player setup

**Deliverable.** native/loader/jo_mgrwatch.h, jo_mgrwatch_win.h, test/mgrwatch_test.cpp; switch [bronze] manager_watch=1 (default 0)

**Acceptance criteria**
- Host tests pass; the watch only sets debug registers; log holds exe offsets and values, no heap addresses

## F144
**Record E3m manager watch run (2026-12-14)**  
Module: testing · Difficulty: 🟢 Easy · Skills: 

**Goal.** Keep the E3m evidence: which code writes the manager mask, flags and wanted count, and what it says about the second slot

**Deliverable.** `research/test-runs/2026-12-14-linux-e3m.md`

**Acceptance criteria**
- Record has OBSERVED, INFERRED and UNKNOWN sections and no heap addresses

## F145
**Loader: E3n controller watch (extra slot and slot states), read only**  
Module: hooks · Difficulty: 🟢 Easy · Skills: 

**Goal.** Find which game code sets the parts-block controller's extra-slot count and moves slot 1 from requested to active

**Deliverable.** [bronze] manager_watch=2 field set in jo_mgrwatch.h and jo_mgrwatch_win.h, host tests

**Acceptance criteria**
- Host tests pass; only debug registers are set; log holds exe offsets and values, no heap addresses

## F146
**E3n2: controller watch windows re-open per manager, 60 s, thread diagnostics**  
Module: testing · Difficulty: 🟡 Medium · Skills: 

**Goal.** Catch the second parts-block slot becoming active: E3n showed the controller object keeps its address, so only one 25 s window opened and slot 1 went active after it closed.

**Deliverable.** Set 2 of the manager watch: windows re-open for each rebuilt manager, last 60 s, log first-hit thread and re-arm counts. Host tests, reproducible DLL.

**Acceptance criteria**
- Host tests pass; build reproducible; still read only and off by default.

## F147
**Research: E3n controller watch run record**  
Module: docs · Difficulty: 🟢 Easy · Skills: 

**Goal.** Record what the E3n controller watch saw.

**Deliverable.** research/test-runs/2026-12-14-linux-e3n.md and a changelog line.

**Acceptance criteria**
- Findings labelled OBSERVED, INFERRED, UNKNOWN; no addresses or user data.

## F148
**Licence headers on all source files**  
Module: legal · Difficulty: 🟡 Medium · Skills: 

**Goal.** A copied file should show where it came from and under which licence.

**Deliverable.** SPDX and copyright header on every own source file, tools/spdx_headers.py with a CI check, NOTICE file, licence exception text, Workbench Cargo licence set to GPL-3.0-only.

**Acceptance criteria**
- Header on all 108 files, loader DLL hash unchanged, host tests pass, CI check green.

## F149
**Research: E3o controller watch run record**  
Module: docs · Difficulty: 🟢 Easy · Skills: 

**Goal.** Record what the E3o controller watch saw.

**Deliverable.** research/test-runs/2026-12-14-linux-e3o.md and a changelog line.

**Acceptance criteria**
- Findings labelled OBSERVED, INFERRED, UNKNOWN; no addresses or user data.

## F150
**E3p: watch re-arm every 500 ms and count threads that lost the watch**  
Module: testing · Difficulty: 🟢 Easy · Skills: 

**Goal.** Find out why the first setup writes (extra-slot count, slot requests) are not caught: does the game or Wine clear the debug registers?

**Deliverable.** Set 2: re-arm every 500 ms, each re-arm checks whether a thread had lost the watch, window summary of re-arms, lost watches and new threads. Read only, off by default.

**Acceptance criteria**
- Host tests pass; build reproducible; DLL prefix e95d85196c8aee9f.

## F151
**Private lab repository for new second-slot research**  
Module: docs · Difficulty: 🟡 Medium · Skills: 

**Goal.** Keep new second-slot findings private until the milestone ships, without leaving open source.

**Deliverable.** Private lab repository with README and CLAUDE.md, seven records moved, stubs with public summaries here, ADR 0038, CLAUDE.md rule.

**Acceptance criteria**
- Links resolve, checks pass, lab repo is private, nothing but the seven records moved.

## F152
**Research: E3p run (full record in the private lab)**  
Module: docs · Difficulty: 🟢 Easy · Skills: 

**Goal.** Record the E3p result in public words, without offsets.

**Deliverable.** Full record in the private lab; public changelog line.

**Acceptance criteria**
- Public text has no offsets or field layouts.

## F153
**E3q: registers and thread start at the first watch hits**  
Module: hooks · Difficulty: 🟡 Medium · Skills: 

**Goal.** Learn what inputs and which thread are behind the second-slot request writes

**Deliverable.** Set 2 of the manager watch logs the thread start and register classes at each first hit, read only, with tests

**Acceptance criteria**
- Host tests pass; the build is reproducible; no heap address is written to the log

## F154
**Move probe and watch code to the private lab**  
Module: hooks · Difficulty: 🟡 Medium · Skills: 

**Goal.** Stop publishing new probe code while the second-slot work is open (ADR 0038)

**Deliverable.** Stubs in public main, code and host tests in the lab overlay, ADR 0038 amendment

**Acceptance criteria**
- Public host tests pass; overlay build of public main plus lab files reproduces the E3q loader hash

## F155
**No donations: remove the donation plan from the docs (ADR 0039)**  
Module: legal · Difficulty: 🟢 Easy · Skills: 

**Goal.** The project takes no donations. Documents no longer promise a donate button, a fiscal host, GitHub Sponsors or payouts.

**Deliverable.** ADR 0039, ADR 0010 marked superseded, updated legal, roadmap, handbook, recruiting, Discord topic and research notes

**Acceptance criteria**
- No current document mentions opening donations
- ADR index and docs index list 0039
- Checks pass

## F156
**Site 2.5.15: no donation search terms, no funding role text**  
Module: web · Difficulty: 🟢 Easy · Skills: 

**Goal.** The website no longer hints at donations: the guide search has no donate or money terms and the Team page roles no longer list funding.

**Deliverable.** Site 2.5.15 in joint-operations-web

**Acceptance criteria**
- Search for donate finds no funding page
- Team page roles carry no funding duty
- Site build and checks pass

## F157
**ADR 0040: reuse of DDT author's code with permission**  
Module: legal · Difficulty: 🟢 Easy · Skills: 

**Goal.** Record the lead's decision to reuse code written by the DDT author, with Dynamite-derived parts excluded.

**Deliverable.** ADR 0040, README row, docs index, HP-POL-003 row, changelog line.

**Acceptance criteria**
- Checks pass; no release carries DDT-derived code before written confirmation.

## F158
**ADR 0040 update: lift the DDT release block**  
Module: legal · Difficulty: 🟢 Easy · Skills: 

**Goal.** Record that the lead accepted the DDT author's message as his permission and lift the release block.

**Deliverable.** ADR 0040 update section, README row, HP-POL-003 row, changelog line.

**Acceptance criteria**
- Checks pass; Dynamite-derived parts stay excluded.

## F159
**Archive tools: adopt Taylor's QAR/FPK/FOX2 code, own jo-arc tool**  
Module: launcher · Difficulty: 🟡 Medium · Skills: 

**Goal.** Read the game's archives (QAR v1, FPK/FPKD, FOX2) on Linux and Windows, using the code Taylor wrote in DDT with his permission (ADR 0040), so the local runtime archive can be built later.

**Deliverable.** native/archive (adopted modules with notice, own digest and file helpers, jo-arc CLI, host tests with an independent QAR reference), THIRD_PARTY_NOTICES row, changelog line

**Acceptance criteria**
- Host tests and the CLI smoke test pass
- Provenance and exclusions recorded in third_party/ddt/NOTICE.md
- Nothing adapted from Dynamite; no game data committed; repo checks pass

## F160
**jo-arc write commands: fpk-remove, fpk-add, qar-build**  
Module: launcher · Difficulty: 🟢 Easy · Skills: 

**Goal.** Let the archive tool build a changed package and a runtime archive from files, with read-back checks.

**Deliverable.** Three jo-arc commands in native/archive/datbuild.cpp, smoke tests in build.sh, README and changelog

**Acceptance criteria**
- Host tests and the CLI smoke test pass; inputs never written; output read back before saving

## F161
**Credit the DDT author and Dynamite; record the licence plan (ADR 0040 update)**  
Module: docs · Difficulty: 🟢 Easy · Skills: docs

**Goal.** Name both projects in the README and record the plan in ADR 0040.

**Deliverable.** README credits, ADR 0040 update, changelog line

**Acceptance criteria**
- Checks pass; the lead approves the wording.

## F162
**Adopt DDT as a whole: ADR 0041, policy, credits**  
Module: docs · Difficulty: 🟡 Medium · Skills: docs

**Goal.** Record the decision to continue DDT and update policy and credits.

**Deliverable.** ADR 0041, HP-POL-003, CLAUDE.md, CREDITS.md, README, changelog

**Acceptance criteria**
- Checks pass; the lead approves.

## F163
**Import DDT snapshot into ddt/ (ADR 0041)**  
Module: docs · Difficulty: 🟡 Medium · Skills: docs

**Goal.** Bring the whole of Diamond Dogs Together in as a snapshot, with provenance.

**Deliverable.** ddt/ folder, ddt/IMPORT.md, notices rows, changelog

**Acceptance criteria**
- Checks pass; nothing in ddt/ is built or run.

## F164
**Wording: Joint Operations keeps its own name and symbols (ADR 0041)**  
Module: docs · Difficulty: 🟢 Easy · Skills: docs

**Goal.** Say that JO builds on DDT code under its own identity.

**Deliverable.** ADR 0041, README, CREDITS, CLAUDE.md, changelog wording

**Acceptance criteria**
- Checks pass.

## F165
**Windows build workflow for the DDT snapshot**  
Module: testing · Difficulty: 🟡 Medium · Skills: ci

**Goal.** Compile the imported DDT loader and launcher on a Windows runner.

**Deliverable.** .github/workflows/ddt-build.yml, build artifacts

**Acceptance criteria**
- Workflow runs green and gives dinput8.dll and the launcher exe with hashes.

## F167
**DDT build workflow: SDK folder workaround**  
Module: testing · Difficulty: 🟢 Easy · Skills: ci

**Goal.** Let DDT's build script run on the GitHub Windows runner.

**Deliverable.** `.github/workflows/ddt-build.yml`

**Acceptance criteria**
- Configure step passes.

## F166
**First hard-rule review of the DDT snapshot**  
Module: docs · Difficulty: 🟡 Medium · Skills: docs

**Goal.** Say which DDT parts can be enabled and which need a decision.

**Deliverable.** `research/ddt-hard-rule-review.md`

**Acceptance criteria**
- Checks pass; the lead reads it.

## F168
**DDT build with release settings; build record**  
Module: testing · Difficulty: 🟢 Easy · Skills: ci

**Goal.** Match DDT's own release build and record the first successful run.

**Deliverable.** workflow change, ddt/IMPORT.md

**Acceptance criteria**
- Workflow run is green.

## F169
**DDT launcher: update address points to our repository**  
Module: launcher · Difficulty: 🟢 Easy · Skills: cpp

**Goal.** Never fetch an update from another project's releases.

**Deliverable.** ddt/ code, tests and notes

**Acceptance criteria**
- Windows build compiles; no Taylor release address in production code.

## F170
**DDT CI builds the player zip**  
Module: launcher · Difficulty: 🟢 Easy · Skills: powershell

**Goal.** A zip a tester can try on a copy of the game.

**Deliverable.** ddt/tools/ci-package-player.ps1 and workflow step

**Acceptance criteria**
- Workflow run succeeds and lists the zip contents.

## F171
**DDT tests in CI**  
Module: testing · Difficulty: 🟢 Easy · Skills: ci

**Goal.** Know which of DDT's own tests pass on our side.

**Deliverable.** ddt-tests.yml and a run

**Acceptance criteria**
- Workflow runs and logs the CTest result.

## F172
**DDT: own logo source and test record**  
Module: testing · Difficulty: 🟢 Easy · Skills: python

**Goal.** Fix the two icon tests, record the test result.

**Deliverable.** ddt/ assets and IMPORT.md

**Acceptance criteria**
- Icon generator check passes; record written.

## F173
**DDT release workflow, silver-1a notes**  
Module: launcher · Difficulty: 🟢 Easy · Skills: ci

**Goal.** Publish the first test build for the website download.

**Deliverable.** ddt-release.yml and release notes

**Acceptance criteria**
- The lead runs it and silver-1a appears with three files.

## F174
**Roadmap and ADR 0042 for Silver 1-A**  
Module: docs · Difficulty: 🟢 Easy · Skills: docs

**Goal.** Show the new direction and the download.

**Deliverable.** docs and site

**Acceptance criteria**
- Merged, checks green.

## F175
**Website 2.6.0: download opens**  
Module: web · Difficulty: 🟢 Easy · Skills: docs

**Goal.** Show the new direction and the download.

**Deliverable.** docs and site

**Acceptance criteria**
- Merged, checks green.

## F176
**silver-1a is Taylor's unchanged DDT 0.15.4**  
Module: launcher · Difficulty: 🟢 Easy · Skills: ci

**Goal.** First launch uses his build entirely.

**Deliverable.** workflow, notes, ADR text

**Acceptance criteria**
- The lead runs the workflow; silver-1a holds his files with hashes.

## F177
**Website 2.6.1: download page tidy**  
Module: web · Difficulty: 🟢 Easy · Skills: js

**Goal.** Standard buttons, no checksum file, Discord in the first window.

**Deliverable.** site change

**Acceptance criteria**
- Merged; smoke test passes.

## F178
**Website 2.6.2 and release titles**  
Module: web · Difficulty: 🟢 Easy · Skills: js

**Goal.** Buttons named Windows and Source code; release title without the old name.

**Deliverable.** site change, workflow defaults

**Acceptance criteria**
- Merged.

## F179
**Website 2.6.3: roadmap synchronization status**  
Module: web · Difficulty: 🟢 Easy · Skills: js

**Goal.** Show the evidence boundary on the roadmap page.

**Deliverable.** site change

**Acceptance criteria**
- Merged; smoke test passes.

## F180
**Silver 1-A: first Windows PC launcher smoke test**  
Module: testing · Difficulty: 🟢 Easy · Skills: Windows, testing

**Goal.** Verify that the Silver 1-A launcher starts and operates on a real Windows PC.

**Deliverable.** Lead-reported Windows PC launcher smoke test recorded in the roadmap and contract board.

**Acceptance criteria**
- Silver 1-A launcher starts and works on a Windows PC; MGSV in-game loading is tracked separately.

## F181
**Site 2.6.4: version in preview image URLs**  
Module: web · Difficulty: 🟢 Easy · Skills: python

**Goal.** Link previews in chat apps show the current card, not a cached old one.

**Deliverable.** Preview image URLs end in ?v=<site version>; test in the health check.

**Acceptance criteria**
- tests/prerender_meta_test.py passes; og:image URL carries the site version.

## F182
**Launcher look: Joint Operations name, website palette and fonts**  
Module: launcher · Difficulty: 🟢 Easy · Skills: C++, ImGui

**Goal.** The launcher window looks like Joint Operations and the website.

**Deliverable.** Title and visible UI text renamed, website palette and fonts, square corners, About credit for DDT.

**Acceptance criteria**
- Windows CI build passes; launcher shows the new look; no behaviour change.

## F183
**Workflow: launcher screenshots**  
Module: testing · Difficulty: 🟢 Easy · Skills: GitHub Actions

**Goal.** See the launcher pages without a Windows PC.

**Deliverable.** Manual workflow that builds the launcher and uploads its screenshot PNGs.

**Acceptance criteria**
- Workflow run uploads PNGs.

## F184
**Launcher interface simulator**  
Module: launcher · Difficulty: 🟢 Easy · Skills: HTML, CSS

**Goal.** Tune the launcher look live in a browser.

**Deliverable.** Self-contained HTML simulator with live colour and size controls and C++ token output.

**Acceptance criteria**
- Pages render with the real fonts; output lists changed tokens.

## F185
**Launcher simulator: HUD style and new logo**  
Module: launcher · Difficulty: 🟢 Easy · Skills: HTML, CSS

**Goal.** The simulator matches the Joint Operations HUD design.

**Deliverable.** Simulator restyled; new logo and Hound Protocol mark added as resources.

**Acceptance criteria**
- Simulator pages render with the new logo and HUD styling.

## F186
**Website: docs search keeps its highlight (Site 2.6.5)**  
Module: web · Difficulty: 🟢 Easy · Skills: JavaScript, Playwright

**Goal.** Fix the docs-search highlight that disappeared when the page was drawn twice, found by the browser tests on Firefox.

**Deliverable.** Site 2.6.5: highlight words stay with their document until another opens; CHANGELOG entry and version bump.

**Acceptance criteria**
- Browser tests pass in Chromium, Firefox and WebKit at desktop and phone size without the retry.

## F187
**Launcher: finds Steam and MGSV on Wine, Proton and any drive; installs itself into the game folder**  
Module: launcher · Difficulty: 🟢 Easy · Skills: C++, Win32

**Goal.** The launcher finds Steam and the game folder on Linux (Wine, Proton, Bottles), other drives and unusual places, installs itself into the game folder from any folder, and its Open game folder button works under Wine.

**Deliverable.** Steam and game folder search with Search this PC and Choose folder, Install into my game folder, Linux path with Copy, HUD corner brackets on cards, host and core tests.

**Acceptance criteria**
- Host tests for the search pass; the Windows CI builds the launcher; nothing was run live on Linux yet.

## F188
**Launcher: chosen Steam folder wins; one folder under two spellings counts once**  
Module: launcher · Difficulty: 🟢 Easy · Skills: C++

**Goal.** On Bazzite the same Steam folder was found as Z:\home and Z:\var\home, counted as two, and setup stopped; the chosen folder did not win.

**Deliverable.** The player's chosen Steam folder is used first; folders that are the same on disk are listed once; tests.

**Acceptance criteria**
- Core tests pass in Windows CI; the Bazzite log no longer shows steam_missing after choosing the folder.

## F189
**Launcher: Play finds the Steam account under Wine without registry keys**  
Module: launcher · Difficulty: 🟢 Easy · Skills: C++

**Goal.** On Bazzite Play said Steam is not running or not logged in, because the account came only from loginusers.vdf MostRecent.

**Deliverable.** The account falls back to the one that holds MGSV saves, or the only account folder; test.

**Acceptance criteria**
- Core tests pass in Windows CI; Play no longer shows the Steam not running message on Bazzite while Steam is open.

## F190
**Launcher: Update follows the tier releases (silver-1d, silver-1e ...)**  
Module: launcher · Difficulty: 🟡 Medium · Skills: C++, GitHub Actions

**Goal.** The launcher update check never saw our releases: it only accepted 1.2.3 tags and DiamondDogsTogether-<version>.zip assets, and the launcher did not know its own tier.

**Deliverable.** Tier tag parsing and order, our asset names, the release tag embedded in the build, the tier shown in the window, tests, release workflow change.

**Acceptance criteria**
- Host and core tests pass; a Silver 1-E launcher shows its tier and a Silver 1-D or older launcher is replaced by hand once.

## F191
**Native Linux launcher (jo-launcher)**  
Module: launcher · Difficulty: 🔴 Hard · Skills: C++17, SDL2, Linux, CMake

**Goal.** Run the launcher natively on Linux (Bazzite and others) so it finds Steam and the game, installs, updates and starts MGSV without Wine or Bottles.

**Deliverable.** jo-launcher built from the same launcher core through a Win32 compatibility layer, a Linux zip in the release, tests and docs (Lexicon/linux-launcher.md).

**Acceptance criteria**
- Self-test, shim tests and host tests pass on Linux; every page renders; local update cycle works; Windows build unchanged; the live Bazzite test is a separate step (not part of this contract).

## F192
**Website 2.6.6: Linux download label**  
Module: web · Difficulty: 🟢 Easy · Skills: JavaScript

**Goal.** The download page labels the Linux zip as Linux, not Windows.

**Deliverable.** Label fix, Linux tab steps for the native launcher, changelog and version 2.6.6.

**Acceptance criteria**
- Browser tests pass; a release with a linux zip shows a Linux button.

## F193
**Silver HUD simulator**  
Module: launcher · Difficulty: 🟡 Medium · Skills: HTML, JavaScript

**Goal.** Preview the HUD for the DDT-based loader (status line, toasts, SYNC panel, sounds) in the HUD workbench before any loader change.

**Deliverable.** simulator-silver.template.html, simulator.py --silver, README and changelog.

**Acceptance criteria**
- Page builds with no leftover placeholders and no script errors; every DDT event has its real sentence and a sound; lead reviews the design.

## F194
**Team page: Community Manager role for Aaron Zhivkov**  
Module: web · Difficulty: 🟢 Easy · Skills: JSON

**Goal.** List Community Manager before Security Unit Chief on Aaron Zhivkov's team card.

**Deliverable.** site/data/team.json role line, changelog, Site 2.6.7.

**Acceptance criteria**
- The team card reads Community Manager · Security Unit Chief; site checks pass.

## F195
**Download page: Launcher name without DDT**  
Module: web · Difficulty: 🟢 Easy · Skills: JavaScript

**Goal.** The download page release title says Launcher, not DDT Launcher.

**Deliverable.** 13-download.js title, changelog, Site 2.6.8.

**Acceptance criteria**
- Release title reads 'Joint Operations <tag> · Launcher 0.1.0'; site checks pass.

## F196
**Launcher version 0.9.0**  
Module: launcher · Difficulty: 🟢 Easy · Skills: CMake, HTML

**Goal.** Set the launcher UI version to 0.9.0 and bring the launcher simulator's version line and tier tag up to date.

**Deliverable.** ddt/CMakeLists.txt version, simulator template and built page, changelog.

**Acceptance criteria**
- Built launcher shows Launcher 0.9.0 (not built live here); simulator shows the same line; checks pass.

## F197
**Silver HUD simulator: chat**  
Module: web · Difficulty: 🟢 Easy · Skills: html,css

**Goal.** The Silver HUD simulator shows the partner chat on the MultiHUD look, so it can be judged before any loader code is written.

**Deliverable.** Chat panel in tools/hud-workbench/simulator-silver.template.html: closed rows, unread tag, open panel with input, delivery states, partner typing line, chat sound.

**Acceptance criteria**
- Page builds; chat opens with T, sends with Enter, closes with Esc; states checked in Chromium. Not in the game loader.

## F198
**MultiHUD in the DDT overlay (status, toasts, SYNC)**  
Module: hooks · Difficulty: 🟡 Medium · Skills: c++,imgui

**Goal.** The in-game status line, toasts and a SYNC panel use the MultiHUD look from the simulator, with an ini switch.

**Deliverable.** DrawMultiHud in ddt/native/debug_overlay.cpp, FormatSyncRows and SetMultiHud in coop_hud, coop.ini multihud key, H toggle, host tests, IMPORT.md row.

**Acceptance criteria**
- Compiles (host and mingw syntax check); SYNC row logic tested; layout checked in an offscreen ImGui render. Not run in a game.

## F199
**MultiHUD lean in the DDT overlay**  
Module: hooks · Difficulty: 🟡 Medium · Skills: c++,imgui

**Goal.** The in-game MultiHUD panels tilt gently toward the screen centre like the simulator, with an ini switch.

**Deliverable.** hud_lean.hpp (pure warp), lean applied to SYNC, status and toasts in debug_overlay.cpp, coop.ini multihud_lean key, host tests.

**Acceptance criteria**
- Warp tested on the host (92 checks), config key tested, mingw syntax check, offscreen render. Not run in a game.

## F201
**Silver 1-G release notes**  
Module: docs · Difficulty: 🟢 Easy · Skills: writing

**Goal.** Players and testers know what the 1-G nightly changes and what has not run in a game.

**Deliverable.** `.github/release-notes/silver-1g.md`

**Acceptance criteria**
- Notes say what is new, what is untested, how to test; no claim beyond the status matrix. Release not started.

## F200
**Partner chat in the MultiHUD (channel 2, off by default)**  
Module: hooks · Difficulty: 🔴 Hard · Skills: c++,imgui,net

**Goal.** The two players can send short text messages in the game: T opens a chat, Enter sends, Esc closes; messages show in a MultiHUD panel with delivery state.

**Deliverable.** coop_chat core (wire 'T' on reliable channel 2, rules, delivery ack, typing), driver send/receive, overlay panel and key capture (presses held back, releases pass), coop.ini multihud_chat key (default off), host tests.

**Acceptance criteria**
- Wire and rules tested on the host (79 checks), config key tested, mingw syntax check of the overlay, offscreen render of the panel. Not run in a game; key capture, text input and Proton are not tested live.

## F202
**P1-11 acceptance record and 0.15.4 baseline**  
Module: testing · Difficulty: 🟢 Easy · Skills: writing,testing

**Goal.** The two-PC weapon-readiness gate (issue 387) has one checklist and record template, and the existing 0.15.4 logs are recorded as a baseline.

**Deliverable.** research/test-runs/TEMPLATE-p1-11-weapon-readiness.md, research/test-runs/2026-12-19-p1-11-baseline-0154.md and a changelog line.

**Acceptance criteria**
- Docs only. Template covers build identity, 30050 and 30010 as separate cases, both directions. Baseline is from 0.15.4 logs and cannot accept or reject the 0.15.5 candidate. Nothing run in a game; the gate itself stays open.

## F203
**Website 2.6.9: Silver 1-G, Launcher 0.9.0, roadmap phase fix**  
Module: web · Difficulty: 🟢 Easy · Skills: javascript

**Goal.** The download page shows the latest release with Launcher 0.9.0, the roadmap shows Phase 2 (Silver 1) as current, and the requirements say two players today.

**Deliverable.** joint-operations-web Site 2.6.9: config.json launcher and stage, download page title, roadmap status parser, players text, changelog.

**Acceptance criteria**
- Chromium browser smoke test passes on desktop and phone after the change. Firefox and WebKit not run. Live page checked after deploy.

## F207
**HUD colour fix and chat on by default**  
Module: hooks · Difficulty: 🟢 Easy · Skills: C++, ImGui, colour spaces

**Goal.** Make the MultiHUD look as designed on an sRGB game frame, and make the partner chat on by default and drawn only after T.

**Deliverable.** srgb_color.hpp with host test, overlay conversion before draw, chat default on and open-only drawing, docs and changelog.

**Acceptance criteria**
- srgb_color_tests and lab_config_tests pass; CI checks and build green; in-game check of panel colour and T chat is still to be done by a tester.

## F208
**Nametag redesign (Silver look) and vehicle height**  
Module: hooks · Difficulty: 🟢 Easy · Skills: C++, ImGui

**Goal.** Draw the partner nametag in the Silver HUD look and keep it above the player inside a vehicle.

**Deliverable.** New nametag drawing with an DRIVING line, state field, higher seated height, tests and changelog.

**Acceptance criteria**
- CI checks and build green; a tester confirms the look, DRIVING in the driver seat and the tag above the player in a truck and a jeep.

## F209
**Hide the partner puppet when the link is lost**  
Module: session · Difficulty: 🟢 Easy · Skills: C++

**Goal.** After the other player leaves, the puppet no longer keeps copying the host's CQC and movement.

**Deliverable.** partner_lost defaults to hide (3 s); tests and docs updated.

**Acceptance criteria**
- lab_config and partner_driver tests pass; CI green.

## F211
**CQC strike clip candidates for the partner puppet**  
Module: hooks · Difficulty: 🟡 Medium · Skills: C++, Lua

**Goal.** The partner puppet plays a CQC punch when the other player jabs, so the strike is visible.

**Deliverable.** Two resident snapcqc clip candidates in the DM overlay catalogue; remote act 113 maps to the first one under partner_native_overlay=map.

**Acceptance criteria**
- Overlay tests pass; a two-PC test shows the punch (or logs why the clip is refused).

## F212
**Read-only truck boarding watch (door_watch)**  
Module: hooks · Difficulty: 🟢 Easy · Skills: lua,lab

**Goal.** Give the lead evidence of what the stock truck does during GetOn before any door behaviour is reproduced.

**Deliverable.** Lab command door_watch over the verified door receipt, tests, docs.

**Acceptance criteria**
- Read-only: only the MGS_COOP_VEHICLE_DOOR_V1 receipt; strict arguments; capped log; tests pass; not merged until a hidden or two-PC run reports.

## F213
**Four-slot census (lab, read-only)**  
Module: hooks · Difficulty: 🟡 Medium · Skills: C++, game internals

**Goal.** Log what the player manager holds for four slots, to learn if slots 2 and 3 exist.

**Deliverable.** debug_player_census lab key, partner_census4 log lines, tests, docs

**Acceptance criteria**
- Read-only; lab only; CI green; run by the lead in lab mode

## F210
**Friendly hit drop reasons in the log**  
Module: session · Difficulty: 🟢 Easy · Skills: Lua

**Goal.** Show why a CQC or bullet hit from one player is not applied on the other PC.

**Deliverable.** Rate-limited event=friendly_hit log lines at send, receive and apply.

**Acceptance criteria**
- Existing downed Lua check passes; the next two-PC test names the failing step.

## F205
**Animals and prisoners sync: design and stage 1 (#409)**  
Module: net · Difficulty: 🟡 Medium · Skills: c++,protocol,docs

**Goal.** Prisoners and animals can be shared one day: the wire op, the state rules and the staged plan are fixed and tested before any game hook is written.

**Deliverable.** CAPTIVE_STATE op 0x5F, captive_rules.hpp ledger with host tests, ddt/docs/captive-sync-design.md, protocol section 50.

**Acceptance criteria**
- Host tests pass (rules, world wire). Nothing sends the op yet; nothing ran in a game; stages 2-6 need a live game.

## F206
**Vehicle sound diagnostics: why the client hears no partner vehicle**  
Module: hooks · Difficulty: 🟢 Easy · Skills: lua,diagnostics

**Goal.** Find out why the client hears no engine or horn when the partner drives, with read-only log lines on both PCs.

**Deliverable.** event=ride_sound log lines (viewer and driver; new Lua part world_ride_sound.lua), Lua host tests, ddt/docs/vehicle-sound-diagnostics.md with causes and a log collection block.

**Acceptance criteria**
- Lua check passes (31 checks). Nothing ran in a game; the cause is still UNKNOWN; no sound is started or changed.

## F204
**Proton: say which Steam gate failed (loader 0.9.1, first step)**  
Module: hooks · Difficulty: 🟡 Medium · Skills: c++,linux

**Goal.** A tester on Proton can tell which Steam check fails, and the lead can collect the log in one command, so the Steam unavailable cause in #366 can be found.

**Deliverable.** ShortReason names the failed Steam gate; early.log gets a steam_api64 identity line on a mismatch; Bazzite log collection block in Lexicon/linux-launcher.md; host test.

**Acceptance criteria**
- ShortReason host test passes (9 cases). The identity log compiles only in the MSVC build (CI). The collection block was tested on a fake folder. Not run on live Proton; the cause of Steam unavailable is still UNKNOWN.

## F214
**Silver 1-G Hotfix v1 release notes**  
Module: docs · Difficulty: 🟢 Easy · Skills: docs

**Goal.** Release notes say what the rebuilt 1-G contains and what is untested.

**Deliverable.** Updated .github/release-notes/silver-1g.md

**Acceptance criteria**
- Notes name untested items plainly

## F215
**Silver 1-H release notes**  
Module: docs · Difficulty: 🟢 Easy · Skills: docs

**Goal.** Release notes for Silver 1-H say what changed since 1-G and what is untested.

**Deliverable.** `.github/release-notes/silver-1h.md`

**Acceptance criteria**
- Untested items named plainly

## F216
**P1-11 candidate run record, 2026-12-19**  
Module: testing · Difficulty: 🟢 Easy · Skills: writing,testing

**Goal.** The first two-PC run of the 0.15.5 candidate (issue 387) is recorded with proof labels, and the acceptance template handles logs that mix builds.

**Deliverable.** research/test-runs/2026-12-19-p1-11-candidate-run.md, two template fixes and a changelog line.

**Acceptance criteria**
- Docs only. Records that the candidate is not accepted, that mission 30050 was not run, and that the refusal reason follows the PC, not the role. No exact counts or field values. Nothing in the game changes.

## F217
**Draft ADR 0045 and restart plan (own runtime, no DDT base)**  
Module: docs · Difficulty: 🟢 Easy · Skills: docs,decision records

**Goal.** Record the lead's decision to restart the runtime without DDT and give a first plan.

**Deliverable.** Lexicon/decisions/0045-restart-own-runtime.md, Lexicon/restart-plan.md, decisions README row, CHANGELOG line

**Acceptance criteria**
- Lead reviews the ADR and plan; repo checks pass; no code or game change.
