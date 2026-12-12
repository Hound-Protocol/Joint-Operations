# 0035: Slot route: hooks and Lua first, data route as fallback
Status: Accepted · Date: 2026-12-12 · Deciders: project lead (standing delegation, recorded by Claude)

## Context
We need a second player body in free roam. Two routes exist. A: a settings hook, the engine's own setters and Lua calls ([ADR 0034](0034-engine-hooks-allowed.md)). B: the data route, where the launcher builds a runtime archive on the player's PC from their own files and a pack-list patch adds a controller package with more slots. Diamond Dogs Together proved B live for two bodies; nobody has proven A. See the [DDT lessons](../../research/prior-art/ddt-lessons.md).

Scoring, by our own judgement from static findings (0 to 10, higher is better; not measured):

| Criterion | A | B |
|---|---|---|
| Correct against known engine rules | 7 | 8 |
| Safety (reversible, small footprint) | 6 | 8 |
| Chance to work on the first live run | 4 | 6 |
| Testable on the host | 7 | 5 |
| Size of work | 9 | 3 |
| Scales to more slots | 5 | 8 |
| **Sum** | **38** | **38** |

A tie on the sum, so the tie-break is cost and speed: A is days, B is weeks.

## Decision
1. **Try A first.** The observer (E0) runs at 23:30; E1 to E4 follow, each with its own "go" (S5).
2. **Design B in parallel** as the fallback and as the route that scales the slot count. No B code before E0 to E4 give evidence.
3. If A fails at E3 or E4 for a reason that B avoids, B becomes the primary and this ADR is superseded.
4. B must keep ADR 0025: the archive is built locally from the player's own files, stays on that PC and is never uploaded or committed.
5. No hard rule changes. The loader never sets `S_IS_ONLINE`.

## Consequences
- The work order has a ladder with stated confidence ([section 8](../work-orders/second-body-drive-first.md)).
- B's writers and mount call are a later contract, only after A's result.
- The scoring is our own estimate. It is a method (from the DDT judge process), not evidence.

## Alternatives considered
- B first: slower, more code, bigger footprint, no data from our own build yet.
- Only A: risks a dead end with no scaling path.
