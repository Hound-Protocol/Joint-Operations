# Packline: the networking layer

Author: TrueMan, with Claude (AI agent) · Date: 2026-12-10 · Status: **Draft for review**. The movement lane, the session handshake (HELLO, WELCOME, REFUSE, PING, PONG, host-assigned slots) and the Events lane's delivery layer (numbered events, ACK, resend, JOIN and LEAVE) are implemented in the Bronze loader (0.20.0); the game events themselves (EQUIP, SHOT, HIT and so on), the Sockets path and the live two-PC acceptance test remain incomplete. The 16-player figures below are design estimates, not measured capacity.

Packline is how the players' games in one Joint Operations session talk to each other. This document sets out the intended shape, messages and rules for the Bronze implementation and its later scaling work. It builds on [ADR 0003](decisions/0003-transport.md) (transport), [ADR 0007](decisions/0007-host-authority.md) (host authority), [ADR 0012](decisions/0012-shared-alert.md) (one detection status), [ADR 0018](decisions/0018-steam-networking-sockets.md) (Steam Networking Sockets), the [state inventory](../research/state-inventory.md) and the [netcode summary](../research/networking-playbook-summary.md).

## 1. Shape
- **One host, up to 15 clients.** Slot 1 is the host; clients take slots 2 to 16 (ADR 0007).
- **Star, not mesh:** every client connects to the host only. The host passes on what the others need. 16 players means 15 connections at the host and 1 at each client.
- **The host's game is the truth** for the mission, enemies, detection status, world objects and hits. **Each player owns their own movement and camera**, so moving and aiming feel instant whatever the ping.

## 2. Transport
| Path | Used for | Notes |
|---|---|---|
| Steam Networking Sockets | Normal play | Host listens; clients connect to the host's Steam ID. Relay and NAT traversal by Steam. One poll group at the host (ADR 0018) |
| GameNetworkingSockets over UDP | LAN, tests, non-Steam | Same API shape, behind one transport interface (ADR 0003) |
| Steam Networking Messages | Fallback only | What the probe link uses today (channel 8 quality test, channel 9 position "JO7P") |

## 3. Lanes
One connection carries three lanes. A lane decides how a message is delivered and how much of the bandwidth it may take when the link is busy.

| Lane | Delivery | Share when busy | Carries |
|---|---|---|---|
| **Movement** | Unreliable, no delay | 60% | Player and enemy snapshots: position, facing, stance, animation, aim |
| **Events** | Reliable, in order | 30% | Everything that must arrive once: shots, hits, equipment, alerts, marks, mission flags, joins and leaves |
| **Bulk** | Reliable, low priority | 10% | Late-join snapshot, large lists |

Rule: movement is **never** sent reliably. A lost movement update is replaced by the next one; resending it would only add delay.

## 4. Messages

### Framing
Every message starts with one byte: its **type**. Then its fields, numbers as variable-length integers where they are small. The first message on a connection is **HELLO** with the protocol version; a mismatch ends the connection with a plain reason ("host runs Packline 3, you run 2: update").

### Identity
- **Slot** (1 to 16) names a player in every message. Steam IDs appear only in HELLO and WELCOME, and are masked in logs.
- **Net IDs** (16-bit, given out by the host) name enemies, vehicles and objects. Never a memory address: addresses differ on every PC.
- **Event IDs**: each sender numbers its events; the receiver ignores a number it has already applied.

### Time
The host runs a **session tick** at 30 a second. Clients learn the offset to the host clock from PING/PONG. Every snapshot carries its tick, so a receiver places it in time correctly, however late it arrived.

