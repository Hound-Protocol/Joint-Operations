# Recruiting kit

Status: Ready, not posted · Updated: 2026-12-10. Nothing here is posted before the first playable Bronze build: the project stays quiet until then ([ADR 0014](decisions/0014-quiet-until-0-1.md)). Before the first playable Bronze build, recruiting is by personal invitation only. The project lead decides when and where to post.

**Two waves.** Before the first playable Bronze build, the project lead builds the core ([ADR 0009](https://github.com/Hound-Protocol/hound-protocol-web/blob/main/Lexicon/decisions/0009-departments-and-ranks.md)), so we invite **Quality** helpers (testers and reviewers). Staff seats (moderators, Discord admins, technical lead, second GitHub owner, release signers) are filled once there is a playable prototype. After the first playable Bronze build, contracts open and we recruit **contractors** for development.

This kit has ready-to-post texts, one pitch per role, answers to the usual questions, and the rules for whoever posts. Every post points to the Discord and the contract board.

- Discord: https://discord.gg/QTpJ89kMCM
- Website: https://hound-protocol.github.io/joint-operations-web/
- Code: https://github.com/Hound-Protocol/Joint-Operations
- Contract specs: [contracts.md](contracts.md)

## Before posting (checklist)
- [x] Wave 1 (now): Quality roles described on the Team page; staff seats marked "After prototype"
- [ ] Wave 2 (after the first playable Bronze build): the contract board has live GitHub issues (contract C15), so newcomers can claim something on day one
- [ ] Discord onboarding is on, and #welcome explains roles
- [x] License decision recorded (ADR 0005). Contributors will ask
- [ ] Someone can answer replies for the first 48 hours
- [ ] Each venue's self-promotion rules read and followed

## Long post (Reddit, forums, Nexus)
**MGSV: Joint Operations: a multiplayer mod in development for Metal Gear Solid V (PC, looking for contributors)**

Hound Protocol is developing **MGSV: Joint Operations**, an open-source multiplayer mod for The Phantom Pain. The long-term design target is up to 16 players in one session. The current Bronze 1 (ALPHA) milestone is a two-player open-free-roam prototype; nothing is playable yet. Seamless arrivals and departures through the game's own mechanics are a design goal, not a demonstrated feature.

**What it is**
- Unofficial, fan-made, non-commercial and open source.
- Probe builds have run on Windows and Linux via Proton; playable-mod support on either platform is not yet established.
- Built in the open: roadmap, architecture and every decision are public.
- Never touches Konami's online services, FOBs or anti-cheat.

**Where we are:** Bronze 1 (ALPHA) development. The loader and Steam connection have been tested, but no playable build exists. The first playable milestone targets two players in open free roam. The long-term target is 16 players; that capacity is not demonstrated. We won't give a release date.

**How it works:** Hound Protocol has four departments: Administration, Development, Quality and Contractor. We run as a contract network. Every task is a contract with a clear goal and acceptance criteria. Take one, deliver it, leave whenever you like. Hand-written and AI-assisted work count the same: what matters is that it meets the criteria and passes review. Completed contracts earn a contractor grade, E to S++, and a signed contributor record.

**Who we need**
- Reverse engineering and game hooks (C++, x64, debuggers)
- Networking (UDP, state sync, Steamworks)
- Linux/Proton and Windows testers with a legal copy of the game
- Docs writers and web developers (community moderators once there is a playable prototype)

**Start here:** join the Discord. Testers can start now. Contracts open to contractors after the first playable Bronze build.
Discord: https://discord.gg/QTpJ89kMCM · Site: https://hound-protocol.github.io/joint-operations-web/

## Short post (Discord servers, Bluesky, X, Mastodon)
Building MGSV: Joint Operations, an unofficial open-source multiplayer mod in development for Metal Gear Solid V (PC). Bronze 1 (ALPHA) targets two-player open free roam; up to 16 players is the long-term target, not a demonstrated capability. Probe builds have run on Windows and Proton. Early stage. Looking for reverse engineers, netcode devs, Proton testers and docs writers. Contract-based: take a task, deliver it, leave any time. https://discord.gg/QTpJ89kMCM

## One-liner (bios, signatures)
MGSV: Joint Operations · open-source multiplayer mod in development · 2-player Bronze prototype target, 16-player long-term target · discord.gg/QTpJ89kMCM

## Role pitches
Use these as replies to "what could I do?" or as separate posts in specialist communities.

| Role | Pitch | First contracts |
|---|---|---|
| **RE / hooks** | Find out how the game spawns the player and companions, and whether more controllable characters can exist. The core unknown of the project | C04, C06, C19 |
| **Networking** | Prove the transport outside the game, then measure 16 players. Steamworks or GameNetworkingSockets experience helps | C09, C10, C20 |
| **Proton tester** | Validate the loader and connection probes under Proton; help establish future playable-build compatibility. Bazzite, SteamOS or any distro with Steam | C02, C05, C21 |
| **Windows tester** | Pin the game build and keep a clean, repeatable test rig | C01, C12 |
| **Tooling** | A mock Steam DLL and bad-network profiles so we can test on one PC | C11, C12 |
| **Docs and community** | Keep the docs readable and help with onboarding | C15, docs fixes |
| **Web and design** | Lobby and session screens, the website | C16 |

## Answers to the usual questions
- **Is this approved by Konami?** No. It is an unofficial fan project, not affiliated with or endorsed by Konami.
- **Will it get me banned?** We never touch FOBs, Konami's servers or anti-cheat. Our sessions are separate from the game's online mode. Each build will say exactly what it changes.
- **Is it co-op?** It's a multiplayer mod in development. The long-term design is one host and up to 15 clients; the current Bronze 1 prototype targets two players and is not playable yet.
- **When is it out?** No date. The roadmap shows the phases and what is done.
- **Do I get paid?** Not now. Every completed contract earns a public, signed contributor record. If donations open later, they go to hosting and development, are reported openly, and any payouts follow the published rules.
- **Can I use AI tools?** Yes, for code, docs and operating tools like Canva. Hand-written and AI-assisted work are reviewed and counted the same way, and you are responsible for what you submit. Generative AI art, music and voices are not accepted.
- **Do I need to commit to anything?** No. Take one contract, finish it or hand it off with a short note.
- **Is the code from another mod?** No. We don't copy other mods' code. We study public documentation and observed game behavior, and credit what we learn from.

## Where to post (to be confirmed by the lead)
| Venue | Text | Notes |
|---|---|---|
| r/metalgearsolid | Long | Check self-promotion rules. Post once, answer replies |
| r/moddergearsolid | Long, technical angle | Lead with RE and research needs |
| Nexus Mods forums (MGSV) | Long | No download yet. Say so clearly |
| Linux gaming communities (r/linux_gaming, Bazzite and Universal Blue forums) | Role pitch: Proton tester | Proton compatibility is an active test area, not a released feature |
| Modding Discords | Short | Only where promotion is allowed, in the right channel |
| Bluesky, X, Mastodon | Short | Add a screenshot of the website |

## Rules for anyone posting for us
- Say clearly that the project is unofficial and early.
- Never promise dates, pay or features.
- Never recruit by naming or criticizing other mods or their authors.
- Never ask anyone for game files, tokens, passwords or personal data.
- Post once per venue. No mass DMs.
- Log what was posted where, with the date, in the moderators' channel so we don't post twice.
