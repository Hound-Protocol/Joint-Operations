# 0032: Packline as the one multiplayer supplement system
Status: Accepted (lead's go, 2026-12-12) · Date: 2026-12-11 · Deciders: project lead

## Context
Everything that makes two players share a game is split over several pieces today:

| Part | Where it lives | Wire |
|---|---|---|
| Netcode (handshake, movement, desync hash, events) | Packline, channel 11 | Packline |
| Chat | link channel 10 | separate |
| HUD (what the player sees about the link) | `jo_hud.h`, `jo_hudbronze.h` | none (local) |
| Shared data (session state, later game data) | not defined | none |

Each part has its own names and its own version rule. A new reader cannot tell which part belongs to "the multiplayer supplement". ADR 0031 fixes versioning for Packline only.

## Decision (accepted 2026-12-12)
1. **Packline is the umbrella name** for all supplement systems that make a game session shared. It has four parts: **netcode**, **chat**, **HUD** and **data**. Voice is reserved (no work planned).
2. **Phase 1, names and docs only.** Docs, headers and the HUD Workbench use the four part names. No wire change, no protocol bump, no behaviour change.
3. **Phase 2, chat on a Packline lane.** Chat moves from link channel 10 to a lane inside channel 11. This changes the wire, so it follows ADR 0031: a protocol bump and the lead's go.
4. **Data means session and game state** that both players must agree on (session state, flags, later game data). What counts as "data" is set per item in its own ADR; none is added by this one.
5. **The HUD stays local.** It reads Packline state and never sends anything. It is a part of Packline for naming and docs only.
6. **One versioning rule** for all parts: ADR 0031.

## Consequences
- One name and one place in the docs for everything about sharing a session.
- Phase 1 costs nothing at run time and needs no tester action.
- Phase 2 breaks old partners on chat, so it waits for a protocol bump and the lead's go.
- The "data" part stays a name until the first real item exists; this ADR does not invent one.

## Alternatives considered
- **Leave chat and HUD outside Packline:** rejected. Four names for one feature is the current confusion.
- **Move everything onto the wire now:** rejected. It is a break for no player benefit before Bronze 1 is proven on two PCs.
- **Name only "Packline" for netcode:** rejected. Then the umbrella has no name.
