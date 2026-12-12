# Work order: second body, drive first

Author: TrueMan, with Claude (AI agent) · Date: 2026-12-12 · Status: **Plan.** No step here has run. Governed by [ADR 0033](../decisions/0033-lua-allowed.md) and [ADR 0034](../decisions/0034-engine-hooks-allowed.md).

## 1. Aim
More than one player body in free roam, driven by input from another PC. First target: 2 bodies. Long-term target: 16. The engine's player manager showed a cap of at most 4 realized bodies, so far players may need a lighter stand-in.

## 2. What the engine already does (our findings, own words)
- Title and ACC load a two-player scene: total 2, realized 2, an extra parts slot, and bits 13 and 14 set. Free roam loads a one-player scene.
- The player count and the extra slot are scene data. Lua alone cannot change them.
- There is one shared pad for all instances. Instance 1 copies instance 0's input unless something separates them.
- The loader attaches before the game starts and can see `start.lua` before it runs.

## 3. Strategy: drive first, then spawn
Solve "drive a body" and "get a body in free roam" separately. Driving is the least proven part, and ACC already has a second body to test it on.

| Step | What | Changes the game? | Gate |
|---|---|---|---|
| D0 | Read-only probe in title, free roam and ACC (borrow byte, stage controller, wanted ids) | No | Done by the lead's run |
| D1 | Static part 10: two instances with one slot; argument layout at the setup call; the loop where instances update one after another; total 16 with 4 realized | No | None |
| D2 | **Pass-through observer:** hook the setup call and the Lua loader, log arguments and chunk names, change nothing | Hook only | The lead runs the install block |
| D3 | **Drive test in ACC:** move the existing second body from a recorded input file. First by position per tick (puppet mode), then by an input swap around its update | Yes | The lead runs the install block |
| D4 | **Spawn in free roam:** hook the player-block setup with two-player values and call the engine's own extra-slot creator | Yes | The lead runs the install block |
| D5 | Link the second body to Packline (the real partner) | Yes | The lead runs the install block |
| D6 | More than 4 players: realize only the nearest ones; show far players as HUD markers or a light stand-in | Yes | Own plan |

## 4. Rules for every hook (from ADR 0034)
1. An off switch in `jointops.ini`, default off.
2. Dormant unless the process is `mgsvtpp.exe` and the exe hash and the function's first bytes match.
3. One log line for every call, with names and numbers only (no game text, no full Steam IDs).
4. A backup of the loader files first, and a restore command in the same block.
5. Never sets `S_IS_ONLINE`, never fakes a session, never uses the engine's online sync route. Nothing touches Konami services.
6. Host tests for the logic that does not need the game (argument layout, input queue, ordering).
7. If a step fails its check, the loader restores the original call and logs why. It does not continue.

## 5. Design sketch (to be checked by D1)

**Input swap (D3).** Find the loop that updates player instances in order. Wrap the call for instance 1: save the shared pad state, load the partner's recorded state, run the update, restore. The partner's state comes from a small ring buffer filled by our own transport (a file replay at first, Packline later).

**Puppet fallback (D3).** If the swap does not work: set the body's position and facing each tick through the engine's own warp function (Lua or native), and choose animation from speed and stance. Worse looking, fewer moving parts.

**Spawn (D4).** Hook the player-block setup (`RequestToCreateInstance` family) in free roam. Replace the single-player package, one parts block and the block size with the two-player values read from the retail data (two blocks, instance size 1,126,400). Then call the engine's own additional-slot creator with the heli's values (count 1, size 655,360). Let the engine's own setters (or Lua `SetAllInstanceActiveMode`) set the two bits. Open: what happens if the slot count is wrong, and the memory cost of the larger blocks.

**Many players (D6).** The engine keeps a total count and a realized count and a wanted-id list for the realizer. Keep ids for every player, realize the nearest few. Hypothesis only; D1 checks whether the engine accepts total 16 with 4 realized.

## 6. What this plan does not do
- It does not claim 16 players.
- It does not use the engine's online route, MGO or FOB.
- It does not ship any game-derived file. Anything built from game data stays on the player's PC (ADR 0025).

## 7. Update after JO-INV-13 part 10 (static, 2026-12-12)

Our findings, in our own words. Names, addresses and plain statements only.

