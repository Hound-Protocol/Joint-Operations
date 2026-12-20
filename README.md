<p align="center">
  <img src="https://raw.githubusercontent.com/Hound-Protocol/joint-operations-web/main/site/assets/img/og.png" alt="MGSV: Joint Operations by Hound Protocol" width="720">
</p>

<h1 align="center">MGSV: Joint Operations</h1>

<p align="center">
  <strong>Two-player online co-op for Metal Gear Solid V: The Phantom Pain.</strong><br>
  Mother Base · Afghanistan free roam · Africa free roam · Silver 1-H (BETA)
</p>

<p align="center">
  <a href="https://hound-protocol.github.io/joint-operations-web/">Website</a> ·
  <a href="https://hound-protocol.github.io/joint-operations-web/#/docs">Documentation</a> ·
  <a href="ROADMAP.md">Roadmap</a> ·
  <a href="Lexicon/current-status.md">Current status &amp; Priority 1</a> ·
  <a href="https://github.com/Hound-Protocol/Joint-Operations/releases/tag/silver-1h">Latest beta</a> ·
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

**Joint Operations** provides a fully playable two-player online co-op experience within its currently supported MGSV scope: **Mother Base, Afghanistan free roam and Africa free roam**. The project is in the **Silver 1 (BETA)** release line; the latest published beta is **Silver 1-H**, published 19 December 2026 as a pre-release/nightly. Publication does not mean every change has passed gameplay acceptance; some 1-H behaviours remain untested in-game. See [Current status & Priority 1](Lexicon/current-status.md) for the evidence boundary.

A real two-PC Steam test on 15 December 2026 confirmed partner movement, event delivery and selected shared-world synchronization. The supported two-player mode is playable; the remaining work is to expand coverage, harden edge cases and qualify more systems and platforms. The inherited runtime also contains a much broader set of co-op and world-sync features, but individual systems still have different levels of validation. See [Current status & Priority 1](Lexicon/current-status.md) for the capability matrix, evidence boundaries and remaining work.

Joint Operations is an unofficial, fan-made, non-commercial project by Hound Protocol. It is not affiliated with or endorsed by Konami.

## Current capability

| Feature | Status |
|---|---|
| Two-player online co-op | **Playable beta** |
| Mother Base, Afghanistan and Africa free roam | **Supported play areas** |
| Partner movement and presentation | **Available** |
| Shared world events and state | **Substantial coverage; feature-specific gaps remain** |
| Vehicles and companions | **Partial; support varies by vehicle/system** |
| Story missions, hospital prologue, side ops and cutscenes | **Not generally co-op yet** |
| Three or more players | **Not demonstrated** |
| Windows | **Current gameplay validation path** |
| Native Linux launcher | **Packaged in Silver 1-H; real desktop and gameplay acceptance pending** |
| 16-player sessions | **Long-term target, not a current capability** |

