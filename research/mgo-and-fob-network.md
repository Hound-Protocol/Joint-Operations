# MGO3 and FOB: what is publicly known about the game's own network side
Author: TrueMan (questions), Claude (AI agent, write-up) · Date: 2026-12-08 · Game build: TPP 1.0.15.4; MGO3 `mgsvmgo.exe` 1.1.2.8 and 1.1.2.9 as named by CERT/CC · Status: desk research

Facts only, in our own words. Nothing here comes from running or opening any game file. The engine-side detail (session class, synchronizers, send cap) is already in [prior-art/mgsv-modding-wiki.md](prior-art/mgsv-modding-wiki.md); this note adds what is known about MGO3 and what it means for Bronze, Silver and Platinum.

## Question
Can the game's own multiplayer code (FOB in our exe, MGO3 in its own exe) tell us how the engine holds several live players, and how much of it is worth reading?

## Findings

### MGO3 as a product (confirmed, several public sources)
- MGO3 is the multiplayer part of MGSV. It supports 16 players on PC, PS4 and Xbox One, and 12 on PS3 and Xbox 360. CERT/CC describes it as an 8 against 8 shooter.
- On PC it is a separate program, `mgsvmgo.exe`, not the `mgsvtpp.exe` we load into. It launched on Steam on 2016-01-19.
- It uses Steam Matchmaking lobbies. The lobby carries data fields set by the host, for example a count of kicked players followed by one Steam ID entry per kicked player.

### The 2026 lobby flaw (confirmed, CERT/CC VU#728712, CVE-2026-19874)
- Version 1.1.2.8 of `mgsvmgo.exe` did not check the kicked-player count from the lobby against the size of its fixed buffer. A lobby host could therefore write past the buffer on every client that joined, and reach code execution. The host role passes to another player when the host leaves, so one bad host could reach a whole match.
- Version 1.1.2.9 fixed it and raised the server and lobby version numbers (15 to 16 and 150 to 160), so older clients cannot join.
- CERT/CC states that the binary has Denuvo-protected regions. (reported by CERT/CC; we have not looked at the file)

### What this means for our design (decision input, not a finding about the game)
- **Validate everything that arrives.** Packline decoders already check length and ranges. Rule for HELLO/WELCOME and every later lane: a count read from the wire is checked against a fixed maximum before it sizes anything, and a Steam lobby field is treated the same way as a packet.
- **A host must not be trusted by default.** Host handover is a real path for abuse in MGO3. Our session should keep host power small and validated.

### The engine's session layer (from the modding wiki, build 1.0.15.3, likely)
- One session class, Steam as the transport, at least 12 synchronizers, a send cap of about 1024 bytes, a bandwidth manager. See the prior-art note for the list.
- We do not know the peer limit of that session layer. The wiki mentions game-socket counts up to 140, which may or may not matter for 16 players. (unknown)

## Would Ghidra on `mgsvmgo.exe` help?
It could answer the question that matters most: how the engine keeps several live player objects at once, which is the open question of the route scan. MGO3 runs 16 players on one engine, so the code that does it is there. Reasons not to start with it:
1. **ADR 0023 covers `mgsvtpp.exe` only.** Opening a second exe needs the lead's decision and a line in the ADR (same rules: exe, project and decompiled code stay local; facts only).
2. **Denuvo.** CERT/CC says the file has Denuvo-protected regions. A static look at the file on disk may show little useful code. We do not remove or bypass copy protection, so what is readable as shipped is what we use.
3. **Rule 3.** The file is only read, never run with our loader, and never connected to Konami's services.
4. **The TPP exe already holds the FOB side.** Its session and synchronizer names are kept as text and can be searched first, at no new legal or technical cost.

## Open questions
- Does `mgsvtpp.exe` hold the 16-player player code, or only the 2-player FOB subset? The route scan's player-type counts and the TPP Ghidra work should say.
- Peer limit of the session layer.
- Whether the lead wants `mgsvmgo.exe` added to ADR 0023 at all.

## Sources
- [CERT/CC VU#728712](https://kb.cert.org/vuls/id/728712), 2026-08-24: the flaw, versions, fix, Denuvo remark, 8 against 8.
- [Cybernews, 2026-08-25](https://cybernews.com/security/metal-gear-online-3-critical-rce-vulnerability/): same flaw, press summary.
- [Metal Gear Informer, 2015-04-21](https://www.metalgearinformer.com/metal-gear-online-will-support-16-players-on-ps4-xbox-one-and-pc-12-on-ps3-and-xbox-360/) and [Konami PC launch, 2016-01-19](https://konami.com/games/us/en/topics/76): player counts, PC launch.
- [MGSV Modding Wiki, Network](https://mgsvmodding.wiki/Network/): engine session layer (no licence found; read for understanding only).
