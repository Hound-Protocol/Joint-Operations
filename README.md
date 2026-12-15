<p align="center">
  <img src="https://raw.githubusercontent.com/Hound-Protocol/joint-operations-web/main/site/assets/img/og.png" alt="MGSV: Joint Operations by Hound Protocol" width="720">
</p>

<h1 align="center">MGSV: Joint Operations</h1>

<p align="center">
  <strong>A multiplayer mod in development for Metal Gear Solid V: The Phantom Pain. Long-term target: up to 16 players in open-world sessions.</strong><br>
  Windows and Proton probe-tested · No playable build yet · Unofficial fan project
</p>

<p align="center">
  <a href="https://hound-protocol.github.io/joint-operations-web/">Website</a> ·
  <a href="https://hound-protocol.github.io/joint-operations-web/#/docs">Documentation</a> ·
  <a href="ROADMAP.md">Roadmap</a> ·
  <a href="https://discord.gg/N4QdnMubgM">Discord</a> ·
  <a href="CHANGELOG.md">Changelog</a>
</p>

<p align="center">
  <a href="https://github.com/Hound-Protocol/Joint-Operations/actions/workflows/checks.yml"><img alt="Checks" src="https://github.com/Hound-Protocol/Joint-Operations/actions/workflows/checks.yml/badge.svg"></a>
  <a href="https://github.com/Hound-Protocol/Joint-Operations/actions/workflows/pages.yml"><img alt="Website" src="https://github.com/Hound-Protocol/Joint-Operations/actions/workflows/pages.yml/badge.svg"></a>
  <a href="https://github.com/Hound-Protocol/Joint-Operations/releases"><img alt="Release" src="https://img.shields.io/github/v/release/Hound-Protocol/Joint-Operations?include_prereleases&label=release"></a>
  <a href="https://discord.gg/N4QdnMubgM"><img alt="Discord" src="https://img.shields.io/badge/discord-join-5865F2"></a>
</p>

---

## About
**Joint Operations** aims to bring the game's online functionality into the single-player world. The long-term session design has one **host** and up to 15 **clients**, with the host commanding the session from the helicopter, the Command Center and Mother Base. Seamless arrivals and departures through the game's own mechanics are a design goal, not a demonstrated feature.

It is a **multiplayer mod**. Hound Protocol and Joint Operations are an independent fan project: Konami has no part in it and no connection to it.

