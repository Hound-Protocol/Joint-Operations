# DDT's offline second-player route compared with our findings

Author: Claude, for TrueMan · Date: 2026-12-12 · Target game: MGSV: The Phantom Pain PC 1.0.15.4 · Status: Desk comparison; nothing here is proven on our build

## Question
Prior art (Diamond Dogs Together, "DDT") shows a second Player2 body in free roam. Our own static reports (JO-INV-13 parts 1 to 5) and the read-only manager probe describe how the engine decides how many players exist and which are realized. Do the two agree, what does DDT add, and what do we still have to prove ourselves?

## Provenance and limits
- Read: DDT's design documents from the source snapshot the lead supplied (offline partner plan, package selection, script bootstrap, script-load bridge, third-party notices, README). **No DDT source code was read for this note, and none is copied.**
- DDT's own code mixes in Dynamite-derived parts under GPLv3 with the Commons Clause, and the snapshot has no licence file of its own. Under [HP-POL-003](../../Lexicon/guides/HP-POL-003-clean-room-and-ip.md) this is read for understanding only. [ADR 0025](../../Lexicon/decisions/0025-ddt-style-local-build.md) keeps its code, packages and Dynamite-derived formats out of JO.
- Addresses below are DDT's claims for build 1.0.15.4 unless marked as ours. Treat them as leads to check on our own executable.
- Labels: CONFIRMED (we checked it), CLAIMED (a DDT document says it), INFERRED (our reasoning), UNKNOWN.

## What DDT does, in our words
1. **The count of two players comes from a package.** DDT replaces the mission's pack list so the scene loads a two-player controller package. That package is built locally from the player's own game files. (CLAIMED)
2. **The pack list is changed from Lua.** The loader hooks the game's Lua chunk loader and swaps one startup script for the same script plus an extra fragment, only when its length and hash match exactly. The patched script lives only on the player's PC. (CLAIMED; loader RVA 0x1A178E0)
3. **The realization switches are engine calls.** `Player.SetAllInstanceActiveMode(true)` sets manager bit 13. A second engine call sets bit 14 (mirror mode). Neither is a memory write by us. (CLAIMED)
4. **Offline, one more input is missing.** The realizer wants an id if its bit is set in two masks (+0x194 and +0x198), or if bit 13 is set and the part-block check says yes. Nothing writes the two masks offline, so DDT's plan sets them from native code. (CLAIMED)
5. **Never set the online bit.** With the online bit set the per-frame update calls into a synchronizer that does not exist offline, which would crash. (CLAIMED)
6. **Position and look are fed by calls too.** The plan moves instance 1 with the engine's own Warp command each tick and copies the local player's look to it with an engine call. (CLAIMED)
7. **Status of the offline route.** DDT's own notes say the offline route is a plan whose experiments had not run live. Its working releases pair players through the game's online session. (CLAIMED)

## Comparison with our findings
| Topic | JO finding | DDT claim | Verdict |
|---|---|---|---|
| Where counts come from | Scene data total and realized counts are copied into the object descriptor and fixed at allocation (part 3) | Count comes from the pack list and package | Agree. A package route changes the scene data. (INFERRED) |
| Who realizes a body | Realizer driver, two branches (part 5 Q3) | Same policy function, same two conditions | Agree |
| Bit 13 | Set only on the avatar-borrow branch, no native caller (part 5 Q1) | Set by `SetAllInstanceActiveMode` | Not contradictory: two different ways to reach the same bit. UNKNOWN which one we want. |
| Bit 14 | Same branch as bit 13 | Set by the mirror-mode call | Same as above |
| Masks +0x194 and +0x198 | Only the online sync path writes them (part 2, part 5) | No offline writer; native code needed | Agree |
| Online bit | Never set; would need a session (part 2) | Never set | Agree |
| Pad / input | Pad operator serves the local index only; binding of id 1 UNKNOWN (part 5 Q4) | Remote input is injected through the Player2 pad path in a short, guarded window | DDT answers the question in design only. We must verify. |
| Local index | Always 0 offline | Always 0 | Agree |
| More than 2 | Manager showed a cap of at most 4 realized | Four-slot work unproven | 16 is not supported by either source |

## What this changes
- A write at the descriptor moment is probably not the route. Loading a two-player package is. That is a data change, built locally, and fits ADR 0025.
- The part of the engine that has no native caller (the borrow switches, and the `SetAllInstanceActiveMode` family) is reachable from Lua. That is the case for [ADR 0033](../../Lexicon/decisions/0033-lua-allowed.md).
- Our probe's reading "bits 13 and 14 set when two players are present" fits DDT's description of how those bits get set. It is still an observation of 5 states, not a proof.

