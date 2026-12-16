# Roadmap

Status: Current · Updated with every release ([HP-SOP-003](Lexicon/guides/HP-SOP-003-release.md), step 2)

## Phase 0: Foundation (substantially complete)
Gates and sequence are in Lexicon/pre-development.md.
- [x] Repository created (public) and website built
- [x] Core docs written: team, legal, architecture, governance, process, decisions, research
- [x] CI: a short health check on every pull request. The browser tests (Chromium, Firefox, WebKit) are run by hand in the website repository
- [ ] Repair the website browser tests: the docs-search highlight and the sign-in checks fail on `main` (found in the 2026-12-14 audit)
- [x] Website live on GitHub Pages, releases published automatically
- [x] License chosen: GPL-3.0 with a Steamworks and MGSV permission, docs CC BY-SA 4.0, brand reserved (ADR 0005)
- [x] Money stance decided: the project takes no donations (ADR 0039, which replaces ADR 0010)
- [x] Departments, keycards and contractor grades E to S++ set up (ADR 0009, ADR 0011)
- [x] Chain of command, open communication and transparency (ADR 0013, HP-POL-007)
- [x] Accountability: infractions, suspensions and appeals, no time limits (ADR 0016, HP-POL-009)
- [x] AI agents credited as tools, detected automatically (ADR 0015)
- [x] Signed contributor records and Hound IDs
- [x] Handbook: 40 policies, procedures and guides, with PDFs, including GitHub, Discord and website basics, "Can I contribute?" and working with AI assistants
- [x] Documentation aligned with the project, with a knowledge map and a link checker in CI
- [x] Brand: Hound Protocol and Joint Operations logos, Hound Protocol website
- [x] Roadmap shown as a base under construction, one platform per phase, with cargo operations (a new detail each release)
- [x] Keycards and Hound ID proof with SSH signing keys (ADR 0017)
- [x] Docs as a dossier cabinet: paper per document class, ranked full-text search
- [x] Library search shows matching folders only, one drawer open at a time, animated cabinet; Handbook filter
- [x] Documentation in two zones, Library and Handbook
- [x] Sign-in with GitHub, keycard profiles and clearance-based documents in private repositories (ADR 0017)
- [x] Clearance across the Library: access granted or denied per document, restricted drawers, signature-checked cards
- [x] Owner card from GitHub, 24-hour guest passes, update notice
- [x] A keycard design per clearance level and a sign-in reveal
- [x] Public roster, bans (LV0) across linked accounts, revocable guest passes, Handbook folders
- [x] All work tracked on the contract board, with who is working on it and who completed it
- [x] Handbook folders: Guides, Policies (Rules & Standards), Procedures
- [x] Contract board fits the shared frame, with aligned field headers
- [x] Handbook sheets open with a zoom; every card holder on the roster
- [x] Deploys no longer wait on the package mirror; broken-main incidents close themselves
- [x] Tester's Field Manual: what to click, what to pinch, how to benchmark
- [x] Dev Log inside Documentation; Access Credential cards
- [x] Steady Library drawers; Docs and Handbook open on their overview; credential badge in the top bar
- [x] Classification stamps on Library documents; the Dev Log as a document
- [x] LV1 for visitors, guest pass requests, messages in the top bar
- [x] About: Start here triangle; the FAQ as a document
- [x] Messages clear themselves; one clearance message per sign-in
- [x] Site 1.0.0: separate website and mod versions; security policy; accessibility; relay health and tests
- [x] Site 1.1.0: every section readable at LV1; acting asks for LV2
- [x] Site 1.2.0: keep me signed in on this device (opt-in, 24 h)
- [x] Site 1.3.0: Guest Pass 2.0: short GC links, four clearances, claim by name on one device, extensions, history
- [x] Site 1.3.1: clearer clearance windows, help when a firewall blocks sign-in, sign-in open to every GitHub account
- [x] Site 1.4.0: Docs opens on a choice of two zones, Library or Handbook, with distinct zone buttons
- [x] Site 1.5.0: position marker beside the right ruler
- [x] Site 1.6.0: Join Discord button in Discord documents
- [x] Site 1.7.0: Hound Protocol's projects on the Team page (moved to the Hound Protocol website in 1.7.1)
- [x] Site 1.7.1: Team page back to the mod; projects live on the Hound Protocol website
- [x] Signed certificates of service, checked in the browser and printable (ADR 0020)
- [x] Discord structure set up (see Lexicon/discord.md)
- [x] Quiet until 0.1 decided (ADR 0014)
- [ ] Steam App ID position recorded (legal.md, contract C14)
- [ ] Branch protection requires the Checks and Contributor standing checks
- [ ] Proton test environment defined (contract C02)

