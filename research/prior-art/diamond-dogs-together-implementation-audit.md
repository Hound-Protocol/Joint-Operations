# Diamond Dogs Together: native second-player implementation audit

Author: TrueMan, with ChatGPT (AI agent) · Date: 2026-12-10 · Target game: MGSV: The Phantom Pain PC 1.0.15.4 · Status: Source audit complete; JO implementation remains gated

## Question

What does Diamond Dogs Together (DDT) actually do to create, drive and synchronise a second visible player in MGSV, which parts are useful as architectural evidence for Joint Operations, and what must not be mistaken for proof of four- or sixteen-player support?

## Short answer

DDT demonstrates a practical two-player co-op architecture for MGSV 1.0.15.4. Each participant runs a separate game process. In each process, the other participant is represented by a native Player2 partner body (instance 1). DDT feeds the remote participant's input into the game's Player2 update path so the game's own movement, action and weapon systems animate the partner.

The important lesson is not simply to create a second object. The difficult part is safely routing remote input through the correct Player2 update without contaminating Snake's local input or racing the game's worker jobs.

DDT's source also contains experimental four-slot/session and allocation work. Its own documentation distinguishes those experiments from verified four-player gameplay. They do not establish that four, eight or sixteen independently playable actors work in TPP.

This audit is prior-art research. It is not a JO implementation recipe to copy. Under [ADR 0025](../../Lexicon/decisions/0025-ddt-style-local-build.md) and [HP-POL-003](../../Lexicon/guides/HP-POL-003-clean-room-and-ip.md), JO must build its own code and local resource-generation path from our own findings. DDT's Dynamite-derived material is not a reusable JO dependency.

## 1. Scope and provenance

Reviewed material:

- The DDT source archive supplied for this investigation; its README identifies the project as version 0.15.4.
- The public DDT repository and its source-level design notes.
- Native implementation areas including `partner_player.cpp`, `partner_input_hook.cpp`, `partner_defer.cpp`, `partner_local_detour.cpp`, `partner_native.cpp`, `partner_driver.cpp`, transport/session code and the Lua bootstrap/join scripts.
- DDT's runtime package, player-session, client-join, Link protocol, world-sync and third-party notice documents.

The supplied source archive's exact Git commit SHA was not preserved in the JO evidence manifest. Treat this as an audit of the supplied 0.15.4-era source snapshot, not as a claim that every current upstream file is byte-identical to that archive. Public source links are provided below so a future audit can pin a commit and compare changes.

No DDT code is copied into JO by this document. The findings below describe behavior and architecture in our own words.

## 2. Runtime model: one game process per participant

DDT does not put two local cameras and two locally controlled human players into one game process.

- Each participant runs their own MGSV installation and simulation.
- The host plays Snake.
- The guest selects a partner character, such as Quiet, Ocelot, a Diamond Dogs soldier or a custom character.
- Each process renders its own local player normally and renders the other participant as a partner body.
- The partner body is a native Player2 instance, conventionally instance index 1.
- The two processes exchange player input/state and selected world events over DDT's own transport.

This is a networked two-copy model, not split-screen. The camera on each PC belongs to that PC's local player. The remote body is rendered in the local world; it does not receive a second independently controlled local camera.

## 3. Resource preparation and Player2 declaration

DDT prepares a runtime package locally from the participant's own installed game files and its own package definitions. The generated runtime data is not a prebuilt Konami asset bundle distributed by the project.

The key resource family is the game's two-player Player2 GameObject configuration, together with the Player2 controller, parts and motion resources required by the partner actor.

Important distinctions:

1. A two-player FOX2/package variant exists in retail TPP. JO independently found the corresponding retail single-player and two-player resource packages; see [Native Player2 architecture](../native-player2-architecture.md).
2. A package being named `four_players` or `four_player` does not prove that four actors are created.
3. DDT's own four-player allocation notes describe staged edits to GameObject counts, controller part arrays and related resource budgets. The initial standalone allocation stage was not installed; later runtime bundle work was mounted and selected in a test scene, but the documentation still says that four playable actors were not demonstrated.
4. Resource compilation, package mounting, controller selection and scene loading are separate milestones from creating and controlling four live actors.

