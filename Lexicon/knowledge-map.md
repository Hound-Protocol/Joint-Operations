# Knowledge map

Status: Current · Updated: 2026-12-20 · Owner: Administration

Everything the project knows, and the one document that holds it. If a topic is not here, it is not written down yet: add it to **Not written yet** below, or write the document. Each fact lives in one place; other documents link to it ([HP-GDE-005](guides/HP-GDE-005-documentation-style.md)).

## Start here
| You want to | Read |
|---|---|
| Know what Joint Operations is | [README](../README.md), the website's About page |
| Install and play the current Silver beta | [Player Guide](guides/HP-GDE-001-player-guide.md), [Linux and Proton](guides/HP-GDE-002-linux-proton.md), [Current status](current-status.md) |
| Find your way on the website | [Using the Website and Documentation](guides/HP-GDE-015-using-the-website.md) |
| Join the community | [Discord Member Guide](guides/HP-GDE-008-discord-members.md) |
| Use GitHub for the first time | [GitHub Basics](guides/HP-GDE-014-github-basics.md) |
| Report a problem | [Reporting a Problem](guides/HP-GDE-016-reporting-a-problem.md) |
| Find out whether you can contribute (you probably can) | [Can I Contribute?](guides/HP-GDE-017-can-i-contribute.md) |
| Contribute | [Contributor Quick Start](guides/HP-GDE-003-contributor-quick-start.md), [CONTRIBUTING](../CONTRIBUTING.md) |
| Look up a word | [Glossary](glossary.md) |

## The project
| Topic | Document |
|---|---|
| Scope: a multiplayer mod for up to 16 players | [ADR 0001](decisions/0001-multiplayer-scope.md) |
| Phases, progress and what comes next | [ROADMAP](../ROADMAP.md) (drawn as Joint Operations Motherbase on the website) |
| Foundation gates and release blockers | [Pre-development plan](pre-development.md), [Risk register](risk-register.md) |
| Active Silver 1 delivery sequence and implementation status | [Current status & Priority 1](current-status.md), [Roadmap](../ROADMAP.md), [Engineering handoff](handoff.md) |
| Every release and what changed | [CHANGELOG](../CHANGELOG.md) |
| News, decisions and milestones | [Dev Log](devlog.md) |
| Short answers to common questions | [Frequently Asked Questions](faq.md) |
| Risks and how we handle them | [Risk register](risk-register.md) |
| External promotion and release announcements require lead approval | [ADR 0014](decisions/0014-quiet-until-0-1.md), [Recruiting kit](recruiting.md) |
| Money: the project takes no donations | [ADR 0039](decisions/0039-no-donations.md) |