### Session (built in loader 0.19.0)
- **Who hosts:** the player with the **lower Steam ID** is the host (slot 1); the other is slot 2. This one rule lives in `pk::Session::start` and stands in for a lobby until Silver.
- **Handshake:** the client sends HELLO (protocol, game build state, Steam ID) every 2 s until it gets WELCOME (slot, session tick, host protocol, player count). A repeated HELLO gets the same WELCOME. Everything in the session is sent reliably; the link keeps reliable messages to one partner on one channel in order.
- **Movement never waits:** PLAYER keeps flowing with the slot the rule gives, which is the slot the host assigns.
- **Old partners:** the handshake runs only with a partner on loader 0.19.0 or newer. If no answer comes in 8 s, both sides carry on with the standard slots and try again every 10 s.
- **REFUSE:** a protocol mismatch gets a plain reason (cut at 60 bytes, so it fits the link's 64-byte limit); the refused side sends no movement. A different game build is only logged.
- **Keep-alive:** PING each second from both sides; the PONG carries the sender's clock, so round trip and clock offset are known. No message of any kind for 5 s is "connection trouble", 15 s is a drop. A new connection (first, after a loss, or a restarted partner) starts the session again.

### Events lane (built in loader 0.20.0)
- **EVENT** (type 30): epoch, event ID, kind, payload (up to 54 bytes, so a message is at most 64). **ACK** (type 31): epoch and the highest ID applied. Both ride the link's reliable channel 11.
- **IDs and epoch:** each sender numbers its events 1, 2, 3, ... inside an *epoch*, a number picked at process start. A receiver applies an ID once and ignores repeats. A new epoch means the partner restarted, so the receiver counts from 1 again.
- **ACK and resend:** the receiver acknowledges about once a second; a repeat it ignores also makes the next ACK go out, so the sender stops resending. The sender keeps unacknowledged events (at most 64; the oldest is dropped and counted beyond that) and sends them again after every new connection, and after 5 s without an ACK.
- **Gaps:** if an ID skips ahead the event is still applied; the gap is counted and logged once. Events are never held back.
- **Version gate:** only a partner on loader 0.20.0 or newer gets EVENT and ACK. The protocol number stays 1, so a 0.19 partner is not refused.
- **JOIN and LEAVE** are the first two event kinds (payload: one slot byte). The host sends JOIN when a partner joins and LEAVE when it has been silent for 15 s. Each game keeps a **roster** of the slots present; this is the hook for removing a character in S5. EQUIP, SHOT, HIT and the rest need the second character and come later.

### First message set
| Type | Lane | From → to | Meaning |
|---|---|---|---|
| HELLO | Events | client → host | Protocol and mod version, game build, Steam ID |
| WELCOME | Events | host → client | Slot, session tick, the other players, then the late-join snapshot on Bulk |
| REFUSE | Events | host → client | Reason in plain words (full, wrong version, wrong build) |
| JOIN / LEAVE | Events | host → all | A player came or went |
| PING / PONG | Events | both ways | Once a second: round trip, clock offset, keep-alive |
| PLAYER | Movement | client → host → others | One player's snapshot (below) |
| ENEMIES | Movement | host → clients | Snapshots of the enemies near that client |
| SHOT | Movement | client → host → others | Muzzle, sound and tracer (cosmetic) |
| HIT_CLAIM | Events | client → host | "I hit net ID n with this weapon, here" |
| HIT | Events | host → all | The host's decision: damage, stun, sleep, kill |
| EQUIP | Events | client → host → others | Weapon, item, suppressor, suit, arm |
| STATUS | Events | host → all | Detection status and who has joined it (ADR 0012) |
| CP_PHASE | Events | host → all | One outpost's phase |
| MARK | Events | any → host → all | A marked enemy or object, a map pin |
| FLAG | Events | host → all | A mission or world flag changed |
| SNAPSHOT | Bulk | host → client | Everything a late joiner needs, then deltas from then on |

### The player snapshot
About 24 bytes per player:

| Field | Size | Notes |
|---|---|---|
| Slot, tick | 3 bytes | |
| Position x, y, z | 3 × 3 bytes | Centimetres from the area's origin: about ±80 km per axis |
| Facing | 2 bytes | 1/65536 of a turn |
| Aim yaw and pitch | 3 bytes | |
| Stance, movement mode | 1 byte | stand, crouch, prone; still, walk, run, sprint, climb, ride |
| Animation state | 2 bytes | The game's own state ID, not bones (to be confirmed by the probes) |
| Flags | 1 byte | Weapon raised, in vehicle, hurt, … |
| Velocity (optional) | 3 bytes | Only when it changes a lot; helps carry a late player forward |

Only fields that changed since the last snapshot the receiver confirmed are sent (delta).

## 5. Rates and bandwidth
| Stream | Rate | Size |
|---|---|---|
| Own player → host | 30 a second | ~24 bytes |
| Other players → each client | 20 a second near (under 150 m), 5 far | ~24 bytes each |
| Enemies → each client | 10 to 20 a second near, 2 far, by priority | ~14 bytes each |

Rough worst case at 16 players: a client receives about 15 × 20 × 24 bytes = **7 KB/s** of players plus about 10 KB/s of enemies. The host sends that to 15 clients: about **250 KB/s (2 Mbit/s) upload**. That is fine on most connections, and the reason the host gets a warning if its upload is weak. Interest management (near and far rates) and deltas keep it there; without them it would be several times more.

Packets stay under 1,200 bytes. When more is waiting than fits, a **priority** for each object (higher when it is close to the player and the longer since it was last sent) decides what goes first; what waits gains priority, so nothing starves.

## 6. Making it look smooth
- **Interpolation:** other players are shown about **100 ms in the past**, blended between the two snapshots around that moment. Movement looks smooth even when some updates are lost.
- **Extrapolation:** if snapshots stop, a player is carried forward on their last velocity for up to **250 ms**, then held.
- **Snap:** if the shown position is more than **5 m** off the real one (a teleport, a reload), it jumps instead of sliding.
- **Own player:** never corrected by the host in normal play. The host only checks for impossible speed (anti-nonsense, not anti-cheat) and logs it.

## 7. Fairness rules
- **Hits:** the shooter claims, the host decides (HIT_CLAIM, then HIT). In co-op this is fair: a hit that looked right to the shooter usually counts. The host refuses only claims that cannot be true (target already dead, far out of range).
- **Pick-ups and Fulton:** the first claim the host receives wins.
- **Doors, alarms, mission flags:** host only.

## 8. Connection health
- **Keep-alive:** PING every second. No message for 5 s: the player shows as "connection trouble"; 15 s: they are dropped and their character removed. *Built so far: the states and their log lines; removing the character comes with the second character (S5).*
- **Quality on screen:** ping, loss and jitter per player, as the probe link already measures.
- **Desync check:** once a second each game logs a short hash of what it believes (player positions rounded, CP phases, flags). A report from two PCs shows the first second they disagreed. Built first slice (S7): the check covers the partner snapshot itself (`DESYNC` message, FNV-1a hash of every field, compared against the sender's own log of the last 128 snapshots); world state hashes come with the Events lane.

## 9. Late join and areas
- A joiner gets the **SNAPSHOT** on Bulk, then deltas like everyone else. Nothing else waits for them.
- A player loading a new area does not tear down the others' state; while they load, others see their character held where it was.

- **Recordable stream:** a session's Packline messages, with their ticks, can be written to a file and fed back in later as if they came from the network. This is the base of Spotter's replays ([spotter.md](spotter.md), ADR 0024), so messages carry everything needed to show a player without asking the sender again.

## 10. Testing
- Two games on one PC through the direct path (GNS on localhost).
- Bad networks on purpose: `tc netem` on Linux, clumsy on Windows (100 ms, 200 ms, 5% loss, jitter).
- Soak tests of 30 to 60 minutes, with the desync hash compared afterwards.
- The probe kits keep measuring ping, loss and jitter on real tester connections.
- **Seeded impairment tests (host, F96):** `native/loader/jo_impair.h` is a repeatable model of a bad link (even or burst loss, jitter, reordering, duplicates). `test/impair_test.cpp` runs Packline over it. Findings, labelled OBSERVED on the host model only:
  - The session handshake and rosters complete in 20 of 20 seeds at 10 percent even loss and under burst loss.
  - **The events lane assumes in-order delivery.** On a link that reorders, a late event is counted as a repeat and dropped, yet the sender is told it was acknowledged (5 of 21 events applied in the test). Under loss without reordering, some events are never applied and are not resent either (11 of 20 seeds applied all 10). This does not hurt the real Steam path, because channel 11 events are reliable and ordered there. It matters for any **unreliable** transport (the harness UDP path, or Steam Sockets later). Before such a transport carries events, the lane needs a small reorder window and a resend that follows what was actually applied. Not changed yet: it is a design decision for the lead.

## 11. Open questions
- **Animation:** does sending the game's animation state ID reproduce what others see, or must we send more? (Probe 7 and later)
- **Area origin:** is a position relative to one origin per map, or to streamed blocks? (6-2A and the player update code will tell)
- **Vehicles and horses:** who drives the simulation: the driver or the host? (Draft: the driver, like their own player.)
- **Host upload:** what is the real minimum for 16 players once enemies are measured?
- **Native session code:** can parts of the game's own session and synchronizer code carry some of this later ([exe analysis](../research/exe-analysis.md))?

## 12. Build order
1. **Probe 7:** one stand-in moved to the partner's position (the first write into the game, needs its own green light).
2. **Packline core:** HELLO/WELCOME, PING, PLAYER on the Movement lane, interpolation. Two players see each other walk. *Built: PLAYER and smoothing (loader 0.18.0), HELLO/WELCOME/REFUSE/PING/PONG and slots (0.19.0), numbered and acknowledged events with JOIN/LEAVE (0.20.0). Not built: the Sockets transport, the live two-PC test.*
3. Events lane: delivery layer and JOIN/LEAVE *(built, 0.20.0)*; then the game events EQUIP, SHOT, HIT_CLAIM/HIT.
4. Enemies, STATUS and CP phases (host-owned AI).
5. Late join, marks, mission flags; then scaling to 16 with interest management.
