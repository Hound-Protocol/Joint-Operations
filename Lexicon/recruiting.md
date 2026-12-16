# Recruiting kit

Status: Ready for review, not posted · Updated: 2026-12-16. Joint Operations now has a playable two-player Silver 1 beta. This kit is not published automatically: the project lead approves each external post, venue and wording. The issue-based contract board is a separate activation step.

**Two lanes.** Quality testers and reviewers can help validate the current beta now. Development contributors can work through approved pull requests. Issue-based contractor work begins only when the project lead publishes the planned contracts as GitHub issues and confirms that the board is open. Staff seats remain appointments made through Administration.

This kit has ready-to-post texts, one pitch per role, answers to the usual questions, and the rules for whoever posts. Every post points to the Discord and the contract board.

- Discord: https://discord.gg/QTpJ89kMCM
- Website: https://hound-protocol.github.io/joint-operations-web/
- Code: https://github.com/Hound-Protocol/Joint-Operations
- Contract specs: [contracts.md](contracts.md)

## Before posting (checklist)
- [x] Wave 1 (now): Quality roles described on the Team page; staff seats marked "After prototype"
- [ ] Contractor activation: publish the selected contract issues, confirm dependencies and acceptance criteria, then announce that the board is live
- [ ] Discord onboarding is on, and #welcome explains roles
- [x] License decision recorded (ADR 0005). Contributors will ask
- [ ] Someone can answer replies for the first 48 hours
- [ ] Each venue's self-promotion rules read and followed

## Long post (Reddit, forums, Nexus)
**MGSV: Joint Operations: a multiplayer mod in development for Metal Gear Solid V (PC, looking for contributors)**

Hound Protocol is developing **MGSV: Joint Operations**, an open-source multiplayer mod for The Phantom Pain. The current Silver 1 beta provides a fully playable two-player online co-op experience in Mother Base, Afghanistan free roam and Africa free roam. The latest beta is Silver 1-F. The long-term target is up to 16 players, but only two-player sessions are currently demonstrated. Seamless arrivals and departures and full campaign coverage remain future work.

**What it is**
- Unofficial, fan-made, non-commercial and open source.
- Windows is the current gameplay validation path. Silver 1-F includes a native Linux launcher, but real desktop launch and Linux/Proton gameplay acceptance remain outstanding.
- Built in the open: roadmap, architecture and every decision are public.
- Never touches Konami's online services, FOBs or anti-cheat.

**Where we are:** a playable two-player beta, with an active Priority 1 programme for release reliability, launcher integration, runtime HUD/location feedback, world-sync validation, enemy/vehicle/companion gaps and platform testing. Story missions, side ops, the hospital prologue and cutscenes are not generally co-op. Three-or-more-player capacity is not demonstrated. We won't give a release date.

**How it works:** Hound Protocol has four departments: Administration, Development, Quality and Contractor. We run as a contract network. Every task is a contract with a clear goal and acceptance criteria. Take one, deliver it, leave whenever you like. Hand-written and AI-assisted work count the same: what matters is that it meets the criteria and passes review. Completed contracts earn a contractor grade, E to S++, and a signed contributor record.

**Who we need**
- Reverse engineering and game hooks (C++, x64, debuggers)
- Networking (UDP, state sync, Steamworks)
- Linux/Proton and Windows testers with a legal copy of the game
- Docs writers and web developers (community moderators once there is a playable prototype)

**Start here:** join the Discord and read the current status. Testers and reviewers can help now. Contract work is claimable only after the project lead publishes the relevant GitHub issues and announces that the board is live.
Discord: https://discord.gg/QTpJ89kMCM · Site: https://hound-protocol.github.io/joint-operations-web/

## Short post (Discord servers, Bluesky, X, Mastodon)

MGSV: Joint Operations is a playable two-player online co-op beta for Metal Gear Solid V on PC. Silver 1-F supports Mother Base and Afghanistan/Africa free roam. Full story co-op is not complete; Linux/Proton gameplay and larger sessions still need acceptance. We are looking for Windows testers, reverse engineers, networking developers, vehicle/AI specialists and documentation contributors. https://discord.gg/N4QdnMubgM

## One-liner (bios, signatures)
MGSV: Joint Operations · playable two-player co-op beta for MGSV PC · Silver 1-F · discord.gg/N4QdnMubgM

## Role pitches
Use these as replies to "what could I do?" or as separate posts in specialist communities.

| Role | Pitch | First contracts |
|---|---|---|
| **RE / hooks** | Find out how the game spawns the player and companions, and whether more controllable characters can exist. The core unknown of the project | C04, C06, C19 |
| **Networking** | Prove the transport outside the game, then measure 16 players. Steamworks or GameNetworkingSockets experience helps | C09, C10, C20 |
| **Proton tester** | Validate the native launcher on a real Linux desktop, then test in-game host/join and sustained co-op under Bazzite/Proton. Record Steam, Proton, GPU and driver details. | C02, C05, C21 |
| **Windows tester** | Pin the game build and keep a clean, repeatable test rig | C01, C12 |
| **Tooling** | A mock Steam DLL and bad-network profiles so we can test on one PC | C11, C12 |
| **Docs and community** | Keep the docs readable and help with onboarding | C15, docs fixes |
| **Web and design** | Lobby and session screens, the website | C16 |

## Answers to the usual questions
- **Is this approved by Konami?** No. It is an unofficial fan project, not affiliated with or endorsed by Konami.
- **Will it get me banned?** We never touch FOBs, Konami's servers or anti-cheat. Our sessions are separate from the game's online mode. Each build will say exactly what it changes.
- **Is it co-op?** Yes. The Silver beta supports two-player online co-op in Mother Base and Afghanistan/Africa free roam. Full story, side-op and cutscene co-op is not complete. Up to 16 players is a long-term target, not a current capability.
- **When is it out?** No date. The roadmap shows the phases and what is done.
- **Do I get paid?** No. The project takes no donations, so there is no money to pay out. Every completed contract earns a public, signed contributor record.
- **Can I use AI tools?** Yes, for code, docs and operating tools like Canva. Hand-written and AI-assisted work are reviewed and counted the same way, and you are responsible for what you submit. Generative AI art, music and voices are not accepted.
- **Do I need to commit to anything?** No. Take one contract, finish it or hand it off with a short note.
- **How are third-party components handled?** See CREDITS.md, THIRD_PARTY_NOTICES.md and ddt/IMPORT.md for the source and licence record. Work outside the documented adopted components must follow the clean-room policy.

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
