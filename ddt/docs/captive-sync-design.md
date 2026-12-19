# Animals and prisoners sync: design and staged plan (issue #409)

Status: stage 1 built (this change); stages 2-6 are design only and need a live game.
Labels: CONFIRMED (read in the source or run on the host), OBSERVED (seen in a log), INFERRED (reasoned, not checked), UNKNOWN.
No offsets or field layouts here (ADR 0038); anything of that kind goes to the private lab repository.

## 1. Goal

Both players see the same prisoners and animals in the same state. Today they are not shared: each PC keeps its own.
"State" first means: still there, fultoned, dead, or gone. Positions and animal or prisoner behaviour come last, if at all.

## 2. What is known

| Fact | Label |
|---|---|
| README "Known limits" and `Lexicon/current-status.md` say animals and prisoners are not shared. | CONFIRMED (read) |
| ENEMY_OUTCOME carries soldiers only: its entity type field accepts the single value 1. | CONFIRMED (op table) |
| The Fulton message handler already tests the object with `IsHostage` and `IsAnimal` and logs the flags (`fulton_class`), so a Fulton on a prisoner or animal is visible to the existing observer. | CONFIRMED (read); no log line with H=1 or A=1 was found in the repository |
| Each PC builds hash, name and object-id maps from the mission's soldier tables "plus hostages, vehicles and CPs" (world-sync-design.md section 3). | CONFIRMED (read); how the hostage rows are named is UNKNOWN |
| Hostages in a mission are listed in the mission's tables and have names the two PCs share. | INFERRED |
| Animals are placed by the engine (herds, birds) and may have no shared name or table row. | INFERRED; if true, a hash cannot key them |
| A prisoner's death, Fulton or release sends a game message like a soldier's. | INFERRED |
| The same calls that set a soldier's life state or Fulton will work on a prisoner. | UNKNOWN |

## 3. Design

- **Authority:** the host's world, as for soldiers. The host decides and sends; the guest applies. A guest-caused change
  (the guest Fultons a prisoner) goes to the host first, like REQ_OUTCOME, in a later stage.
- **Wire:** one new op, CAPTIVE_STATE 0x5F, host to guest, reliable, level 3: kind, ent hash, state, version, cause, flags.
  Older builds skip it by its length. No change to the link protocol. (protocol section 50)
- **States:** 0 present, 1 fultoned, 2 dead, 3 gone. Terminal states never change to another (no revive, no second kill),
  as the soldiers' ledger. INFERRED set; stage 2 must check it against what the game really does.
- **Rules:** `native/captive_rules.hpp` (`Ledger`): `Raise` on the host (returns the version to send, or 0), `Apply` on the
  guest (applied, duplicate, no_revive, full, bad_args). 256 captives. Pure, no Win32.
- **Switch:** the sender will sit behind a lab key `captive_sync`, default OFF, added in stage 3 with the sender. Stage 1
  sends nothing, so there is nothing to switch.

## 4. Stages

| Stage | What | Needs a live game | State |
|---|---|---|---|
| 1 | The op, the rules, host tests, this document | No | **Built**, host-tested |
| 2 | Read-only probe: at mission start log, once, each prisoner and animal object the game lists (kind, name hash, count). Count only; no names of players, no paths. Also log what the Fulton, death and release messages say for them | Yes (one PC is enough, then two) | Design only |
| 3 | Host sender: `captive_sync` key (default off), Lua observer raises `Ledger`, sends CAPTIVE_STATE | Yes | Design only |
| 4 | Guest apply: set the same state on the guest's copy with the calls stage 2 proves to work; log each result | Yes (two PCs) | Design only |
| 5 | Guest-caused changes: a request op to the host, like REQ_OUTCOME | Yes (two PCs) | Design only |
| 6 | Positions and behaviour of prisoners and animals | Yes | Not planned; guards already show this is hard (own AI on each PC) |

Stage 2 decides the keying. If animals have no shared name, they get no hash and the plan for them changes (for example
herd count per area only); prisoners may still go ahead alone.

## 5. Tested

Host: `tests/captive_rules_tests.cpp` (vocabulary, host raise, guest apply, no revive, resync replay, capacity, host and
guest ledgers equal after a replay); `tests/world_wire_tests.cpp` (the op's table row, direction, range checks, delivery,
level gate; the unknown-op test now uses 0x60).

## 6. Not run

Nothing of this has run in a game. No Lua sends or reads CAPTIVE_STATE yet. The state words, the keying and the calls
that apply a state are INFERRED or UNKNOWN until stage 2.

## 7. What a tester will do (from stage 2)

Start a two-PC session on a mission with prisoners (and one with animals), run the probe command, send both logs
(masked per the tester-data rule). Fulton one prisoner, then kill another, and note what each screen shows.