Therefore the safe conclusion is: DDT has a working two-player partner path and experimental multi-slot allocation work. Four-player runtime capacity remains unproven by those allocation documents.

## 4. How the partner body is driven

DDT's native puppet design uses the game's own Player2 actor update rather than treating the partner as a transform-only ghost.

At a high level:

1. DDT receives a remote input sample from the network.
2. It validates that the target is the partner Player2 instance, not the local Snake instance.
3. It waits for a safe point in the Player2 update schedule.
4. It temporarily presents the remote input through the Player2-associated pad/input path.
5. The game's own Player2 update processes that input through locomotion, action and weapon systems.
6. The original/local input state is restored after the controlled update window.

This is why the partner can use native movement and action behavior: running, crouching, crawling, aiming, reloading, throwing and other supported actions are processed by the game's own systems.

It is materially different from writing the partner's position every frame. Transform reconciliation may still be used for correction, facing or fallback behavior, but the native puppet path is designed to let the game simulate the actor's movement and actions.

## 5. Input isolation and update scheduling

The most technically important part of the DDT audit is the protection against input cross-contamination.

The native implementation is split across several cooperating areas:

- `partner_input_hook.cpp` manages bounded windows in which remote pad state is made available to the partner update, then restores the affected local state.
- `partner_defer.cpp` defers the partner's relevant Player2 job so it can be executed in a controlled location after the appropriate worker batch has joined.
- `partner_local_detour.cpp` handles a local/remote branch in the Player2 action update so the injected input is actually sampled by the partner path.
- `partner_native.cpp` coordinates native-puppet activation, fallback and shutdown conditions.
- `partner_driver.cpp` and related code connect the session's remote input/state to the native partner driver.

The code uses explicit guards around instance identity, job ownership, thread and update-window state. It avoids opening an input window while conflicting worker batches are in flight. If the required preconditions fail, the native path falls back or refuses to run rather than blindly injecting input.

DDT's current native-puppet path includes implementation checks for exactly two player instances, local player index 0 and partner index 1. Those are DDT's own driver assumptions and safety restrictions. They are not proof that the TPP engine has a hard maximum of two Player2 instances.

The important architectural lesson for JO is that input injection is not just a pad write. It requires verified ownership, a safe update point, thread/job coordination, narrowly scoped state substitution and guaranteed restoration.

## 6. Network and world-synchronisation model

DDT uses its own Link protocol and transport rather than relying on the game's normal FOB session as its complete co-op system.

The reviewed design separates:

- Session admission and peer identity.
- Remote player input and partner state.
- World events such as kills, Fultons, alerts, time and weather.
- Selected enemy/vehicle state that needs to be reflected on the other PC.

Each PC continues to run its own game simulation. In particular, enemy AI is not one single authoritative simulation shared continuously between machines. DDT synchronises selected outcomes and state so the two worlds remain close enough for co-op. Its own known-limits notes describe divergence in guard behavior, patrol vehicles, reinforcements and situations where one PC has not loaded an actor.

The Link protocol documentation describes Steam Networking Messages for its online path and a separate UDP option for LAN/VPN testing. This is DDT's transport architecture, not a requirement for JO. JO's accepted Bronze design is Packline under [ADR 0027](../../Lexicon/decisions/0027-bronze-scope-and-native-build.md).

Do not conflate DDT's older/native session experiments with the current offline-v1 Link transport. The source contains more than one generation of session and transport work.

## 7. Four-player framework versus four playable actors

DDT contains a generic multi-slot session/router framework with host and guest slots, peer binding, generations, lobby phases, validation and input/session bookkeeping. It also documents experimental four-player allocation assets.

These are separate layers:

| Layer | What the source establishes | What it does not establish |
|---|---|---|
| Generic session/router | Multi-slot participant bookkeeping and protocol structures | Four live TPP Player2 actors |
| Four-player allocation assets | Experimental GameObject/controller/resource edits and package validation | Stable four-player gameplay |
| Native Player2 puppet | A guarded two-instance partner driver | A general N-player actor driver |
| Network/world sync | Two-copy co-op with selected event/state sharing | Full deterministic shared simulation |

