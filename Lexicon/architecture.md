# Architecture

Status: Draft design target; not an implemented or capacity-tested architecture · Updated: 2026-12-10

## 1. Overview
Joint Operations is a multiplayer mod in development ([ADR 0001](decisions/0001-multiplayer-scope.md)). The long-term design target is up to 16 players, but this capacity has not been demonstrated in JO or established for ordinary TPP free roam. The current Bronze 1 (ALPHA) milestone targets two players in open free roam. The host-authoritative model below is a design, not a playable feature ([ADR 0007](decisions/0007-host-authority.md)).

## 2. Current Bronze direction
Bronze 1 is a native C++ implementation using Packline, with no JO Lua layer (ADR 0027). It targets two players in open free roam. This is the accepted Bronze direction, not proof that the engine can create and control a second character.

- **Current working transport:** Steam Networking Messages inside the game process, on channel 11 for Packline. Earlier two-PC link tests demonstrated the Messages link; the newer Packline movement, session and event layers have host-side tests.
- **Not implemented or accepted for live play:** Steam Networking Sockets, the full native Player2 creation/input path, the complete game-event set, and the live two-PC Bronze acceptance test.
- **Longer-term question:** the engine-native session route versus a wider host-authoritative replication layer remains a question for scale (ADR 0002, R12). It does not replace the accepted Bronze 1 implementation direction.

## 3. Components
| # | Component | Language | Current status |
|---|---|---|---|
| 1 | Workbench / installer | Rust | JO_Workbench 0.29.0 installs and updates the loader, launches the game, runs the connection test and collects reports. |
| 2 | Loader and hooks | C++ | Native dinput8.dll proxy, loader 0.20.0; version/build checks and guarded game observation. Bronze runtime lives here. |
| 3 | Player2 adapter | C++ | Not proven. Native Player2 creation, lifecycle and isolated remote input are the main Bronze runtime gates (JO-POC-01). |
| 4 | Packline | C++ | Movement, session handshake, keep-alive and Events delivery/JOIN/LEAVE have host-tested implementations. Current live path is Steam Networking Messages channel 11. |
| 5 | Transport alternatives | C++ | Steam Networking Sockets is proposed for normal play; open-source GNS over UDP is a future direct/test path. Neither is the current Bronze live path. |
| 6 | Lua | Lua | No JO Lua layer in Bronze (ADR 0027). Reconsider only for a later mission-script requirement. |
| 7 | Matchmaking / registry | Web / service | Not implemented. Website Sessions page is a mock-up; server registry and jointops:// join remain proposals under ADRs 0008 and 0029. |
| 8 | Website | Web | Static GitHub Pages site, separate repository. It does not currently host a live session service. |

## 4. Session model
- Slot 1 is the host, who runs the session: helicopter seat, Aerial Command Center, briefings, radio calls, cutscenes and Mother Base command all belong to the host. Slots 2 to 16 are clients, each playing a staff member from the host's Mother Base roster.
- Each player owns their own movement and camera. The host owns AI, mission state, world objects, time and weather.
- **One shared detection status** ([ADR 0012](decisions/0012-shared-alert.md)): the session is Hidden, Searching or Detected. Players who are spotted join the status and are hunted; everyone else stays hidden until they are spotted too.
- Late joiners receive a full snapshot, then updates.
- If the host leaves, the session ends in Bronze 1. Host migration is a later-phase feature.
- Joint Operations uses its own save files, separate from the player's normal saves.

## 5. Sync priorities
In order: player avatars; AI ownership and targeting; combat and damage; markers and HUD; world objects; mission and story flags; vehicles and buddies; support functions (helicopter, supply drops); cutscenes. The full list with owners, priorities and costs is the [state inventory](../research/state-inventory.md) (R4, draft).

Netcode principles are summarized in [the playbook summary](../research/networking-playbook-summary.md): unreliable movement and reliable events, stable IDs, quantization and delta compression, interest management at 16 players, keep-alives.

## 6. Open questions and gates
1. **Second character:** can the retail free-roam runtime create, keep alive and independently control a native Player2 actor? This blocks Bronze 1.
2. **Steam transport:** Steam Networking Messages is proven for the existing link. Can Sockets be reached and used reliably through the game's older Steam API? (R13 / ADR 0018; proposed, not yet validated.)
3. **Player2 input isolation:** can the native Player2 input/update path be driven without affecting local Snake? (JO-POC-01).
4. **Runtime synchronization:** which player and world events must be sent beyond the current movement and JOIN/LEAVE slices?
5. **Release legal gate:** what is the written position for use of App ID 287700? (R10; release blocker.)
6. **Scale:** what CPU, memory and bandwidth budgets hold at 4, 8 and 16 players? Deferred until Bronze is accepted (R9).
7. **Joining / matchmaking:** can launch links reach the game without depending on Konami online services? (R14 / ADR 0008; later phase.)

## 7. Testing
See [development process](development-process.md), the [Bronze work order](work-orders/bronze-1a.md), and [JO-POC-01 test protocol](engineering/JO-POC-01/TEST_PROTOCOL.md). Host-side tests cover protocol components; live two-PC tests on Windows and Proton, bad-network profiles and the 60-minute soak remain outstanding.


## 8. Player2 resource and engine proof gates

The two retail Player2 GameObject FOX2 variants are distinct. JO-INV-12 now has FoxKit property confirmation that `totalCount` and `realizedCount` each change from 1 to 2 in two separately supplied file pairs. The pairs differ in size (2,128 versus 2,224 bytes) and bookkeeping changes, so their hashes and byte diffs must not be mixed. This confirms configuration fields, not runtime semantics, free-roam package selection or a second live actor. See [JO-INV-12](../research/fox2-player2-structural-investigation.md) and its [count-evidence addendum](../research/fox2-player2-count-evidence-addendum.md).

The Player2 input trace obtains a `TppPlayerPad` interface through Quark, but interface ownership and physical device selection remain unknown. See [JO-INV-13](../research/quark-player2-ownership.md).

Bronze gates therefore require:
1. Property-level FOX2 decode and runtime package-consumer trace.
2. Verified 1.0.15.4 native creation and lifecycle path.
3. Local Player2 activation and repeatability.
4. Quark/TppPlayerPad ownership and local identity proof.
5. Synthetic input isolation before any network-fed input.

The public wiki's level-data and FOB networking descriptions are reference leads, not proof that those paths are available unchanged in open free roam. Wiki addresses and example Quark offsets must not be copied into our pinned executable.

## 9. References
- [Research index](../research/README.md)
- [Decision records](decisions/README.md)
