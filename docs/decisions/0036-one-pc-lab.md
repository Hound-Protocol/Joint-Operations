# 0036: One-PC lab: two game copies on one PC, loopback only
Status: Accepted · Date: 2026-12-12 · Deciders: project lead (standing delegation, recorded by Claude)

## Context
We test with two PCs, and the partner is away. DDT built a one-PC lab with a second game copy, a fake Steam identity and a stand-in master server; it could not form a session with the game's own online path, so they moved to their own link. See the [DDT lessons](../../research/prior-art/ddt-lessons.md).

## Decision
1. We build a one-PC lab for **our own link only** (Packline over loopback). Never the game's online path.
2. **Not allowed:** a fake Steam identity, a stand-in master server, any change to what the game says to Konami or Steam. Hard rule 3 holds. The Steam path is tested only with two real accounts.
3. The lab config is pure data (instance role, mutex suffix, loopback ports, save redirect folders), written and checked on the host first. Nothing in the lab starts a game by itself; the lead runs the labelled block.
4. Must work on Linux (Proton) and Windows. Where a mechanism is Windows-only (named mutex, for example), the Linux way is written down before code.
5. The second game copy needs a second install or a separate save folder and its own controller. These are the lead's steps, with a way back.

## Consequences
- Packline can be tested live without the partner, but not with a real Steam session.
- Memory and GPU cost of two copies are unknown; measured first.
- Nothing is built yet. The first contract is the pure config module and its tests.

## Alternatives considered
- Copy DDT's fake identity: refused (hard rule 3).
- Only two real PCs: slower and blocked when the partner is away.
