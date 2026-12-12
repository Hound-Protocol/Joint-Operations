# Native loader

Status: **Loader 0.20.0** · Target: MGSV PC build 1.0.15.4 · Current milestone: Bronze 1 (ALPHA)

The JO loader is a native C++ dinput8.dll proxy. It loads with The Phantom Pain process and remains dormant in other executables that share the game folder, including Metal Gear Online. In any process other than mgsvtpp.exe, it forwards the system DirectInput interface without starting Joint Operations features (HP-POL-003).

## Current Bronze implementation

| Area | Implemented | Not yet proven / incomplete |
|---|---|---|
| Build identification | Logs platform, game executable version and SHA-256; checks the pinned game build | Any unrecognized game build must be treated as unsupported until revalidated |
| Packline movement | PLAYER snapshots and smoothing on the current Steam Networking Messages link, channel 11 | Live two-PC movement through a native Player2 actor |
| Session layer | HELLO, WELCOME, REFUSE, PING and PONG; host-assigned slots, keep-alive and reconnect handshake | Live two-PC acceptance and reconnect behaviour in the game |
| Events delivery | Numbered events, epochs, acknowledgements, resend handling, JOIN and LEAVE roster | Actual game events such as equipment, shots, hits, detection and world-state changes |
| Route scan | Read-only TppPlayer2/player-type scan, off by default | Lead-PC output and review; no second live Player2 has been demonstrated |
| Desync | Partner-snapshot hash comparison, first mismatch and periodic counters | Complete world-state/event hashing |
| HUD | Existing loader diagnostics and status elements | Bronze HUD pass against the approved reference |

The host-side Packline tests validate protocol components in isolation. They do not replace the two-PC acceptance test.

## Transport

The current working game link uses Steam Networking Messages through the game's Steam API on channel 11. Steam Networking Sockets is still proposed for the long-term host/client transport; it is not implemented in the current loader. Open-source GameNetworkingSockets over UDP is a future direct/test path, not the current live path.

See [Packline](../../Lexicon/packline.md), [ADR 0003](../../Lexicon/decisions/0003-transport.md) and [ADR 0018](../../Lexicon/decisions/0018-steam-networking-sockets.md).

## Runtime safety and data

- The loader must only activate in mgsvtpp.exe.
- The route scan is read-only and disabled by default. It records counts, field names and executable offsets only; it must not write to game memory.
- Steam IDs are masked in logs. Do not write IP addresses, home folders or user names into public reports.
- Never commit game files, extracted assets, memory dumps or generated game-derived resources.
- Never access Konami online services, MGO, FOB or anti-cheat.

## Build and tests

From the repository root:

```bash
native/loader/build.sh
native/linktest/build.sh
native/xinput/build.sh
```

The native loader tests live in native/loader/test. Run the relevant host test scripts before submitting changes. CI's repository checks do not replace a real game test.

## Current gates

The active engineering plan is the [Bronze work order](../../Lexicon/work-orders/bronze-1a.md). The next critical proof is the read-only route scan on the lead's PC, followed by an explicit review and approval before any first game-memory write. Native Player2 creation, actor lifecycle, isolated input, live two-PC play, world-state synchronization and the 60-minute soak remain incomplete.

Historical Probe implementation details are preserved in git history, the changelog and [research/test-runs](../../research/test-runs/); they are not the current loader specification.