## Organization and people
| Topic | Document |
|---|---|
| Hound Protocol, members and open positions | [Team](https://github.com/Hound-Protocol/hound-protocol-web/blob/main/Lexicon/team.md), the website's Team page |
| The four departments, grades E to S++, contract difficulty | [Departments](https://github.com/Hound-Protocol/hound-protocol-web/blob/main/Lexicon/departments.md), [ADR 0009](https://github.com/Hound-Protocol/hound-protocol-web/blob/main/Lexicon/decisions/0009-departments-and-ranks.md) |
| Who decides what: the chain of command | [HP-POL-007](guides/HP-POL-007-chain-of-command.md), [ADR 0013](https://github.com/Hound-Protocol/hound-protocol-web/blob/main/Lexicon/decisions/0013-chain-of-command.md), [Governance](https://github.com/Hound-Protocol/hound-protocol-web/blob/main/Lexicon/governance.md) |
| Seats, terms, handoffs (filled after the playable prototype) | [Governance](https://github.com/Hound-Protocol/hound-protocol-web/blob/main/Lexicon/governance.md), [HP-SOP-007](guides/HP-SOP-007-onboarding-offboarding.md) |
| Keycards LV0 to LV7, the public roster | [ADR 0011](decisions/0011-keycard-access.md), the website's Team page |
| Hound IDs, staff cards, proving who you are | [HP-GDE-009](guides/HP-GDE-009-grades-records-hound-ids.md), [Contributor records](contributor-records.md), [ADR 0017](decisions/0017-hound-id-sign-in.md) |
| Certificates of service (proof of your work) | [ADR 0020](decisions/0020-certificates-of-service.md), [HP-GDE-009](guides/HP-GDE-009-grades-records-hound-ids.md) |
| Signed contributor records | [Contributor records](contributor-records.md), [HP-SOP-004](guides/HP-SOP-004-records-and-ranks.md) |
| Bans (LV0) across GitHub, Discord and Steam | [HP-SOP-012](guides/HP-SOP-012-bans.md), [ADR 0019](decisions/0019-bans-across-accounts.md) |
| Infractions, suspensions and appeals | [HP-POL-009](guides/HP-POL-009-accountability.md), [HP-SOP-011](guides/HP-SOP-011-infractions-and-appeals.md), [ADR 0016](https://github.com/Hound-Protocol/hound-protocol-web/blob/main/Lexicon/decisions/0016-accountability.md) |
| AI agents as tools, and how they are credited | [HP-POL-002](guides/HP-POL-002-ai-use-policy.md), [ADR 0015](https://github.com/Hound-Protocol/hound-protocol-web/blob/main/Lexicon/decisions/0015-ai-agents-and-attribution.md) |
| Using Claude, ChatGPT or Gemini well, and submitting the work | [HP-GDE-018](guides/HP-GDE-018-working-with-ai-assistants.md) |
| Recruiting texts, current beta pitch and posting approval | [Recruiting kit](recruiting.md) |
| Running the organization | [Administration Handbook](guides/HP-GDE-006-admin-handbook.md) |

## Contributing and quality
| Topic | Document |
|---|---|
| Rules every contributor accepts | [HP-POL-001](guides/HP-POL-001-contributor-policy.md) |
| No game files, no copied mod code, clean-room research | [HP-POL-003](guides/HP-POL-003-clean-room-and-ip.md) |
| A contract from draft to record | [HP-SOP-001](guides/HP-SOP-001-contract-lifecycle.md), [all contracts](contracts.md) |
| Pull requests and review | [HP-SOP-002](guides/HP-SOP-002-pull-request-review.md) |
| Definition of done, release gates, bug severity | [HP-POL-006](guides/HP-POL-006-quality-policy.md) |
| Testing and test reports | [HP-GDE-004](guides/HP-GDE-004-quality-testing.md), [HP-GDE-020](guides/HP-GDE-020-testers-field-manual.md), [HP-SOP-005](guides/HP-SOP-005-bug-triage.md) |
| DDT integration audit (point-in-time snapshot, 16 December 2026) | [DDT integration audit](ddt-integration-audit.md); re-check its findings before treating them as current blockers |
| Offline test-coverage audit (point-in-time snapshot, 16 December 2026) | [Offline test-coverage audit](offline-test-coverage-audit.md); distinguish offline/fixture coverage from live Steam and in-game acceptance |
| Versions and releases | [HP-SOP-003](guides/HP-SOP-003-release.md) |
| Activating the live issue-based contract board | [HP-SOP-010](guides/HP-SOP-010-publishing-contracts.md), [CONTRIBUTING.md](../CONTRIBUTING.md) |
| How work flows, from issue to release | [Development process](development-process.md) |
| Writing documents and research notes | [HP-GDE-005](guides/HP-GDE-005-documentation-style.md), [HP-GDE-013](guides/HP-GDE-013-research-notes.md) |

## Community
| Topic | Document |
|---|---|
| The Discord server: roles, channels, rules, setup | [Discord blueprint](discord.md), [HP-GDE-008](guides/HP-GDE-008-discord-members.md), [HP-SOP-008](guides/HP-SOP-008-discord-administration.md) |
| Standards and moderation | [Code of Conduct](https://github.com/Hound-Protocol/hound-protocol-web/blob/main/Lexicon/code-of-conduct.md), [HP-POL-005](guides/HP-POL-005-community-moderation.md) |

## Security, accounts and privacy
| Topic | Document |
|---|---|
| Two-factor, passkeys, signed commits, secrets | [HP-POL-004](guides/HP-POL-004-security-policy.md), [HP-GDE-010](guides/HP-GDE-010-account-security.md) |
| When something leaks | [HP-SOP-006](guides/HP-SOP-006-security-incident.md), [SECURITY](../SECURITY.md) |
| Backups and restore | [HP-SOP-009](guides/HP-SOP-009-backup-and-restore.md) |
| Hound IDs, claiming and restricted documents | [Hound ID and GitHub access](signin.md), [ADR 0021](decisions/0021-github-is-the-login.md), [ADR 0022](decisions/0022-sign-in-returns.md) |
| What the website stores | [Privacy](privacy.md) |
| GitHub settings for owners | [GitHub setup](github-setup.md) |

## Legal, licensing and brand
| Topic | Document |
|---|---|
| Our licenses (GPL-3.0 with permissions, CC BY-SA 4.0, reserved brand) | [LICENSING](../LICENSING.md), [ADR 0005](decisions/0005-license.md), [HP-POL-008](guides/HP-POL-008-licensing-and-attribution.md) |
| Third-party material we use | [THIRD_PARTY_NOTICES](../THIRD_PARTY_NOTICES.md) |
| Legal stance, reverse engineering, the Steam App ID gate | [Legal and ethics](legal.md), [legal landscape research](../research/legal-landscape.md) |
| Never using Konami's online services | [ADR 0006](decisions/0006-no-konami-services.md) |
| Logos, colours, using the brands | [Brand](https://github.com/Hound-Protocol/hound-protocol-web/blob/main/Lexicon/brand.md), [HP-GDE-011](guides/HP-GDE-011-brand-and-media.md) |

## How Joint Operations works (technical)
| Topic | Document |
|---|---|
| Current architecture and synchronization model | [Architecture](architecture.md), [Current status](current-status.md), [World-sync design](../ddt/docs/world-sync-design.md) |
| Current implementation and next delivery priorities | [Current status](current-status.md), [Engineering handoff](handoff.md) |
| Native Player2 creation, lifecycle, input isolation and two-PC proof | [JO-POC-01](engineering/JO-POC-01/README.md), [test protocol](engineering/JO-POC-01/TEST_PROTOCOL.md), [risk register](engineering/JO-POC-01/RISK_REGISTER.md) |
| Historical Bronze Player2 research tasking (not a current release gate) | [JO-POC-01 historical handoff](engineering/JO-POC-01/CLAUDE_START_HERE.md), [JO-INV-14 realization work order](work-orders/player2-realization-investigation.md) |
| Retained legacy Bronze diagnostic tools and their lifecycle | [ADR 0043](decisions/0043-retain-bronze-tools.md), [Bronze work order](work-orders/bronze-1a.md) (historical) |
| The host is authoritative | [ADR 0007](decisions/0007-host-authority.md) |
| Longer-term integration strategy for player counts beyond the current two-player baseline | [ADR 0002](decisions/0002-integration-strategy.md) (proposed); Bronze direction is historical |
| Current Silver transport and future alternatives | [DDT Steam online](../ddt/docs/steam-online.md), [link protocol](../ddt/docs/link-protocol.md), [ADR 0018](decisions/0018-steam-networking-sockets.md) |
| Steam Networking Sockets rather than Messages | [ADR 0018](decisions/0018-steam-networking-sockets.md) (proposed), [comparison](../research/steam-networking-api.md) |
| Loading our code: IHHook plugin or proxy DLL | [ADR 0004](decisions/0004-loader.md) (proposed) |
| One shared detection status | [ADR 0012](decisions/0012-shared-alert.md) |
| Server browser and one-click join | [ADR 0008](decisions/0008-browser-launch.md) (proposed) |
| Every decision record | [Decision index](decisions/README.md) |

## Research (what we know about the game and the tools)
| Topic | Document |
|---|---|
| The game, its build and the Fox Engine | [Game and engine](../research/game-and-engine.md) |
| How the game starts, where our code runs, how a second player comes in | [Launch and second player](../research/launch-and-second-player.md) |
| Native Player2 classes, FOX2 variants, lifecycle and capacity questions | [Native Player2 architecture](../research/native-player2-architecture.md) |
| Do MGO3 and TPP player systems line up? | [MGO3 and TPP player systems](../research/mgo-vs-tpp-player-systems.md) |
| How to get more than two players, and the test ladder | [More than two players: theory](../research/more-than-two-players-theory.md) |
| Player2 input adapter and local identity ownership | [Player2 input and identity](../research/player2-input-and-identity.md) |
| Infinite Heaven's reserve-soldier pool and vanilla-data caveats | [Reserve-soldier pool](../research/reserve-soldier-pool.md) |
| DDT's native partner-puppet, input isolation and experimental four-player allocation | [DDT implementation audit](../research/prior-art/diamond-dogs-together-implementation-audit.md) |
| DDT methods we adopt, the slot-route decision and the 16-player table | [DDT lessons](../research/prior-art/ddt-lessons.md), [DDT docs index](../research/prior-art/ddt-docs-index.md) |
| What a session must keep in sync, and in which order we build it | [State inventory](../research/state-inventory.md) (draft) |
| The enemy AI: perception, alert phases, reinforcements | [Enemy AI](../research/ai-system.md) |
| Existing mods and loaders | [Modding ecosystem](../research/modding-ecosystem.md), [Dynamite study](../research/prior-art/dynamite.md), [DDT implementation audit](../research/prior-art/diamond-dogs-together-implementation-audit.md) |
| File formats and tools | [File formats and tools](../research/file-formats-and-tools.md) |
| Steam networking, lobbies and the App ID | [Steam networking](../research/steam-networking.md), [Steam interfaces](../research/steam-interfaces.md) |
| Netcode techniques | [Networking playbook summary](../research/networking-playbook-summary.md) |
| Linux and Proton | [Proton](../research/proton.md) |
| Joining from the website | [Browser launch](../research/browser-launch.md) |
| Dated Linux/Proton test evidence | [12 December route scan](../research/test-runs/2026-12-12-linux-route-scan.md) (read-only; camera interpretation remains inferred), [13 December manager probe](../research/test-runs/2026-12-13-linux-manager-probe.md) (public summary only; full details remain private under ADR 0038) |
| What research comes next | [Phase 1 research plan](phase1-research-plan.md), [research index](../research/README.md) |

## The website
| Topic | Document |
|---|---|
| Using it | [HP-GDE-015](guides/HP-GDE-015-using-the-website.md) |
| Building and changing it | [HP-GDE-012](guides/HP-GDE-012-website-maintainers.md) |

## Not written yet
Topics we know we need, with when they become useful:
| Topic | When |
|---|---|
| Reproducible Windows and Proton test environment record (contracts C01, C02) | Current Windows beta acceptance and Linux/Proton qualification |
| Installing and troubleshooting Joint Operations | Current Silver 1 beta and its release notes |
| Hosting and troubleshooting a co-op session | Current two-player baseline; see the Sessions Guide and Priority 1 plan |
| Native code style and review checklist (C++, Lua) | When code starts |
| Mod API guide for mod authors | Phase 4 |