**Hound Protocol** is the fan organization behind it, at [github.com/Hound-Protocol](https://github.com/Hound-Protocol). It is not related to other projects with a similar name. It is led by one project lead (the owner, level LV7); the other leadership seats are filled once there is a playable prototype ([chain of command](Lexicon/guides/HP-POL-007-chain-of-command.md)).

> **Status: Bronze 1 (ALPHA) in development.** Nothing is playable yet. Earlier probes verified that the loader runs on Windows and through Proton and that Steam Networking Messages can connect two game processes. The current Bronze work has added a tested-in-memory Packline movement/session/events layer, but no live two-PC movement acceptance or working second character is proven. Windows and Proton playable support remain unverified. Bronze 1 targets two players in open free roam. Findings: [research/test-runs](research/test-runs/).

## Highlights
| Feature | Status | What that means |
|---|---|---|
| **Up to 16 players** | Long-term target | One host and up to 15 clients; capacity in JO free roam is not yet demonstrated |
| **Two-player free roam** | Bronze 1 goal | First playable milestone; no working second character or live two-PC acceptance yet |
| **Windows and Linux** | Probe-tested only | Loader and connection tests ran on Windows and Linux via Proton; playable support remains unverified |
| **One-click join** | Planned | Website session search and in-game deployment ([ADR 0008](Lexicon/decisions/0008-browser-launch.md)) |
| **Built in the open** | Current | Decisions, risks and research notes are published |

## Roadmap
| Phase | Goal | Status |
|---|---|---|
| 0 · Foundation | Organization, docs, website, research | Substantially complete; remaining environment and governance checks are tracked in ROADMAP.md |
| 1 · Research and feasibility | Engine sessions, Steam interfaces, Player2 route, state to sync | Desk research is extensive; runtime Player2 and transport questions remain open |
| 2 · Bronze 1 (ALPHA) | Two players in open free roam | Active: Packline slices are implemented; Player2, live two-PC validation, HUD and soak gates remain |
| 3 · Scale | 4, 8, then 16 players | Planned |
| 4 · Experience | Seamless join and leave, mod API, server browser | Planned |

Full details: [ROADMAP.md](ROADMAP.md).

## Hound Protocol
Hound Protocol is an open-source, non-commercial community. We make Joint Operations, a multiplayer mod for Metal Gear Solid V: The Phantom Pain. It is organized in four departments:

| Department | Role |
|---|---|
| **Administration** | Direction, decisions, accounts, community |
| **Development** | Architecture and code |
| **Quality** | Testing, reviews, release sign-off |
| **Contractor** | Contributors who take contracts and are graded E to S++ in each field |

Access works like keycards, from **LV1** (visitor) to **LV7** (owner), and every staff member has a verifiable **Hound ID**. Sign in on the website with GitHub to see your keycard and the restricted documents your clearance opens. Every completed contract earns a signed record that anyone can check on the website. See [departments and grades](https://github.com/Hound-Protocol/hound-protocol-web/blob/main/Lexicon/departments.md), [keycard access](Lexicon/decisions/0011-keycard-access.md) and [sign-in](Lexicon/decisions/0017-hound-id-sign-in.md).

## Get involved
- **Play:** follow the [Player Guide](Lexicon/guides/HP-GDE-001-player-guide.md) when a playable Bronze build is released.
- **Test:** testers on Windows and Linux are welcome now. Join the [Discord](https://discord.gg/N4QdnMubgM) ([how](Lexicon/guides/HP-GDE-008-discord-members.md)) and read the [Quality Guide](Lexicon/guides/HP-GDE-004-quality-testing.md) and the [Tester's Field Manual](Lexicon/guides/HP-GDE-020-testers-field-manual.md).
- **New to GitHub?** [GitHub Basics](Lexicon/guides/HP-GDE-014-github-basics.md) takes you from no account to your first pull request.
- **Build:** contracts open after the first playable Bronze build. Start with the [Contributor Quick Start](Lexicon/guides/HP-GDE-003-contributor-quick-start.md) and [CONTRIBUTING.md](CONTRIBUTING.md).

Hand-written and AI-assisted work are welcome and credited equally, under the [AI Use Policy](Lexicon/guides/HP-POL-002-ai-use-policy.md). Generative AI art, music and voices are not accepted. We are AI-assisted, not vibecoded: a person decides, claims carry evidence labels, and work that has not run live is marked as not run ([how we define it](Lexicon/guides/HP-POL-002-ai-use-policy.md#1a-ai-assisted-not-vibecoded)).

## Documentation
| Area | Start here |
|---|---|
| Everything, by topic | [Knowledge map](Lexicon/knowledge-map.md) |
| Handbook: guides, policies, procedures | [Lexicon/guides/](Lexicon/guides/) or the website's **Docs → Handbook** |
| Using the website | [HP-GDE-015](Lexicon/guides/HP-GDE-015-using-the-website.md) |
| Plan and gates | [Lexicon/pre-development.md](Lexicon/pre-development.md) |
| Architecture | [Lexicon/architecture.md](Lexicon/architecture.md) |
| Decisions | [Lexicon/decisions/](Lexicon/decisions/README.md) |
| Research | [research/](research/README.md) |
| Contracts | [Lexicon/contracts.md](Lexicon/contracts.md) |
| Governance and team | [Lexicon/governance.md](https://github.com/Hound-Protocol/hound-protocol-web/blob/main/Lexicon/governance.md) · [Lexicon/team.md](https://github.com/Hound-Protocol/hound-protocol-web/blob/main/Lexicon/team.md) |
| Legal | [Lexicon/legal.md](Lexicon/legal.md) · [Clean-Room and IP Policy](Lexicon/guides/HP-POL-003-clean-room-and-ip.md) |
| Security | [SECURITY.md](SECURITY.md) |

## Repository layout
```
Lexicon/         plans, decisions, governance, and the handbook (Lexicon/guides/)
research/     sourced research notes
data/         project records: contracts, contributor records, certificates, infractions, staff, library and handbook indexes
tools/        checks, Discord setup, contract and record tools
.github/      CI workflows, templates, code owners
```
The website lives in its own repository, [joint-operations-web](https://github.com/Hound-Protocol/joint-operations-web), and reads the documents and records from this one.

## Requirements and rules
- Your own legal copy of MGSV on Steam. This project does not distribute the game or any of its files.
- No game files or third-party mod code are included in JO releases. Public projects may be studied for documented facts and prior art; sources and clean-room boundaries are recorded in [research](research/README.md) and the [Clean-Room and IP Policy](Lexicon/guides/HP-POL-003-clean-room-and-ip.md).

## Research acknowledgements
We thank **Taylor** (GitHub `TrollTaylor`), author of [Diamond Dogs Together](https://github.com/TrollTaylor/diamond-dogs-together), for his MGSV multiplayer work and for his permission to adopt code he wrote. His repository now points people to this project. We also credit **Dynamite** (by unknown321) as prior art for MGSV multiplayer research. Dynamite's code is not included, copied or ported: parts of Diamond Dogs Together that were adapted from Dynamite stay excluded ([ADR 0040](Lexicon/decisions/0040-ddt-reuse-with-authors-permission.md)). The findings and provenance are documented in [Dynamite research](research/prior-art/dynamite.md) and the [DDT source audit](research/prior-art/diamond-dogs-together-implementation-audit.md). [Third-party notices](THIRD_PARTY_NOTICES.md) lists the components actually used or bundled by JO, including any code adopted from Diamond Dogs Together.

## License
Code is **GPL-3.0-only** with an additional permission under GPLv3 section 7 for linking/combining with MGSV and the Steamworks SDK. The standard GPL text is in [LICENSE](LICENSE); the exact additional permission is stated in [LICENSING.md](LICENSING.md). Documentation is **CC BY-SA 4.0**. The Hound Protocol and Joint Operations names and logos are reserved. Forks are welcome; they must stay open, keep the credits and use their own name. See also [ADR 0005](Lexicon/decisions/0005-license.md).

## Disclaimer
MGSV: Joint Operations is an unofficial, fan-made, non-commercial project. It is not affiliated with, endorsed by or sponsored by Konami. *Metal Gear*, *Metal Gear Solid* and related names are trademarks of their respective owners.
