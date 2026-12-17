# Priority 3 — offline test coverage audit

**Status:** Initial coverage audit complete · targeted reliability coverage and automatic fast CI merged to main (PR #351)  
**Audit baseline:** `main` at `2a718a1cbccb8953ca9859e250ce9a78379082d3` (16 December 2026)  
**Scope:** DDT/Silver native and launcher tests under `ddt/`, test harnesses, CMake registration and GitHub Actions.  
**Method:** Static source, test, build and workflow review. This is not a claim that the native suite was executed during the audit. The PR's automatic Windows workflow is intended to provide that execution evidence.

## Executive assessment

Priority 3 is not a greenfield test programme. The repository already contains extensive offline coverage for protocol framing, authenticated link sessions, reliable event ordering, Steam transport behaviour through fake interfaces, world-sync codecs, launcher setup, package/archive handling and update state.

The main weakness is the boundary between those existing tests:

1. The standalone partner simulator is the older Bronze Packline UDP harness. It is not evidence for the current Silver DDT link/Steam runtime.
2. The pure Silver link-protocol tests already stress reliable delivery over a seeded lossy, duplicating and reordering pipe; the remaining gap is carrying that stress through the fake Steam transport boundary.
3. The fake Steam end-to-end test already has a packet-loss facility, but the current scenario configures latency, reordering and duplication only.
4. DDT fast CTest now runs automatically for relevant pull requests and main pushes. The ordinary `Checks` workflow remains a separate repository metadata/docs validation lane.

The audit branch added a focused loss-recovery assertion to the existing fake-Steam end-to-end test, automatic fast DDT CTest for relevant PRs and main pushes, and configure-time regeneration of Windows launcher icon resources from the current JO mark. These changes do not alter gameplay/runtime behaviour or the public release.

## Existing coverage map

| Area | Existing tests / evidence | What they establish offline | Remaining boundary |
|---|---|---|---|
| Join and session lifecycle | `link_session_tests.cpp`, `steam_transport_tests.cpp` | Handshake, authentication, replay rejection, busy/refusal, peer close, timeout, reconnect, restart and takeover handling | Fake Steam interfaces are not Valve's live service or a real relay session |
| Reliable events | `link_protocol_tests.cpp`, `peer_router_tests.cpp`, `world_wire_tests.cpp` | 10,000 reliable messages through a seeded lossy/duplicating/reordering pipe, exactly-once ordered drain and retransmit-budget bounds; per-peer event buffering, replay rejection, wrap, bounded queues and disconnect cleanup; world operation codecs and ACK/control flows | Pure protocol stress does not exercise the fake Steam transport or prove every live gameplay event is emitted/consumed correctly by MGSV |
| Typed protocol | `typed_payload_tests.cpp`, `input_receiver_tests.cpp`, `link_protocol_tests.cpp` | Golden wire formats, malformed/truncated data, invalid fields, stale identities/generations, replay and admission/rollback rules | The typed input/pose codec does not implement `event` or `loaded` payloads; documented boundary |
| Steam transport | `steam_transport_tests.cpp` | ABI/gates/callbacks, fake Messages/Sockets interfaces, ownership/release, fault handling, two link sessions end-to-end | No Steam call is made; real Steam Networking Messages/SDR remains a two-PC acceptance test |
| Transport impairment | `link_protocol_tests.cpp`, `link_udp_tests.cpp`, fake `FakeNet` in `steam_transport_tests.cpp` | Seeded 20% loss/5% duplication/10% reorder for reliable protocol stress; UDP impairment primitives; Silver link over UDP; fake Steam latency/reorder/duplication and broken-session restart | Protocol loss stress is pure/simulated; fake Steam loss was available but not enabled in its end-to-end reliable transfer |
| Package and archive | `friend_package_tests.ps1`, `ddt_archive_tests.cpp`, `ddt_core_tests.cpp` | Package layout/manifest, install fixtures, archive parsing, CRC/size/path validation, failure/rollback paths and launcher core fixtures | Does not prove a release artifact is installable on every supported Windows setup |
| Update and launcher | `launcher_ui_tests.cpp`, `ddt_core_tests.cpp` | Update-state gating, command-line validation, launcher model and fake-environment behaviours | A real network update and real player installation remain outside offline fixtures |
| Legacy partner simulator | `tools/harness/partner-simulator` | Older Packline UDP handshake, slots, ping/pong, movement, join/leave and timeout under simulated impairment | Bronze path only; do not cite it as current Silver coverage |

## Findings

### P3-01 — The standalone partner simulator is not a Silver runtime test

**Severity: High · Confirmed by its source and README**

`tools/harness/partner-simulator/README.md` explicitly says it runs `native/loader/jo_packline.h` over UDP. Its PASS criteria cover that older Packline path and the README explicitly excludes Steam Networking Messages and the game.

**Action:** retain it as a historical/legacy harness, but do not use its PASS result as evidence for Silver. Silver coverage must come from the DDT tests and must identify whether it exercises pure protocol code, a simulated transport, fake Steam interfaces or a real Steam session.

### P3-02 — Session lifecycle and router sequencing are already well covered

**Severity: Informational · Existing coverage**

- `link_session_tests.cpp` covers handshake, CONFIRM replay, keepalive loss, endpoint rebinding, replayed HELLO, wrong code, stale rejects, busy/takeover, reconnect, peer close, malformed traffic, rate limits and sequence exhaustion.
- `peer_router_tests.cpp` covers independent latest-state and reliable-event cursors, duplicate/conflicting events, out-of-order buffering, wrap, gap limits, bounded queues and disconnect/rebind cleanup.
- `steam_transport_tests.cpp` exercises host acceptance, restart after a broken fake Steam session, stranger/busy refusal and release accounting.

Do not rewrite these suites. Extend them only when a specific uncovered invariant is identified.

### P3-03 — Reliable loss recovery needed coverage across the fake Steam boundary

**Severity: Medium · Confirmed integration-test configuration gap; protocol unit stress already exists**

`link_protocol_tests.cpp` already runs 10,000 reliable messages through a seeded pipe with 20% loss, 5% duplication and 10% reordering. It requires exactly-once in-order delivery and checks the retransmission budget. This is strong coverage of the reliable sender/receiver logic in isolation.

The remaining gap is the transport integration boundary: fake Steam `FakeNet` also implements `loss_permille`, but `TestEndToEnd` configured only latency, reordering and duplication. Its 64-message reliable transfer therefore did not exercise packet loss while using the fake Steam interfaces.

The UDP `Impairments` case separately checks the impairment queue's loss distribution, while `PartnerNetV2` exercises reliable channel transfer over a clean local UDP pair. Those are useful, but they do not combine loss with the fake Steam transport path.

**Change on this branch:** enable 10% deterministic-seed loss for the 64-message reliable transfer in `TestEndToEnd`, count packets dropped by the fake, require the full reliable sequence to arrive without a bad-message count, and then disable loss before the remaining assertions. The loss setting is changed under the fake network's lock.

**Acceptance:** Windows `steam_transport_tests` passes with the packet-loss scenario enabled. This establishes fake-Steam transport recovery only; it is not evidence of live Steam relay reliability.

### P3-04 — Protocol validation is broad; keep payload scope explicit

**Severity: Informational · Existing coverage and documented limit**

The typed codec, input receiver, router and world wire tests cover substantial malformed-input and state-admission behaviour. The typed-payload document explicitly records that the codec implements input and pose-roster payloads, not event/loaded payloads, and that it does not prove transport authentication or engine behaviour.

**Action:** preserve that separation. Add tests at the layer that owns the invariant; do not treat a codec pass as a world-state or engine acceptance result.

### P3-05 — Package and updater tests exist, but real installation remains external

**Severity: Medium · Existing coverage**

The archive suite checks ZIP/QAR/FPK parsing, CRCs, size limits, corruption and path traversal. The package and core suites use fixtures/fake environments for package staging, installation, rollback, launcher setup and update state. The UI suite checks update gating and state presentation.

**Action:** do not duplicate these tests. When extending this area, target concrete uncovered cases in the package manifest/hash verification, interrupted update/recovery and version compatibility. A real user installation and live update feed remain acceptance tests, not offline test claims.

### P3-06 — DDT tests were not part of automatic PR CI

**Severity: Resolved · Automatic workflow verified in repository configuration**

The original finding is closed by the merged `.github/workflows/ddt-tests.yml`. It now builds DDT and runs the fast CTest label on pull requests touching `ddt/**` or the workflow itself, and on main pushes with those paths. The full suite remains manually selectable through `workflow_dispatch`; slow/integration tests are not silently promoted into the fast lane.

**Follow-up:** keep the automatic fast-suite result visible alongside the ordinary Checks result. The main-branch incident monitor must evaluate both workflows for the same commit, rather than treating a green Checks run as proof that DDT passed.

## Verification contract

Every result must be labelled by the layer it actually exercises:

- **Unit:** isolated codec, state machine, policy or launcher component.
- **Simulated integration:** multiple JO components using in-memory, UDP or fake Steam transport.
- **Two-PC acceptance:** two real PCs through the actual Steam Networking Messages/relay path.
- **In-game acceptance:** MGSV engine, actors, AI, animation, missions and save behaviour.

A passing offline test cannot establish the last two categories. The current branch changes tests, workflow, build-time launcher asset generation and documentation; no gameplay/runtime behaviour or release package is changed.

## Recommended next work

1. Keep the automatic Windows fast-suite green on main and relevant pull requests; verify both PR and post-merge runs when changing DDT.
2. If the loss test is green, add targeted deterministic cases for acknowledgement loss/retry exhaustion and recovery after bounded queue pressure, using the existing fake transport rather than another simulator.
3. Audit update/install fixtures for exact manifest/hash and interrupted-apply rollback cases before adding tests.
4. Keep slow local-socket/package suites manually runnable; consider a scheduled full-suite run only after the automatic fast lane is stable.
5. Keep real Steam two-PC and in-game acceptance receipts separate from offline CTest results.

## CI follow-up — PR #351 (2026-12-16)

The first automatic Windows run surfaced four failures. They were not all introduced by the new transport scenario:

- equipment_stock_writer_tests crashed without an assertion. The contract test's expected-reason comparisons were hardened so unexpected null returns become readable failures rather than null-pointer strcmp calls. CI must still establish whether this fully resolves the crash.
- debug_overlay_tests failed its “away sleeper draws a status pill under the tag” pixel check. The fixture used Configure(), which does not clear published link/downed state; its new setup explicitly calls ResetForTest() first.
- launcher_icon_tests and launcher_assets_current were known import-time mismatches: the generator assumed DDT's former Diamond Dogs banner, while the repository's logo is the JO mark. The generator now scales the supplied mark unchanged, and the Windows launcher configure step regenerates its resources before compiling them. Existing icon and executable-resource assertions are retained.

The CTest fast label is the intended quick CI scope, not an arbitrary small subset: by the test-label contract it includes native/Lua fixtures and excludes the explicitly designated slow suites. A count of 255 fast-labelled tests is therefore expected for this checkout.
