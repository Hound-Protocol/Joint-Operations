# Native loader — historical Bronze implementation

**Status:** Legacy Bronze loader 0.20.0 · Target game build: MGSV PC 1.0.15.4  
**Current product runtime:** the Silver 1 beta runtime is under the DDT source tree. This folder is retained as historical engineering work.

This native C++ dinput8.dll proxy was built for the original Bronze Packline experiment. It contains the earlier session handshake, player snapshot lane, smoothing, JOIN/LEAVE event framing and read-only diagnostics. The work remains useful as protocol history and engineering reference, but it is **not the current Silver gameplay loader**.

Do not update this code expecting the change to appear in the Silver 1-F player package. A Silver player-runtime task belongs under the DDT source tree, after reading the import record and the current [engineering handoff](../../Lexicon/handoff.md).

## Historical Bronze implementation

| Area | Historical implementation | Historical limit |
|---|---|---|
| Build identification | Platform, executable version and SHA-256 checks for the pinned game build | Any unrecognized build must be revalidated |
| Packline movement | PLAYER snapshots and smoothing on Steam Networking Messages, channel 11 | Did not establish the full Silver partner actor |
| Session layer | HELLO, WELCOME, REFUSE, PING and PONG; host-assigned slots and keep-alive | Bronze host-side protocol tests are not Silver gameplay acceptance |
| Event delivery | Numbered events, acknowledgements, resend handling and JOIN/LEAVE roster | Not the full inherited Silver world/game event set |
| Route scan | Read-only TppPlayer2/player-type scan, off by default | Historical research aid |
| Desync | Partner-snapshot hash comparison | Not a complete world-state hash |

## Historical transport

The Bronze Packline path used Steam Networking Messages through the game's Steam API on channel 11. Steam Networking Sockets remained a proposed alternative in that phase. Do not assume the Silver runtime uses this older loader path; inspect the current DDT source and release provenance.

## Safety and evidence

- The loader was designed to activate only in mgsvtpp.exe.
- The old route scan was read-only and disabled by default.
- Never commit game files, extracted assets, memory dumps or generated game-derived resources.
- Never access Konami online services, MGO, FOB or anti-cheat.

## Build and tests

The original build scripts are retained for historical reproduction: native/loader/build.sh, native/linktest/build.sh and native/xinput/build.sh.

These builds do not produce the current Silver player package. CI and host-side tests do not replace live two-PC acceptance. Use [Current status & Priority 1](../../Lexicon/current-status.md) for the active acceptance plan.