## Phase 1: Research and feasibility — historical Bronze research
Desk research and the original probes established the feasibility baseline. The Bronze-native Player2 route remained unresolved in that implementation, but the project has since moved to the Silver player runtime and has a playable two-player baseline. Treat the unchecked items below as historical research or future scale questions, not evidence that the current co-op build is unplayable. Active delivery work is in [Current status & Priority 1](Lexicon/current-status.md).
- [x] Summarize networking playbook into research/ in our own words
- [x] Desk research: Steam interfaces (R13), file formats and tools, Proton on Bazzite
- [x] Desk research: how the enemy AI notices, reports and hunts (research/ai-system.md)
- [x] Desk research: how MGSV starts and where a second player can come in, the state to sync (draft), Steam Networking Messages or Sockets (ADR 0018 proposed)
- [x] Contract specs with acceptance criteria for all Phase 1 work (Lexicon/contracts.md)
- [x] Test kit: JO_Workbench 0.1.0 installs the loader, collects reports, removes it (workbench/)
- [x] Loader 0.0.2: crash and debug-output watch, to see why a third player fails
- [x] Public probes: Probe 3-0B on GitHub pre-releases and the website's Download page
- [x] First real run on Windows: loader works, build 1.0.15.4 pinned (research/test-runs/)
- [x] Consolidated static research on native Player2 architecture, retail single/two-player FOX2 variants, input-adapter ownership and IH reserve soldiers (research/); this describes the earlier Bronze-native route, not the current Silver gameplay runtime
- [x] Audited the inherited DDT partner-puppet, input-isolation and experimental allocation architecture (research/prior-art/diamond-dogs-together-implementation-audit.md); the current two-player playable baseline is separately recorded in the Silver evidence
- [ ] Continue retail Player2 FOX2/runtime research for future capacity expansion; it is not a blocker to the current two-player Silver baseline (JO-INV-12 onward)
- [ ] Engine session spike: 3 or more players in one session (R12; future scale work after Priority 1 two-player hardening)
- [x] Steam Networking Messages reachable from the game process and used for two-PC link tests (R13); Steam Networking Sockets rig test remains open
- [x] Desk research on launch and second-player routes published; the old Bronze-native route remains historical, while the Silver runtime provides the playable two-player baseline
- [x] Draft state inventory published (research/state-inventory.md); runtime ownership and cost measurements remain open
- [ ] Enemy AI on a rig: perception of several players, CP phases, search targets (C28)
- [ ] Evaluate Steam Networking Sockets as a future transport option; the current Silver runtime uses Steam Networking Messages / Steam relay (see DDT steam-online documentation and ADR 0018)
- [x] Harness and partner simulator built and host-tested, with a seeded bad-network link model (loss, delay, jitter); see ADR 0030 (accepted), `tools/harness` and `native/loader/jo_impair.h`
- [ ] Run the controlled bad-network profiles on real links (carried forward as Priority 1 P1-10)

## Phase 2: Silver 1 (BETA) — playable two-player co-op

Status: **Active.** Joint Operations has a playable two-player online co-op baseline in Mother Base (30050), Afghanistan free roam (30010) and Africa free roam (30020). The current release line is Silver 1 (BETA); **Silver 1-F**, published 15 December 2026, is the latest beta. Bronze 1 is historical. The current feature matrix and execution gates are in [Current status & Priority 1](Lexicon/current-status.md).

### Established baseline
- [x] Inherited multiplayer runtime builds and is packaged through the JO release workflow.
- [x] Windows launcher and player package published; Silver 1-F includes a native Linux launcher package.
- [x] Runtime co-op loads in a copied MGSV installation (tester-confirmed, 15 December 2026).
- [x] Real two-PC Steam session recorded: partner movement, event delivery and selected world-state synchronization confirmed (15 December 2026).
- [x] Player-facing documentation now distinguishes playable free-roam / Mother Base co-op from incomplete campaign support.
- [x] Earlier Bronze Packline, session and event-delivery work retained as historical engineering work.

