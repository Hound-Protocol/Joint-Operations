# Decision records

Each significant decision gets a short record: context, the decision, and its consequences. Records are never deleted. A changed decision gets a new record that **supersedes** the old one.

Status values: **Proposed** (waiting for the project lead), **Accepted**, **Superseded**, **Rejected**.

The numbering gaps at **0009, 0013, 0015 and 0016 are intentional**: these accepted governance records were moved to the Hound Protocol website repository and remain linked below. They are not missing JO decisions and must not be recreated here.

| # | Decision | Status |
|---|---|---|
| [0001](0001-multiplayer-scope.md) | Joint Operations is a multiplayer mod that brings online functionality into the single-player world | Accepted |
| [0002](0002-integration-strategy.md) | Build on the engine's own multiplayer layer first; own netcode as fallback | Proposed |
| [0003](0003-transport.md) | Steam networking through the game's Steam API; open-source GNS for direct connections (Messages or Sockets: see 0018) | Proposed |
| [0004](0004-loader.md) | Native code ships as an IHHook-compatible plugin, with a standalone proxy fallback | Proposed |
| [0005](0005-license.md) | Code GPL-3.0-only with a Steamworks/MGSV linking permission; docs CC BY-SA 4.0; brand reserved | Accepted |
| [0006](0006-no-konami-services.md) | Never use Konami online services; matchmaking by Steam or our own server | Accepted |
| [0007](0007-host-authority.md) | The host is authoritative; other players join as clients | Accepted |
| [0008](0008-browser-launch.md) | Server browser on the website and one-click join, Battlelog-style: session registry API, `jointops://` launcher, straight to equipment, then deploy | Proposed |
| [0009](https://github.com/Hound-Protocol/hound-protocol-web/blob/main/Lexicon/decisions/0009-departments-and-ranks.md) | Four departments (Administration, Development, Quality, Contractor), contractor grades E to S++, 0.1 built by the project lead | Accepted · moved to Hound Protocol |
| [0010](0010-funding.md) | Donations open at version 0.1, through a fiscal host | Superseded by 0039 |
| [0011](0011-keycard-access.md) | Keycard access levels LV1 to LV7, GitHub teams as the source, server-side checks, matching Discord roles | Accepted (sign-in part live via ADR 0017) |
| [0012](0012-shared-alert.md) | One session detection status (Hidden, Searching, Detected); spotted players join it, others stay hidden; per-outpost phases underneath (proposed) | Accepted, revised |
| [0013](https://github.com/Hound-Protocol/hound-protocol-web/blob/main/Lexicon/decisions/0013-chain-of-command.md) | Chain of command: social, technical and organizational authority, open communication, transparency | Accepted · moved to Hound Protocol |
| [0014](0014-quiet-until-0-1.md) | Quiet development until 0.1: no promotion, quiet recruiting, public launch with 0.1 | Accepted |
| [0015](https://github.com/Hound-Protocol/hound-protocol-web/blob/main/Lexicon/decisions/0015-ai-agents-and-attribution.md) | AI agents are contractors' tools; work credited to the person with the agent named, detected from commit trailers | Accepted · moved to Hound Protocol |
| [0016](https://github.com/Hound-Protocol/hound-protocol-web/blob/main/Lexicon/decisions/0016-accountability.md) | Accountability: infractions for contributors and role holders, three suspend, no time limits, appeals | Accepted · moved to Hound Protocol |
| [0017](0017-hound-id-sign-in.md) | Hound ID proof with the holder's SSH signing key; GitHub sign-in with restricted documents in private repositories (live since v0.0.22) | Partly superseded by 0021 |
| [0018](0018-steam-networking-sockets.md) | Steam Networking Sockets for the Steam path: listen socket on the host, poll group, lanes, status callback by config; Messages as fallback | Proposed |
| [0019](0019-bans-across-accounts.md) | Bans (LV0) by GitHub account number, covering linked Discord and Steam accounts; enforced at the relay, GitHub, Discord and the session registry; no IP bans | Accepted |
| [0020](0020-certificates-of-service.md) | Signed certificates of service: a summary of a person's records, grades and clearance, checked in the browser and printable on A4 | Accepted |
| [0021](0021-github-is-the-login.md) | GitHub is the login: no sign-in or relay on the website; Hound IDs looked up by GitHub username; claims and restricted documents on GitHub | Partly superseded by 0022 (sign-in) |
| [0022](0022-sign-in-returns.md) | Sign-in returns, identity only: a storage-free Worker confirms GitHub, Discord or Steam and hands the site a signed 12-hour pass; GitHub stays the Hound ID and still decides claims and access | Accepted |
| [0023](0023-code-analysis-with-ghidra.md) | Our own route to a second player: code analysis of the retail exe in Ghidra on the analyst's computer; facts shared, decompiled code stays local; no debug build; other mods' code read only for facts, clean room | Accepted |
| [0024](0024-spotter-cinematic-tools.md) | Spotter, cinematic tools (free camera, camera paths, time and weather, record and replay, director slot) after 0.1; no posing or spawning | Accepted |
| [0025](0025-ddt-style-local-build.md) | Game-derived data is built on each player's own PC, never hosted by us; we learn from DDT and Dynamite and build our own code. Until accepted, hard rule 1 and HP-POL-003 section 2 are updated to match | Accepted (point 3 amended by 0040) |
| [0026](0026-versioning-tiers.md) | Versioning by tier: Bronze, Silver, Platinum, then Release; numbers for features, letters for hotfixes; replaces the mod's 0.x line and the word probe | Accepted |
| [0027](0027-bronze-scope-and-native-build.md) | Bronze 1 scope: two players in open free roam, pairing by F9 to a linked Steam ID, native build on Packline, no Lua layer in Bronze | Accepted |
| [0028](0028-stage-labels-and-version-rule.md) | Stage labels (Bronze ALPHA, Silver BETA, Platinum PRE-RELEASE, Release RELEASE); number = version, letter = hotfix; tags `bronze-1`, `bronze-1a` | Accepted |
| [0029](0029-web-api-and-identity.md) | Web API and identity: a proposed session registry (`hp-registry`) next to `hp-auth`, signed-in GitHub or Steam accounts, versioned `/v1` | Accepted (2026-12-12); nothing built yet |
| [0030](0030-test-harness.md) | Automated test harness: the game in containers, an in-loader command server, harness-only builds | Accepted (2026-12-12); harness builds only |
| [0031](0031-packline-versioning.md) | Packline versioning rule: bump the protocol number on a wire-format break, gate additive features by loader version | Accepted (2026-12-12) |
| [0032](0032-packline-umbrella.md) | Packline as the one multiplayer supplement system: netcode, chat, HUD, data (voice reserved); names first, chat on the wire later | Accepted (2026-12-12) |
| [0033](0033-lua-allowed.md) | A Lua layer is allowed (replaces point 4 of 0027); engine switches first natively, then Lua, raw writes last | Accepted |
| [0034](0034-engine-hooks-allowed.md) | Engine hooks and unusual routes are allowed for more players; hard rules and the per-step "go" stay | Accepted |
| [0035](0035-slot-route-a-first.md) | Slot route: hooks and Lua first, the data route designed as fallback and as the way to scale | Accepted |
| [0036](0036-one-pc-lab.md) | One-PC lab: two game copies, our own link over loopback only; no fake Steam identity, no stand-in master server | Accepted |
| [0037](0037-launcher-and-web-join.md) | One-time launcher with a console window, signed updates, search on any setup, and web Join; sessions list later | Accepted |
| [0038](0038-private-lab.md) | A private lab for new second-slot research, published at milestones | Accepted |
| [0039](0039-no-donations.md) | No donations: no donate button, no Sponsors, no fiscal host; replaces 0010 | Accepted |
| [0040](0040-ddt-reuse-with-authors-permission.md) | Code written by the DDT author may be reused with his permission; Dynamite-derived parts stay excluded; release block lifted 2026-12-14 after his message | Accepted |
| [0041](0041-continue-ddt.md) | Joint Operations builds on DDT under its own name and symbols: the whole repository is adopted with credit; Dynamite-derived files keep their licence; hard rules still decide what is enabled | Accepted |
| [0042](0042-silver-1a-first-ddt-build.md) | Silver 1-A is the first Joint Operations build on DDT: a pre-release, untested in game, started by the lead; update kinds Major, Utility and Hotfix | Accepted |
| [0043](0043-retain-bronze-tools.md) | Retain the former Bronze loader, XInput stand-in, link test and Workbench as archived, manually buildable diagnostics; no longer current Silver runtime | Accepted |

**Versioning note:** records written before ADR 0028 may use “0.1” or “Bronze 1-A” as earlier names for the first playable milestone. Current project language is **Bronze 1 (ALPHA)**; a suffix letter (for example Bronze 1-A) is a hotfix only. Historical records remain unchanged unless their current instructions need correction.

## Template
```
# NNNN: Title
Status: Proposed · Date: YYYY-MM-DD · Deciders:

## Context
## Decision
## Consequences
## Alternatives considered
```
