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

## Phase 1: Research and feasibility (see Lexicon/phase1-research-plan.md)
Desk research and initial probes are complete in many areas. Runtime questions that affect Bronze remain open and are carried into the Bronze work order; broad scale questions are deferred until the two-player gate passes.
- [x] Summarize networking playbook into research/ in our own words
- [x] Desk research: Steam interfaces (R13), file formats and tools, Proton on Bazzite
- [x] Desk research: how the enemy AI notices, reports and hunts (research/ai-system.md)
- [x] Desk research: how MGSV starts and where a second player can come in, the state to sync (draft), Steam Networking Messages or Sockets (ADR 0018 proposed)
- [x] Contract specs with acceptance criteria for all Phase 1 work (Lexicon/contracts.md)
- [x] Test kit: JO_Workbench 0.1.0 installs the loader, collects reports, removes it (workbench/)
- [x] Loader 0.0.2: crash and debug-output watch, to see why a third player fails
- [x] Public probes: Probe 3-0B on GitHub pre-releases and the website's Download page
- [x] First real run on Windows: loader works, build 1.0.15.4 pinned (research/test-runs/)
- [x] Consolidated static research on native Player2 architecture, retail single/two-player FOX2 variants, input-adapter ownership and IH reserve soldiers (research/); runtime capability remains unproven
- [x] Audited DDT's native Player2 partner-puppet, input-isolation and experimental allocation architecture (research/prior-art/diamond-dogs-together-implementation-audit.md); JO runtime proof remains open
- [ ] Decode the retail Player2 FOX2 variants structurally and trace their runtime loader/instance path (JO-INV-12 onward)
- [ ] Engine session spike: 3 or more players in one session (R12; deferred until the two-player Bronze gate is passed)
- [x] Steam Networking Messages reachable from the game process and used for two-PC link tests (R13); Steam Networking Sockets rig test remains open
- [x] Desk research on launch and second-player routes published; native Player2 runtime route remains unproven
- [x] Draft state inventory published (research/state-inventory.md); runtime ownership and cost measurements remain open
- [ ] Enemy AI on a rig: perception of several players, CP phases, search targets (C28)
- [ ] Decide and validate the long-term Steam transport: current Bronze implementation uses Networking Messages; Sockets remain proposed (ADR 0018)
- [x] Harness and partner simulator built and host-tested, with a seeded bad-network link model (loss, delay, jitter); see ADR 0030 (accepted), `tools/harness` and `native/loader/jo_impair.h`
- [ ] Run the controlled bad-network profiles on real links (this is Bronze step S8)

## Phase 2: Silver 1 (BETA), built on Diamond Dogs Together
Status: active. Joint Operations is a continuation of Diamond Dogs Together (DDT), with its author's permission and the GPL-3.0 licence he added (ADR 0041, ADR 0042). The first test build is **Silver 1-A**. Bronze 1 work is history; its results are in [the Bronze work order](Lexicon/work-orders/bronze-1a.md) and the Packline and HUD code stays.

Done
- [x] DDT adopted as a whole snapshot with credit to its author, Dynamite and tpp-mod (ADR 0041, `CREDITS.md`, `ddt/IMPORT.md`)
- [x] Windows build of the loader and launcher in CI; player zip and GPL source zip workflow (`DDT build`, `DDT release`)
- [x] DDT's own tests run in CI: 274 of 287 pass (open items in `ddt/IMPORT.md`)
- [x] Hard-rule review of DDT (`research/ddt-hard-rule-review.md`)
- [x] Website download page opens for tier releases
- [x] Earlier Bronze work kept as history: Packline movement, handshake and events (loader 0.20.0), Workbench 0.29.0, tier tags (ADR 0028)
- [x] First Silver 1-A run on a Windows PC: launcher starts and works (lead-reported, 2026-12-15)
- [x] Silver 1-A runtime validation: DDT 0.15.4 loads in-game on a copied MGSV game folder (tester-confirmed, 2026-12-15)
- [x] Real two-PC Steam test: partner movement, event delivery and selected world-state synchronization confirmed (tester-confirmed, 2026-12-15)

Next (in this order)
- [ ] Publish Silver 1-A (pre-release, first test build) and watch the first reports
- [ ] First run on Linux with Proton (unknown; networking may need work)
- [ ] Rename the launcher and files to Joint Operations (hotfix letters 1-B and later)
- [ ] Decide the master-server redirect, session creation and FOB-path patches (ADR 0033, 0034, 0036; off until decided)
- [ ] Merge our HUD, location tracking and browser data API onto DDT's loader, one piece at a time
- [ ] Voice chat with walkie-talkies, chat and difficulty tuning for larger teams
- [ ] GATE: legal opinion and Steam App ID position before a stable public release (ADR 0025)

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
