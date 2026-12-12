# Prior art: Diamond Dogs Together, second pass over its docs folder

Author: TrueMan, with Claude (AI agent) · Date: 2026-12-12 · Method: public docs folder of TrollTaylor/diamond-dogs-together, read only. Own words, no code and no addresses copied. About 75 documents exist; the first audit ([implementation audit](diamond-dogs-together-implementation-audit.md)) used 8. This pass read four more: the offline partner spike plan, the single-PC testing guide, the Lua bootstrap note and the allocation bridge note.

## Licence and our rule
Same as before: no stated licence on main, some parts derived from Dynamite (GPLv3 with Commons Clause). We learn mechanisms and working methods. We copy nothing.

## What agrees with our own findings (independent confirmation)
- Their offline route is the same shape as ours: set the two "realize" bits, switch on all-instance mode through the engine's Lua call, copy the local avatar's parts to instance 1, then move it with the engine's Warp each tick. We reached this from JO-INV-13 without their plan, so the two analyses support each other. Neither has been run live by us.
- Never set the online status flag offline. Their reason is concrete: with the flag set, the per-frame update expects a synchronizer object that is null offline, so the game would dereference null. This matches JO-INV-13 and rule 3.
- Instance 1 is wanted only when the right bit is set and the slot "exists". The same rule, found separately.

## What is new to us, and what we should adopt
1. **A Lua call that fills slot 1's parts.** The copy-parts call marks instance 1's parts as changed, and the game's parts-status update then requests the load. This is a strong candidate for our biggest unknown: who loads slot 1's parts. Test it before RequestToLoadPartsBlock.
2. **A run-time trigger file for each step.** Their plan lets the operator walk through five experiments in one boot by changing a file. We adopt it: each step of D3/D4 gets its own switch in `jointops.ini` or a trigger file, off by default. One game start then tests several steps. Creating the file is the lead's go for that step.
3. **An experiment ladder with a stated confidence for each rung.** Position write, then realize, then loaded and visible, then moves alone, then moves from packets. Their own odds for "visible and moving" were about 35 to 40 percent. This is the honest way to plan, and it matches section 1a of HP-POL-002.
4. **Verify an injected script by name, length and hash,** and recheck every time. Their loader also uses an execution receipt: the injected fragment makes the game parse a unique string, so native code knows the fragment ran, with no pointer to the Lua state kept. Our early chunk (T2) should use both ideas.
5. **A one-PC two-instance lab.** Their guide runs two game instances on one PC: a changed mutex name for the second, redirected saves, one controller per instance, and a loopback transport. This is our pending one-PC test, and it does not need the partner. Limits: it proves our logic, not Steam networking.

## Boundaries for us
- Their lab uses a stand-in master server and a faked Steam identity. We do not. Our one-PC lab must use our own loopback transport (the partner simulator, PR #206) and never touch Steam or any Konami endpoint (hard rule 3).
- Their shipped partner is driven by the remote player's real controller input, not by Warp. So Warp-per-tick is a stopgap for us, and input injection is where we end up. This matches step 5 of the drive-first plan.

## Not yet read (candidates for a third pass)
Join-fix specs, host session trial, game heap trial, outgoing scene cleanup, mission thread handoff, player team rules, respawn, shared damage, the two-PC test record and the friend test. The test records show what a real two-PC log looks like, which will help us write ours.