| Finding | Meaning for the plan | Confidence |
|---|---|---|
| With total 2 but only one parts slot, instance 1 is **not realized**. The engine wants id 1 only if bit 13 is set **and** the id's slot exists (state not 0). No fault or assert found. | Two things must be true for a visible second body: the two-player package (total 2) and a second slot that exists. | Medium-high |
| `RequestToSetup` does nothing in this build. The entity's parts block count has no effect. Slot counts come from Lua `CreateResidentPartsBlock` (base) and the additional-parts entity (extra). | Corrects part 9. The extra slot is not a package matter. | High |
| `RequestToCreateInstance` (0x1409B59D0) copies five settings at call time: package path, instance block size, common motion type, parts type names, initial parts type. | **D4 hook:** one hook on this call that hands the engine a settings block with the two-player values (package path, block size 1,126,400, two parts type names). Smallest hook so far. | Medium-high |
| The additional-slot creator takes count, size (0 = resident size), flag. It creates once, needs no setup call, and uses the base count to number its slots. Calling it late probably works. | D4 option A: call it natively after the resident block exists. | High (args), low-medium (late call) |
| New open option: base slots are set by Lua `CreateResidentPartsBlock`. A base count of 2 may make slot 1 exist without the extra creator. | D4 option B (Lua first, ADR 0033). Part 11 checks whether the resident creator can be called again and what state it gives slot 1. | Unknown |
| `Warp` (0x1409CEAE0, manager virtual slot 54) takes an instance index, position, quaternion and a flag. It works per instance, even for unrealized ids, and sets facing. | **D3 puppet mode is solid.** Call the engine's own warp for instance 1 each tick. This is route (a) in ADR 0034. | High |
| The pad is polled once per frame before the per-instance work. The pad object has override fields (buttons, sticks, triggers) used by its own readers. | A save/run/restore swap around one instance is not proven. The hook point is unknown and needs a live trace. | Unknown |
| Total up to 16 is valid. The body count is clamped to 4. Keep realized at 4 or fewer or the loops may index past the array. Which ids are realized cannot be chosen from a list offline; it follows the local index, bit 13 and which slots exist. | D6: choose who is realized by controlling which slots exist. Hypothesis. | Medium |

Consequence for step order:
- D3 (drive test) starts with Warp in ACC. Input leakage is a known gap: with a shared pad, instance 1 may also act on your buttons (crouch, fire) while Warp moves it. A live trace of who reads the pad is a separate step.
- D4 gets two spawn options (A: extra-slot creator, B: base count from Lua) plus the one settings hook for the package.

## 8. Update after the DDT docs sweep (2026-12-12)
Source: [DDT lessons](../../research/prior-art/ddt-lessons.md). Methods only, no code. This section adds to the plan above. It does not lift any rule in ADR 0034.

### 8.1 Experiment ladder with stated confidence
Each rung is a **named step** (step switches (`native/loader/jo_steps.h`, in review)), off by default. Confidence is our own estimate from static findings, to be replaced by evidence. Nothing here has run live.

| Rung | Step | What it tries | Needs a "go" | Confidence it works as intended |
|---|---|---|---|---|
| E0 | `obs_hash` | Read-only. Hooks place on the real bytes and log package path, block size, Lua chunk name, size and hash | Already given (observer run) | Medium: first live test of the hook bytes |
| E1 | `slot_probe` | Read-only. Log the slot table state for slot 1 in each scene | Yes | High if E0 works |
| E2 | `warp_puppet` | D3 in ACC: Warp the engine's own second body each tick | Yes | Medium-low: per-frame Warp safety unknown |
| E3 | `bit13` | D4: set the instance-active mode in free roam through the engine setter | Yes | Low-medium: slot may be missing, silently skipped |
| E4 | `copy_parts` | D4: copy-parts Lua call for instance 1, so the game's own parts update requests the load | Yes | Medium: DDT names it as the likely trigger. Not proven by anyone |
| E5 | (later) | Input swap for the second body | Yes | Unknown |
| E6 | (later) | Link the body to Packline | Yes | Unknown |

Rules: one rung at a time; each rung has a log line, a way back (switch off) and a record ([template](../../research/test-runs/TEMPLATE-live-run.md)).

### 8.2 Two slot routes, one decision
| | A: hooks and Lua | B: data route (runtime archive and pack-list patch) |
|---|---|---|
| Proven live by anyone | No | Yes, two bodies (DDT, Mother Base and free roam) |
| Work | Small | Large (portable archive and package writers, mount call) |
| Scales the count | By Lua data | By a build parameter |

Decision: **try A first** (cheap, the observer is ready). **Design B as the fallback and as the route that scales to more slots.** The deciding facts come from E0 to E4. See [ADR 0035](../decisions/0035-slot-route-a-first.md).

### 8.3 Run-time switches and status
Steps switch from `[steps]` in `jointops.ini` (read at start) or a trigger file the lead's block writes while the game runs. `all=off` stops everything. The loader writes a small status file (atomic rename) that tools can read. **Not wired yet:** the module exists with host tests only; the first wiring is part of E2.

### 8.4 One-PC lab (design, [ADR 0036](../decisions/0036-one-pc-lab.md))
Two game copies on one PC, loopback only, no fake Steam identity and no stand-in master server. Needed for Linux and Windows. Until it exists, live tests use the lead's PC and the partner's PC.

### 8.5 Scenes must match
Both players must be in the same scene before a body is shown. The test protocol says so now; a scene field in the link is a later additive change (ADR 0031 gate).

### 8.6 For 16 players
The readiness table is in the [DDT lessons note](../../research/prior-art/ddt-lessons.md) section 4. Realized bodies stay clamped to 4; the total count can be larger. Measure memory at 2, 3 and 4 realized before claiming more.