For the latest installation instructions and known issues, use the [Silver 1-H release notes](.github/release-notes/silver-1h.md) and [GitHub release](https://github.com/Hound-Protocol/Joint-Operations/releases/tag/silver-1h).

## Roadmap

The active phase is **Silver 1 (BETA)**: harden the two-player experience, integrate the remaining Joint Operations runtime systems, validate world synchronization and close the most important gameplay gaps. The next delivery priorities and acceptance criteria are maintained in [Current status & Priority 1](Lexicon/current-status.md).

## Hound Protocol

Hound Protocol is the independent, non-commercial community behind Joint Operations. It is organized into four departments:

| Department | Role |
|---|---|
| **Administration** | Direction, decisions, accounts and community |
| **Development** | Architecture and code |
| **Quality** | Testing, reviews and release sign-off |
| **Contractor** | Contributors who take contracts and are graded E to S++ in each field |

Access works like keycards, from **LV1** (visitor) to **LV7** (owner), and every staff member has a verifiable **Hound ID**. Sign in on the website with GitHub to see your keycard and the restricted documents your clearance opens. Every completed contract earns a signed contributor record.

## Get involved

- **Play and test:** check the [latest beta](https://github.com/Hound-Protocol/Joint-Operations/releases/tag/silver-1h), read its known issues, then share test results in the [Discord](https://discord.gg/N4QdnMubgM).
- **Contribute:** read [Can I Contribute?](Lexicon/guides/HP-GDE-017-can-i-contribute.md), the [Contributor Quick Start](Lexicon/guides/HP-GDE-003-contributor-quick-start.md) and [CONTRIBUTING.md](CONTRIBUTING.md).
- **Report a problem:** use the GitHub issue templates or the Discord bug-report channel. Include the release, game build, operating system and steps to reproduce.
- **Follow progress:** the [roadmap](ROADMAP.md), [changelog](CHANGELOG.md) and [current status](Lexicon/current-status.md) describe what is available and what remains.

Hand-written and AI-assisted work are welcome and credited equally, under the [AI Use Policy](Lexicon/guides/HP-POL-002-ai-use-policy.md). Generative AI art, music and voices are not accepted. We are AI-assisted, not vibecoded: a person decides, claims carry evidence labels, and work that has not run live is marked as not run ([policy](Lexicon/guides/HP-POL-002-ai-use-policy.md#1a-ai-assisted-not-vibecoded)).

## Continuity and long-term stewardship

Joint Operations has formally inherited and taken over the codebase of Diamond Dogs Together (DDT), an upstream project that had been abandoned. With the original author's permission and the GPL-3.0 terms retained, Hound Protocol continues that work under the Joint Operations name, with responsibility for long-term maintenance, further development and support for the MGSV multiplayer community. Upstream attribution and the full source/licence record remain in [CREDITS.md](CREDITS.md), [ddt/IMPORT.md](ddt/IMPORT.md) and [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).

## Documentation

| Area | Start here |
|---|---|
| Current feature and evidence status | [Current status & Priority 1](Lexicon/current-status.md) |
| Project sequence | [Roadmap](ROADMAP.md) |
| Everything, by topic | [Knowledge map](Lexicon/knowledge-map.md) |
| Handbook: guides, policies and procedures | [Lexicon/guides/](Lexicon/guides/) or the website's **Docs → Handbook** |
| Architecture | [Architecture](Lexicon/architecture.md) |
| Decisions | [Decisions](Lexicon/decisions/README.md) |
| Research | [Research](research/README.md) |
| Contracts | [Contracts](Lexicon/contracts.md) |
| Legal and clean-room policy | [Legal](Lexicon/legal.md) · [Clean-Room and IP Policy](Lexicon/guides/HP-POL-003-clean-room-and-ip.md) |
| Security | [SECURITY.md](SECURITY.md) |

## Repository layout

```
ddt/          inherited multiplayer runtime, launcher, tests and engineering records
Lexicon/      project status, decisions, plans and handbook
research/     sourced research notes and dated test reports
data/         project records: contracts, contributor records, certificates and indexes
tools/        checks, release, Discord, contract and record tools
.github/      CI workflows, release notes, templates and code owners
```

The website lives in its own repository, [joint-operations-web](https://github.com/Hound-Protocol/joint-operations-web), and reads project documents and records from this repository.

## Requirements and safety

- Each player needs their own legal copy of MGSV: The Phantom Pain on Steam, using the supported game build stated by the release.
- Joint Operations does not distribute game files.
- Nothing may touch Konami's online services, MGO, FOB or anti-cheat.
- Do not combine the beta with another mod that replaces the same loader file unless the release notes explicitly say it is supported.

## License

The JO code is **GPL-3.0-only**, subject to the additional permission stated in [LICENSING.md](LICENSING.md). Documentation is **CC BY-SA 4.0**. Imported components retain their applicable upstream terms in [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md). The Hound Protocol and Joint Operations names and logos are reserved.

## Disclaimer

MGSV: Joint Operations is an unofficial, fan-made, non-commercial project. It is not affiliated with, endorsed by or sponsored by Konami. *Metal Gear*, *Metal Gear Solid* and related names are trademarks of their respective owners.
