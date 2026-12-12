# 0031: Packline versioning rule
Status: Accepted (lead's go, 2026-12-12) · Date: 2026-12-11 · Deciders: project lead

## Context
Packline has one protocol number, `kProtocol` (now 1), and two loader-version gates. Movement is sent only to a partner loader newer than 0.18.0. The session handshake needs 0.19.0 and the Events lane needs 0.20.0. The HELLO message carries the protocol byte and a game-build checksum.

Today a protocol mismatch gets a REFUSE with a plain reason. A different game build is only logged. The protocol number stayed 1 across loaders 0.19 and 0.20, because both were additive: an older partner simply never sent or read the new messages.

The gap: nothing says when the number must change. A change to an existing message (a field resized, reordered or reinterpreted) would not be refused. Two players would connect, then see wrong movement or desync reports, with no clear reason.

## Decision (accepted 2026-12-12)
1. **Bump `kProtocol` on any break of the wire format.** A break means a change to the bytes or meaning of an existing message. Two loaders with different numbers refuse each other with a REFUSE that names both numbers and says which side updates.
2. **Additive features use loader-version gates, not a new protocol number.** A new message type or a new optional field is gated by a minimum loader version, as the session and the Events lane are today. An older partner never sends it and ignores it.
3. **A different game build is refused**, not only logged, once Player2 or game events depend on game data. Until then it stays a log line. The refusal text names both builds.
4. **Every gate has one named constant** in `jo_packline.h` and one host test for the old-partner case.
5. **Release notes name the protocol number** next to the loader version, and the Workbench shows both.

## Consequences
- A format break is visible at connect time, in plain words, instead of as a silent desync.
- Players on mixed loader versions keep working for additive changes.
- Point 3 can block two players who are on different game updates. That is intended; a different build means different data.
- Needs a small code change (REFUSE on build mismatch, behind the point 3 condition) and tests, in a later pull request after the lead's go.

## Alternatives considered
- **Bump the number on every release:** rejected. It would refuse working partners for no reason.
- **Negotiate a common version (min of both):** rejected for now. Two players is the scope, and negotiation adds states to test. Revisit with Silver (more players).
- **Never refuse a build mismatch:** rejected once game data matters; kept as is until then.
