# DDT's offline second-player route compared with our findings

Author: Claude, for TrueMan · Date: 2026-12-12 · Target game: MGSV: The Phantom Pain PC 1.0.15.4 · Status: Desk comparison; nothing here is proven on our build

## Question
Prior art (Diamond Dogs Together, "DDT") shows a second Player2 body in free roam. Our own static reports (JO-INV-13 parts 1 to 5) and the read-only manager probe describe how the engine decides how many players exist and which are realized. Do the two agree, what does DDT add, and what do we still have to prove ourselves?

## Provenance and limits
- Read: DDT's design documents from the source snapshot the lead supplied (offline partner plan, package selection, script bootstrap, script-load bridge, third-party notices, README). **No DDT source code was read for this note, and none is copied.**
- DDT's own code mixes in Dynamite-derived parts under GPLv3 with the Commons Clause, and the snapshot has no licence file of its own. Under [HP-POL-003](../../docs/guides/HP-POL-003-clean-room-and-ip.md) this is read for understanding only. [ADR 0025](../../docs/decisions/0025-ddt-style-local-build.md) keeps its code, packages and Dynamite-derived formats out of JO.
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
| Bit 13 | Set by the Lua call `SetAllInstanceActiveMode` (no guard) and by the avatar-borrow branch; no native caller (part 6 Q2, correcting part 5) | Set by `SetAllInstanceActiveMode` | CONFIRMED on our exe |
| Bit 14 | Set by the Lua call `SetOtherInstanceIsForMirrorMode` (no guard) and by the avatar-borrow branch (part 6 Q2) | Set by the mirror-mode call | CONFIRMED on our exe |
| Masks +0x194 and +0x198 | Only the online sync path writes them (part 2, part 5) | No offline writer; native code needed | Agree |
| Online bit | Never set; would need a session (part 2) | Never set | Agree |
| Pad / input | One pad class with no per-player pad; id 1 would read the same input if it reads the pad at all; selection logic UNKNOWN (part 6 Q5) | Remote input is injected through the Player2 pad path in a short, guarded window | Consistent: a single pad is why DDT needs a guarded window. Still unverified. |
| Local index | Always 0 offline | Always 0 | Agree |
| More than 2 | Manager showed a cap of at most 4 realized | Four-slot work unproven | 16 is not supported by either source |

## What this changes
- A write at the descriptor moment is probably not the route. Loading a two-player package is. That is a data change, built locally, and fits ADR 0025.
- The part of the engine that has no native caller (the borrow switches, and the `SetAllInstanceActiveMode` family) is reachable from Lua. That is the case for [ADR 0033](../../docs/decisions/0033-lua-allowed.md).
- Our probe's reading "bits 13 and 14 set when two players are present" fits DDT's description of how those bits get set. It is still an observation of 5 states, not a proof.

## What we still have to prove ourselves
1. The Lua loader function: address, calling shape and who calls it, on our exe. (static)
2. Which chunk names the game loads at startup, and that the hash-matched startup script exists unchanged on our install. (local, read only)
3. Which realizer branch each scene takes: whether the grid object is present in free roam. (live, read only)
4. Whether the two present-set accessors in the realizer return the same set. (static)
5. How id 1 is bound to input, and what the camera does. (static first)
6. That the avatar for slot 1 needs no Konami online data. Part 5 found none on the borrow path; DDT's character work must be checked the same way. (static, rule 3)
7. Anything beyond two players. (separate plan, Silver)

## Verification on our exe (JO-INV-13 part 6)
| DDT claim | Result |
|---|---|
| The Lua chunk loader is at RVA 0x1A178E0 | CONFIRMED, but it drops the chunk name. Name-based swapping has to happen one level up (`luaext_loadbuffer`, the file loader) or through the startup-script global. |
| Startup order | CONFIRMED: startup-script global first, then `init.lua`, then `start.lua`, all in engine boot phase 4. |
| `Tpp.lua` and `TppPackList.lua` exist as chunks | UNKNOWN. The names are not in the exe; they live in the game archives. A live chunk-name log or a local archive listing would show them. |
| Bits 13 and 14 from Lua with no guard | CONFIRMED |
| Never set the online bit | Consistent: the sync and active-state paths are gated on it |
| Realizer reads the same set as PreUpdate | CONFIRMED (same object); whether `PreUpdate` runs offline UNKNOWN |
| Part-block check for id 1 | True once slot 1's parts block is requested or created, or when a global block-control mode value is non-zero. DDT's note that the parts request only proceeds while that value is zero is consistent. Who creates slot 1 offline is the missing piece. |
| Camera | Follows the local index only (OBSERVED) |
| Rule 3 | No network, session, Steam or Konami call on the offline route functions read (name scan, not a proof over every callee) |

## Safe next steps
- **Static part 6** (read only, on the lead's PC): items 1, 2 (names only), 4 and 5 above.
- **Probe extension** (read only): log whether the grid object exists and the two masks, then play title, free roam and ACC. Needs the lead's go to run.
- **Plan note for the Lua bootstrap**, written before any code: where it hooks, the exact-match checks, the log, and a switch to turn it off. No game-state change without the lead's explicit go for that step.

## Sources
- Diamond Dogs Together, design documents in the source snapshot supplied by the lead (version 0.15.4 era), read 2026-12-12. Commit not pinned; see the [implementation audit](diamond-dogs-together-implementation-audit.md).
- JO-INV-13 parts 1 to 5 and the manager-probe logs of 2026-12-12 (local reports, not committed).