DDT's native puppet path is explicitly constrained around instance 0 and instance 1. The generic four-slot framework must not be used as evidence that the game currently runs four independent Player2 bodies.

The same applies to sixteen players: no DDT result reviewed here proves TPP can allocate, control, render and synchronise sixteen live Player2 actors.

## 8. Practical limitations observed by DDT

DDT's README and status notes describe substantial compatibility limits:

- Story missions, the hospital prologue, side operations and cutscenes are not generally supported as co-op.
- Each PC runs its own guard AI; selected enemy outcomes and positions are synchronised, but guard perception and animation can differ.
- Patrol vehicles and some world actors may diverge between PCs.
- Actors that are unloaded or outside the local simulation range may reject or delay position updates.
- Character, vehicle, horse, carry, revive and transition behavior each require dedicated handling and testing.

These limitations are useful evidence: getting a partner body to appear is only the first milestone. Reliable co-op requires a much larger set of ownership, event, AI, world-state and transition rules.

## 9. Provenance and licensing boundary

DDT's `THIRD_PARTY_NOTICES.md` records adaptations from Dynamite and other upstream components. The reviewed Dynamite revision is `c90f252f8200765f66c005d6bf4357fda0c0d98e`; its licence includes GPLv3 with the Commons Clause condition. DDT also identifies other third-party dependencies and their licences.

JO's [ADR 0025](../../Lexicon/decisions/0025-ddt-style-local-build.md) explicitly rejects reuse of Dynamite-derived controller packages and code. DDT source is prior art for understanding architecture only. Do not copy, port, transplant or mechanically translate its implementation into JO. Any future third-party dependency requires its own licence and provenance review under HP-POL-003.

## 10. What this means for Joint Operations

DDT makes the native Player2 route a credible primary route for a two-player JO prototype. It does not remove the need to prove the route on our own pinned retail executable and own runtime configuration.

The current JO decisions and work order govern implementation:

1. **Bronze is two players in open free roam.** More players are Silver work; do not make a four- or sixteen-player claim from this audit.
2. **Bronze is native.** No Lua activation layer is to be introduced for Bronze. See [ADR 0027](../../Lexicon/decisions/0027-bronze-scope-and-native-build.md).
3. **Game-derived runtime data is built locally** from each player's own installation. Nothing derived from game files is committed or distributed. See [ADR 0025](../../Lexicon/decisions/0025-ddt-style-local-build.md).
4. **S5a is the next Player2 route-check step only after its gate is met.** The read-only route scan is already merged, but the Bronze work order records it as not yet run. Its gate is S4 plus the lead's go. S4 is not complete: HELLO/WELCOME on the wire, host-assigned slots, the Events lane, Sockets for scale and the live two-PC test remain open. Do not treat the scan as immediately unblocked.
5. **After S5a runs and its report is reviewed, the lead must approve S5 before any game write.** The primary route is native `TppPlayer2`; reserve soldiers are Plan B, not an assumed vanilla pool. See [Bronze work order](../../Lexicon/work-orders/bronze-1a.md) and [reserve-soldier pool](../reserve-soldier-pool.md).
6. **Input ownership is a separate gate.** JO must resolve the process-wide `SetLocalPlayerId` concern and prove the Player2 pad interface is separately owned before attempting independent control.
7. **Networking comes after actor proof.** Packline can transport player state, but it cannot create a native actor or make the Player2 input path safe by itself.

### Current Bronze gates

| Gate | Recorded state | Consequence |
|---|---|---|
| S4 — Packline core | First movement-lane slice merged; HELLO/WELCOME, host slots, Events lane, Sockets and live two-PC test remain open | S4 is not yet complete |
| S5a — route scan | Read-only loader routine merged in PR #174; not yet run | Wait for S4 gate and lead approval, then run and review the report |
| S5 — second character | Route check approved in principle; no spawn write performed | Requires reviewed S5a report and explicit lead go before the first write |

### JO implementation sequence