### Priority 1 — next delivery sequence
- [ ] **P1-01 Release reliability:** repeat current Windows clean-install and two-PC acceptance; verify update, rollback, save safety, source and binary provenance; keep runner-only and local-only checks explicit.
- [ ] **P1-02 JO launcher finish:** complete remaining launcher/file/internal-message naming, update asset validation and Windows/Linux package consistency without breaking existing installs.
- [ ] **P1-03 Runtime HUD:** integrate the approved Silver HUD/MultiHUD from simulator into the actual loader/runtime; verify partner, connection, desync and recovery feedback in-game.
- [ ] **P1-04 Location and web integration:** connect verified runtime location/session data to the website-facing API; the Session Browser remains a design/mock-up until a real lobby service exists.
- [ ] **P1-05 W3/W4 world-sync acceptance:** complete a real two-PC matrix for supported-scene travel, save handoff, checkpoint/continue alignment, shared death/game-over and recovery. W3/W4 exist behind level 3, but the complete live acceptance remains open; fixtures and older one-PC/two-process runs do not close it.
- [ ] **P1-06 Enemy consistency:** improve attribution, shared outcomes, alert escalation, nearby/far guard correction and reinforcement handling while keeping local AI/perception limitations clear.
- [ ] **P1-07 Vehicles and companions:** validate player-driven and AI-driven vehicles, damage/destruction, sortie vehicles, D-Dog, Quiet, D-Walker and D-Horse separately; distinguish default-on, gated and lab-only features.
- [ ] **P1-08 Support-helicopter passengers:** complete E22-A asset/state inventory, E22-B live seat/anchor census, E22-C local DirectMotion proof and E22-D two-PC network integration before considering extra passengers.
- [ ] **P1-09 Linux gameplay:** carry the native Linux launcher through real desktop, Bazzite/Proton install, host/join and sustained-session acceptance.
- [ ] **P1-10 Network quality:** controlled loss/delay/jitter, reconnect and soak tests with measurable latency, drift, recovery, CPU and memory limits.
- [ ] **P1-11 Weapon readiness:** gate the 0.15.5 candidate on fresh two-PC checks for weapon visibility, aim, fire, reload and damage in both directions. Verify the 30050 readiness fallback and separately inspect the 30010 resource-group refusal; one mission passing does not close the other.
- [ ] **P1-12 W5/W6 synchronization design:** take W5 mission sequence/objectives/progress/completion and W6 soldier-transform telemetry/correction from design into staged engineering plans, with clear mission/area allow-lists and two-PC acceptance criteria. Neither is a player feature yet.

### Priority 1 acceptance rule
Do not mark an item complete because source code exists, a simulator looks correct or a hidden-worker test passes. Each workstream needs a reproducible build reference, the exact test environment, both players' evidence where relevant, a pass/fail result and a recorded limitation list. Detailed gates and known limitations: [Current status & Priority 1](Lexicon/current-status.md).

### Future work — after the two-player baseline is dependable
- [ ] Story missions, hospital prologue, side ops, cutscenes and shared campaign progression.
- [ ] Four-, eight- and sixteen-player capacity, measured on real sessions.
- [ ] Seamless join/leave, reconnection and eventual host migration.
- [ ] Production lobby/session registry, voice/radio, mod API and dedicated-server research.
- [ ] Bandwidth, interest-management and performance work at larger player counts.

### Release and governance gates
- [ ] Record the Steam App ID public-use position and obtain the required legal review before a stable public release (see [legal register](Lexicon/legal.md)).
- [ ] Resolve outstanding release-workflow and test-suite failures; tests that need local retail-game inputs must remain explicitly local-only and must be run by an equipped developer.
- [ ] Complete Quality sign-off for the Windows beta and, separately, for Linux/Proton before claiming platform support.

Updates (set by the lead, 2026-12-15)
- **Major update:** a step forward with many changes. Released on Sundays between 20:00 and 23:00 (Lisbon time); a delay is announced.
- **Utility update:** non-critical fixes after a Major update. Can be released any day.
- **Hotfix:** fixes a critical error, above all when the mod does not work. Released as soon as possible.

## Phase 3: Scale to 16
- [ ] 4, 8, then 16 players with stable sync
- [ ] Priority and interest management
- [ ] Performance measured on modest hardware

## Phase 4: Experience and ecosystem
- [ ] Seamless join and leave with transitions
- [ ] Session Browser with one-click join (ADR 0008, ADR 0037; the website page is a mock-up and no lobby service exists yet)
- [ ] Host migration
- [ ] Mod API
- [ ] Dedicated server research (a host without a player)

## Open questions
- A new, less generic name for the project, themed on 16-player MGS V and safe to use. Not urgent.
- Infraction records: public with names, or names private with a public summary.

## Rule
No phase starts until the previous checklist is complete or explicitly deferred by the project lead. Silver 1 is the active phase. This file is updated in every release pull request.
