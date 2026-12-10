# Roadmap

Status: Current · Updated with every release ([HP-SOP-003](docs/guides/HP-SOP-003-release.md), step 2)

## Phase 0: Foundation (current)
Gates and sequence are in docs/pre-development.md.
- [x] Repository created (public) and website built
- [x] Core docs written: team, legal, architecture, governance, process, decisions, research
- [x] CI checks for pull requests, browser tests in Chromium, Firefox and WebKit
- [x] Website live on GitHub Pages, releases published automatically
- [x] License chosen: GPL-3.0 with a Steamworks and MGSV permission, docs CC BY-SA 4.0, brand reserved (ADR 0005)
- [x] Donation policy decided: donations open at 0.1 (ADR 0010)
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
- [x] Discord structure set up (see docs/discord.md)
- [x] Quiet until 0.1 decided (ADR 0014)
- [ ] Steam App ID position recorded (legal.md, contract C14)
- [ ] Branch protection requires the Checks and Contributor standing checks
- [ ] Proton test environment defined (contract C02)

## Phase 1: Research (see docs/phase1-research-plan.md)
- [x] Summarize networking playbook into research/ in our own words
- [x] Desk research: Steam interfaces (R13), file formats and tools, Proton on Bazzite
- [x] Desk research: how the enemy AI notices, reports and hunts (research/ai-system.md)
- [x] Desk research: how MGSV starts and where a second player can come in, the state to sync (draft), Steam Networking Messages or Sockets (ADR 0018 proposed)
- [x] Contract specs with acceptance criteria for all Phase 1 work (docs/contracts.md)
- [x] Test kit: JO_Workbench 0.1.0 installs the loader, collects reports, removes it (workbench/)
- [x] Loader 0.0.2: crash and debug-output watch, to see why a third player fails
- [x] Public probes: Probe 3-0B on GitHub pre-releases and the website's Download page
- [x] First real run on Windows: loader works, build 1.0.15.4 pinned (research/test-runs/)
- [x] Consolidated static research on native Player2 architecture, retail single/two-player FOX2 variants, input-adapter ownership and IH reserve soldiers (research/); runtime capability remains unproven
- [x] Audited DDT's native Player2 partner-puppet, input-isolation and experimental allocation architecture (research/prior-art/diamond-dogs-together-implementation-audit.md); JO runtime proof remains open
- [ ] Decode the retail Player2 FOX2 variants structurally and trace their runtime loader/instance path (JO-INV-12 onward)
- [ ] Engine session spike: 3 or more players in one session (R12)
- [ ] Steam interfaces reachable from the game process (R13)
- [ ] Document how MGSV launches and how a second player can be introduced
- [ ] Identify game state that must be synced
- [ ] Enemy AI on a rig: perception of several players, CP phases, search targets (C28)
- [ ] Decide Steam API: Networking Messages vs Networking Sockets
- [ ] Set up mock Steam DLL and bad-network test profiles (clumsy, tc netem)

## Phase 2: 0.1 (2 players)
Execution plan: [JO-POC-01 — Open-World Two-Player Prototype](docs/engineering/JO-POC-01/README.md). Work is gated: prove local native Player2 creation and input isolation before beginning two-PC movement integration. See the linked test protocol and risk register for acceptance criteria.
- [ ] Integration strategy decided (ADR 0002)
- [ ] Two-player session on Windows
- [ ] Same session under Proton on Linux
- [ ] Basic host-to-client state sync
- [ ] Shared detection status working for 2 players (ADR 0012)
- [ ] Direct IP path working
- [ ] GATE: Steam App ID and rights resolved before any player-facing build
- [ ] Critical seats filled once a playable prototype exists: technical lead, second GitHub owner, Discord admins, moderators
- [ ] Public launch: release, announcement, contracts open (ADR 0014)

## Phase 3: Scale to 16
- [ ] 4, 8, then 16 players with stable sync
- [ ] Priority and interest management
- [ ] Performance measured on modest hardware

## Phase 4: Experience and ecosystem
- [ ] Seamless join and leave with transitions
- [ ] Session Browser with one-click join (ADR 0008)
- [ ] Host migration
- [ ] Mod API
- [ ] Dedicated server research (a host without a player)

## Open questions
- A new, less generic name for the project, themed on 16-player MGS V and safe to use. Not urgent.
- Infraction records: public with names, or names private with a public summary.

## Rule
No phase starts until the previous checklist is complete or explicitly deferred by the project lead. This file is updated in every release pull request.