| Order | Work | Pass condition |
|---|---|---|
| 0 | Complete the S4 gate and obtain the lead's go for S5a | S4 acceptance evidence and explicit approval recorded |
| 1 | Run S5a read-only route scan on the pinned 1.0.15.4 build | A reviewed report identifies live player-type objects and mission declarations |
| 2 | Trace the Player2 resource/creation path on our own executable | Runtime loader, instance allocation and activation path are mapped |
| 3 | Obtain the S5 lead approval before any write | Explicit approval recorded |
| 4 | Attempt one controlled Player2 instance 1 activation | Second actor is valid, rendered and stable; Snake remains intact |
| 5 | Trace identity and input ownership | No local identity or pad cross-contamination |
| 6 | Prove independent movement/actions | Each actor responds only to its assigned source |
| 7 | Integrate the proven actor path with Packline | Two machines see the partner move reliably |

This sequence follows the existing Bronze work order's gates. It does not authorise skipping the route scan or writing to the game before approval.

## 11. Evidence assessment

| Claim | Status |
|---|---|
| DDT has a working two-player co-op release for TPP 1.0.15.4 | CONFIRMED from its README/release documentation |
| DDT represents the remote participant with native Player2 instance 1 | CONFIRMED in its native-puppet design/source documentation |
| DDT feeds remote input through the game's Player2 update path | CONFIRMED in its native-puppet implementation documentation |
| DDT uses job deferral and guarded input windows to isolate the partner update | CONFIRMED in reviewed native source/design notes |
| DDT's native puppet driver is a general N-player implementation | FALSE; the reviewed path has explicit two-instance assumptions |
| DDT's generic four-slot framework proves four playable actors | FALSE |
| DDT's experimental allocation package proves four playable actors | FALSE; its own docs keep runtime actor proof open |
| DDT proves TPP supports sixteen Player2 actors | NOT ESTABLISHED |
| JO can use DDT code under its current rules | NO; ADR 0025 and HP-POL-003 prohibit this reuse path |
| JO can now skip S5a and directly spawn Player2 | NO; the Bronze work order gate still applies |

## Sources

### DDT primary sources

- [DDT repository](https://github.com/TrollTaylor/diamond-dogs-together)
- [DDT README](https://github.com/TrollTaylor/diamond-dogs-together/blob/main/README.md)
- [Native puppet design and implementation notes](https://github.com/TrollTaylor/diamond-dogs-together/blob/main/Lexicon/native-puppet.md)
- [Player runtime bundle](https://github.com/TrollTaylor/diamond-dogs-together/blob/main/Lexicon/player-runtime-bundle.md)
- [Experimental four-player allocation assets](https://github.com/TrollTaylor/diamond-dogs-together/blob/main/Lexicon/four-player-allocation-assets.md)
- [Player package selection](https://github.com/TrollTaylor/diamond-dogs-together/blob/main/Lexicon/player-package-selection.md)
- [Player session initialization](https://github.com/TrollTaylor/diamond-dogs-together/blob/main/Lexicon/player-session-initialization.md)
- [Client join flow](https://github.com/TrollTaylor/diamond-dogs-together/blob/main/Lexicon/client-join.md)
- [Link protocol](https://github.com/TrollTaylor/diamond-dogs-together/blob/main/Lexicon/link-protocol.md)
- [World-sync protocol](https://github.com/TrollTaylor/diamond-dogs-together/blob/main/Lexicon/world-sync-protocol.md)
- [Third-party notices and licences](https://github.com/TrollTaylor/diamond-dogs-together/blob/main/THIRD_PARTY_NOTICES.md)

### Joint Operations decisions and evidence

- [ADR 0025 — local game-derived build](../../Lexicon/decisions/0025-ddt-style-local-build.md)
- [ADR 0027 — Bronze scope and native build](../../Lexicon/decisions/0027-bronze-scope-and-native-build.md)
- [Bronze work order](../../Lexicon/work-orders/bronze-1a.md)
- [Native Player2 architecture](../native-player2-architecture.md)
- [Player2 input and identity](../player2-input-and-identity.md)
- [Reserve-soldier pool](../reserve-soldier-pool.md)