## What we still have to prove ourselves
1. The Lua loader function: address, calling shape and who calls it, on our exe. (static)
2. Which chunk names the game loads at startup, and that the hash-matched startup script exists unchanged on our install. (local, read only)
3. Which realizer branch each scene takes: whether the grid object is present in free roam. (live, read only)
4. Whether the two present-set accessors in the realizer return the same set. (static)
5. How id 1 is bound to input, and what the camera does. (static first)
6. That the avatar for slot 1 needs no Konami online data. Part 5 found none on the borrow path; DDT's character work must be checked the same way. (static, rule 3)
7. Anything beyond two players. (separate plan, Silver)

## Safe next steps
- **Static part 6** (read only, on the lead's PC): items 1, 2 (names only), 4 and 5 above.
- **Probe extension** (read only): log whether the grid object exists and the two masks, then play title, free roam and ACC. Needs the lead's go to run.
- **Plan note for the Lua bootstrap**, written before any code: where it hooks, the exact-match checks, the log, and a switch to turn it off. No game-state change without the lead's explicit go for that step.

## Sources
- Diamond Dogs Together, design documents in the source snapshot supplied by the lead (version 0.15.4 era), read 2026-12-12. Commit not pinned; see the [implementation audit](diamond-dogs-together-implementation-audit.md).
- JO-INV-13 parts 1 to 5 and the manager-probe logs of 2026-12-12 (local reports, not committed).

## Update 2026-12-12: what JO-INV-13 parts 7 to 9 and the first live probe add

Our own findings, in our own words. Names, addresses and plain statements only. Nothing here authorises a game write.

### How the engine makes two bodies offline (title, ACC)

| Piece | What decides it | Confidence |
|---|---|---|
| Player count (1 or 2) | Scene data: a `TppPlayer2BlockControllerData` entity in the area pack. Free roam f30150 names the single-player package and one parts block. Two-player scenes (s10010_l01, heli area packs) name the two-player package and two parts blocks. | High |
| Which packs a scene loads | A script table (`TppMissionList.lua`). | Medium |
| Extra parts slot | Scene data only: a `TppPlayer2AdditionalPartsBlockData` entity. Its only caller is the data callback (0x1409E44A0). Lua can raise only the base slots. | High |
| Bits 13 and 14 | Lua `SetAllInstanceActiveMode` and `SetOtherInstanceIsForMirrorMode`, or the native borrow branch. The setters are named only in `s10010_sequence.lua` and `heli_common_sequence.lua`. Low bits 2 of the borrow byte come only from `SetDoesAvatarResourceBorrow(true)`. | High |
| Title scene | No title script sets them and no title pack holds the controller entity. Source unknown. | Unknown |
| Second body | Probably a mirror-mode instance of the local player's own avatar. No network, session, Steam or Konami call seen in the functions read. | Medium-low |

Parts 8 had a wrong "no script names the setters" result (scripts in packs are encrypted and were read raw). Part 9 corrects it.

### What this changes in our plan

- **Lua alone cannot make a second body in free roam.** The count (1/1 vs 2/2) and the extra slot are scene data inside the area pack, not Lua. Bits 13/14 only mark ids below the existing total, so with total 1 they add nothing.
- Routes that could work, in the order ADR 0033 prefers:
  1. Call or hook the engine's own native functions: the controller init (0x1409B9AA0 and the create/setup calls it makes) with two-player values, then the engine's own additional-slot creator (0x1409B1610) with the heli entity's numbers. Needs a code hook, so it needs the lead's "go".
  2. A locally built pack (as DDT does) swapped in through the script table. Heavy, and the output must stay on the player's PC (ADR 0025).
  3. Raw byte writes: last resort.
- **Open:** what the engine does with two instances and only one parts slot (not realized, invisible or a fault). Needs a static read, then a live check.
- **Input:** there is one shared pad. About 55 action classes take the pad path when the online bit is clear, so instance 1 would copy instance 0. No hook-free way to separate it. Level 3 stays gated and needs a hook (DDT swaps input around the partner's update).
- **Lua entry:** the loader attaches before the exe's entry point (static import). A hook at `luaext_loadbuffer` (0x141A18520) sees `start.lua` first. The chunk name is "@" plus the start path (medium).

### Live probe (first run, read only)

Title and ACC: flags show bits 13/14, total 2/2, info +0x170 = 3, parts slots base 1 + extra 1. Free roam: total 1/1, no extra slot, bits clear. The online bit was clear in every sample, and no sample touched a network.
