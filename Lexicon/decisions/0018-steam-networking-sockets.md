# 0018: Steam Networking Sockets for the Steam path
Status: Proposed · Date: 2026-10-23 · Deciders: technical lead (seat opens with the playable prototype; the project lead decides until then) · Refines: [ADR 0003](0003-transport.md)

## Context
ADR 0003 chose Steam's networking for the Steam path, but left open whether to use `ISteamNetworkingMessages` or `ISteamNetworkingSockets`. Joint Operations has one authoritative host and up to 15 clients ([ADR 0007](0007-host-authority.md)), joins and leaves mid-mission ([ADR 0008](0008-browser-launch.md)), and runs inside the game's process, whose 2015 Steam layer makes callbacks the main risk ([steam-interfaces.md](../../research/steam-interfaces.md)). The comparison is in [steam-networking-api.md](../../research/steam-networking-api.md).

**Name (2026-12-05):** the networking layer described here is called **Packline**.

## Decision (proposed)
- Use **`ISteamNetworkingSockets`** for the Steam path: the host opens a P2P listen socket, clients connect to the host's Steam ID, the host reads all clients through one poll group.
- Receive connection status through the **callback function pointer in the connection configuration**, not through the game's callback dispatcher.
- Use **lanes** for reliable events, unreliable state, and bulk transfers such as the late-join snapshot.
- Use the same API shape for the direct path through open-source GameNetworkingSockets, behind the one transport interface of ADR 0003.
- Keep **`ISteamNetworkingMessages`** as a fallback only.

## Consequences
- Each player has a clear connected and closed state, which the join and leave flow and the session browser use directly.
- More code than Messages for connection handling, but code we need anyway for host authority.
- Becomes Accepted only after the spike (C09) and the in-game rig test (C20) pass the checks listed in the research note. If either fails, revisit this record.

## Update (2026-12-08): what the game tests already show
- The Steam Messages path is proven inside the game. [Test run 11](../../research/test-runs/2026-12-04-windows-proton-link-2.md): two games linked through Steam's relays, three tests in a row (Proton and Windows). [Test run 24](../../research/test-runs/2026-12-06-same-field-8.md): position, pin and ping arrived on the partner's screen, and the partner marker follows their position.
- So the first Packline build carries its movement lane (PLAYER, 30 a second) on the **same Messages link, channel 11**. It is sent only to a partner whose loader is newer than 0.17.1. This is the path that already works; nothing new has to be proven for two players.
- The Sockets path in this record stays the plan for 16 players (poll group, lanes, host as the single server). It is not started. Status stays Proposed until the lead decides.
