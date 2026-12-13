# Test run 2026-12-13: E3a free_roam_two on Linux (Bazzite, Proton/Wine 11.0)

Build 1.0.15.4, loader 0.20.0, DLL prefix 66812367aa8f9fe5, `[hooks] observe=1`, `free_roam_two=1`, `free_roam_two_max=1`, `manager_probe=1`. This is the first run that changed game data. Saves were backed up locally first. Crash dumps stay on the tester's PC and are not part of this record.

## Setups (UTC)
| # | Time | Package | What happened |
|---|---|---|---|
| 1 | 14:51:58 | two_players (block 1126400) | Kept as the reference. |
| 2 | 14:52:58.059 | single_player (block 563200) | All checks passed; six values changed to the two-players package; read-back ok. |

## OBSERVED
- Swap line: `free roam two #2: swapped 6 values to the two-players package (read-back ok)`.
- In the same millisecond: access violation (code 0xc0000005), reading address 0x18, at `mgsvtpp.exe+0x1d6ce`, then a second identical fault 2 s later and the game closed. The loader counted 1 fault in its status line before the close.
- The call chain passes through the player-instance setup function 0x29 bytes after its start. So the engine read the changed request early in its own function and then reached a null object.
- The manager probe's last entry (14:52:58) says "callback address does not match, manager not reached". There is no manager count for free roam from this run.
- Before the swap the manager read two players in the title and heli scenes, as in E2.

## INFERRED
- The package named in the request may not be loaded in free roam (free roam loads only the single-player package), so a name swap at this hook points the engine at nothing. Not proven.
- Settings words 4, 6 and 9 still hold single-player objects. They could be the cause. Not proven.

## UNKNOWN
- Which of the two causes it is, or both. A crash address does not name a settings word.
- Where the game chooses the package (script or native code). The chunk observer added after this run (names of chunks that contain the package names) is meant to answer that.

## After the run
- `free_roam_two` was 0 again. Dumps are kept local only.

## E3b: where is the package chosen? (DLL prefix 3653e7a4f7c25145, run 15:10 to 15:16 UTC, read only, 0 faults)
Setups: #1 two_players (15:11:23, title and heli), #2 single_player (15:12:46, free roam), #3 two_players (15:15:30, after free roam). The game closed normally.

### OBSERVED (E3b)
- The chunk scan covered all 189 Lua chunks (every one hashed). No chunk contained the full names `single_player_game_obj`, `two_players_game_obj` or `game_obj.fpk`. The scan had no live positive control: it was only tested on the host.
- Manager probe at the free-roam setup: the manager callback does not match for one read (the manager is being rebuilt), then `total 1, realized 1, realized local index 65535, id 0 not realized` (flags 0xE5), then the normal single-player state (flags 0x18487). After setup #3 the manager is back at total 2, realized 2.

### INFERRED (E3b)
- The full package path is not a literal in any script. Either a script builds it from pieces, or native code or data builds it from a short key.
- The manager is rebuilt at each package setup, so its count is decided by what that setup requests.

### UNKNOWN (E3b)
- Which script or native code picks the package, and whether the two-players package is in memory during free roam.

## E3c: which scripts mention the name pieces? (DLL prefix 7d27946fd2d4e59a, run 15:33 to 15:38 UTC, read only, 0 faults)
Setups: #1 two_players (15:34:40), #2 single_player (15:35:46, free roam), #3 two_players (15:37:15). The game closed normally (15:37:58). `free_roam_two` was 0.

### OBSERVED (E3c)
- The scan covered all 189 Lua chunks. This time it has a live positive control: `.fpk` appears in 13 chunks (2030 times in total) and `game_obj` in 3 chunks, one time each (`Tpp/start.lua`, `Tpp/System/start2nd.lua`, and the Player2 initialize script). So the scanner works on the live game.
- `single_player` and `two_player` appear in no chunk at all (0 of 189).
- Manager probe: two players until the free-roam setup; `callback matches: NO` for one read at the free-roam setup (15:35:45); then `total 1` (flags 0x18487); `callback matches: NO` again at the third setup (15:37:15); then `total 2` (flags 0x3E4A5, then 0x3E487). `S_IS_ONLINE` stays 0. This run did not show the short 0xE5 state seen in E3b (reads are about 5 s apart, so it can fall between two reads).

### INFERRED (E3c)
- No script holds the text `single_player` or `two_player`. The choice of the package is therefore made in native code or from data, not from a script literal. A script may still pass a number or a flag that native code turns into a name.
- `game_obj` in three scripts is most likely the folder name `game_object` in a path. The scan counts only; it says nothing about what the script does with it.

### UNKNOWN (E3c)
- Which native function decides the package, and what input it uses (a count, a flag, a mission or location id).
- Whether the call to the player-instance setup comes from the same place for the single and the two-players package.

## E3d: who calls the player-instance setup? (DLL prefix af77a6b24890f93f, run 16:27 to 16:31 UTC, read only, 0 faults)
Setups: #1 two_players (16:28:11), #2 single_player (16:28:57, free roam), #3 two_players (16:30:51). The game closed normally. `free_roam_two` was 0.

### OBSERVED (E3d)
- Caller chains (offsets into the game image, nearest first). All three setups share the first 8 frames: `+0x9b9ad8 +0xdf99e +0x6ebbe +0x6d676 +0x33e0f +0x1a4da21 +0x323ba +0x32cd7`. Frame 5 (`+0x1a4da21`) is in the Lua region, as in the E3a crash chain.
- They differ from frame 8. Setups #1 and #3 (two players) continue `+0x2e699 +0x6486d +0x6459c +0x3df1 +0x1a05df4`. Setup #2 (single player, free roam) continues `+0x2c24f +0x279c1`. Frames outside the image are shown as `x`.
- Manager probe as before: two players, then the manager is rebuilt at #2 (total 1), and again at #3 (total 2). `S_IS_ONLINE` stays 0.

### INFERRED (E3d)
- Frames 0 to 4 are native code called from the Lua VM: the function at frame 4 is a Lua-callable function (a script binding) that leads to the setup. The same binding serves both packages, so the choice is made inside it or in what it reads, or in the values the script passes. Frames 6 and 7 are the engine's script-call code.
- The free-roam script run is started from a different engine path (from frame 8) than the title and heli runs.

### UNKNOWN (E3d)
- Whether the two packages differ by a value passed from the script, or by native state read inside frames 0 to 4.

### Next step
Read only (F116): log where each caller's function starts, its first 16 bytes (nearest five), and the values on the Lua stack of the calling function (numbers and booleans; strings only as length and hash). If the values differ between the setups, the script passes the choice; if they are the same, it is native state.

## E3e: what does the script function receive? (DLL prefix 42c096f8ca626631, run 16:49 to 16:55 UTC, read only, 0 faults)
Setups: #1 two_players (16:50:02), #2 single_player (16:50:36, free roam), #3 two_players (16:55:03). The game closed normally (16:55:19). `free_roam_two` was 0.

### OBSERVED (E3e)
- Function starts of the first eight callers (offsets into the game image): `+0x9b9aa0 +0xdf980 +0x6e4e0 +0x6d660 +0x33b60 +0x1a4d9a0 +0x32370 +0x32bb0` are the same in all three setups. Frame 8 differs: `+0x2e660` (setup #1) and `+0x2c1f0` (setups #2 and #3).
- The first 16 bytes of the functions of frames 0 to 4 are the same in all three setups (they are in the lead's log; not copied here).
- **Setup #3 (two players) had the same caller chain as setup #2 (single player, free roam):** `+0x2c24f +0x279c1` after the shared eight frames. In E3d, setup #3 followed setup #1's chain instead. So the chain after frame 8 does not decide the package: one chain asked for the single package in #2 and for the two-players package in #3.
- The Lua stack reading says `count 0: none` for all three setups. The layout check passed (the read was accepted), but no values were found.
- Manager probe as before: total 2, then 1 at the free-roam setup, then 2. `S_IS_ONLINE` stays 0.

### INFERRED (E3e)
- The package is not chosen by the path from frame 8 upward. It is chosen by a value or by state that is read inside, or passed into, the shared frames 0 to 7.
- The reading of the Lua stack is not an answer. The state stored by the chunk observer (T2) is the state of the last chunk load, which is probably not the state the script function was called with. So "count 0" says nothing about what the script passed.
- The function at frame 4 (`+0x33b60`) still looks like a script-callable function: the first bytes are a standard prologue that saves registers, and its caller is in the Lua region.

### UNKNOWN (E3e)
- What the script passes into the function at frame 4 (the arguments were never read from the right state).
- Whether the package follows those arguments, or native state.
- Why setup #3 took the free-roam chain in this run but the title chain in E3d (the way the session was left may differ; not recorded).

### Next step (F117, read only) (not run as planned: see E3f)
New observer T3 on the function at frame 4 (`[hooks] t3=1`, default off, pinned by its first six bytes). On each call it reads its own arguments from the state it receives (numbers and booleans; strings only as length and hash), and notes them with its stack address. T1 then logs the arguments of the very call the setup runs inside. If they differ between #1, #2 and #3, the script passes the choice. If they are the same, native state decides. The change is read only.

## E3f: T3 on the frame-4 function (DLL prefix 0b810cbbf1e06948, run 17:17 UTC): the game crashed one second after start
Setup: `[hooks] observe=1 t1=1 t2=1 t3=1`, `free_roam_two=0`. No setup was reached.

### OBSERVED (E3f)
- T3 was placed. The function at `+0x33b60` was called 17 times within 1 ms at startup, from 5 threads. T3 could not read arguments in any of the 17 calls.
- Then the game crashed: code 0xc0000005, reading 0x10, at `mgsvtpp.exe+0xde93b` (threads 392 and 408) and `+0xde714` (thread 340). Registers at the faults: `rcx=0`, `rdx=0x28`, `r8=0`. Callers: `+0x6e663 +0x6d676 +0x33e0f`, then our DLL, then `+0x1a4da21 +0x323ba +0x32cd7`.
- The crash stacks end differently by thread. Threads 392 and 408 end `+0x2c24f +0x279c1` then `MSVCR110.dll`, which is where the 29 worker threads start (`threads (start)`: `MSVCR110.dll+0x24094 x29`). Thread 340 ends `+0x2e699 +0x6486d +0x6459c +0x3df1 +0x1a05df4` then `kernel32.dll`.
- Manager probe, run to the end of the short session: nothing new.

### INFERRED (E3f)
- The crash is most likely the hook's fault. The hook was written for a function that takes one argument, and it passed only `rcx` on. The function at `+0x33b60` takes more arguments, so `rdx`, `r8` and `r9` were lost. This fits `r8=0` at the fault. The log does not prove it.
- `+0x33b60` is not a Lua-callable function. It is called from worker threads at startup. It looks like a generic job or task runner, and the player-instance setup is one of the jobs it runs. The first six bytes of the function are a plain register-saving prologue, which fits.
- The two chains above frame 8 are two kinds of thread, not two paths of the script. `+0x2c24f +0x279c1` is a worker thread (started through `MSVCR110`). `+0x2e699 ... +0x1a05df4` is a thread started by `kernel32`. This explains why setup #3 had a different chain in E3d and in E3e: the job ran on a different thread. It replaces the E3d inference that the free-roam script run starts from a different engine path.
- The label "Lua region" for `+0x1a4da21` (E3d, E3e) is not supported. The same area contains a thread entry (`+0x1a05df4`). Treat that frame as engine code of unknown purpose.
- The earlier "script binding" idea for frame 4 is dropped. The choice of package is carried by data in the job. Where that data is built is still unknown.

### UNKNOWN (E3f)
- Which thread each setup (#1, #2, #3) runs on in a normal session.
- Where the job that carries the package is built, and from what.

### Next step (F118, read only)
T3 is removed. The T1 observer logs the thread id of each setup, so the next normal run shows whether #1 runs on the main thread and #2 on a worker, and whether #3 changes. The thread ids can be matched to the `threads (start)` lines. After that, the plan moves up the chain to where the job is built, with a hook that forwards every register (an assembly thunk like T2), not a plain function.

## E3g: which thread runs each setup? (DLL prefix 587feecd8fc1d8b7, run 17:42 to 17:47 UTC, read only, 0 faults)
Setups: #1 two_players (17:43:42), #2 single_player (17:44:21, free roam), #3 two players by block size (17:46:46). The game closed normally (17:47:06). `free_roam_two` was 0.

### OBSERVED (E3g)
- All three setups had the same caller chain, `... +0x32cd7 +0x2c24f +0x279c1` (the chain that ended in the worker threads in E3f). In E3d and E3e, setup #1 had the other chain (`+0x2e699 ...`). So setup #1 and setup #3 have each been seen on both chains, and setup #2 on one only (four runs).
- The three setups ran on three different threads: 396, 384, 392.
- Setup #3 logged `package=</f2` and name layout 1 (not 2), and word 7 is not zero (zero in #1). Block size 1126400 and the `pair 2 2` words 3 and 5 are the same as setup #1.
- Manager probe: two players, then one (free roam), then two. `S_IS_ONLINE` stays 0.

### INFERRED (E3g)
- The chain does not depend on the package or on the order of the setups. It looks like a property of the thread that runs the job (the chain ending in worker threads in E3f). The setup threads are probably game worker threads; the log does not show their start address yet (F119 adds it).
- The package is carried by the job's data, not by the thread or the call path.
- The text `</f2` in setup #3 is most likely not a name. The four bytes `3C 2F 66 32` followed by zeros read as the 64-bit number 0x32662F3C, an address in the game's heap. So word 0 points to the usual holder, whose first word is that address, and our name check took the address for text (it saw a slash and four characters). The setup is then the normal layout 2, and the name layout 1 was a misreading. Later corrected by F120.
- Word 7 is not zero in setup #3 (zero in #1). That difference is real.

### UNKNOWN (E3g)
- What word 7 holds in setup #3, and why it was zero in #1.
- Where the job that carries the package is built.

### Next step (F119, read only)
The T1 thread line now includes the start address of the thread (module and offset). This closes the question whether the setups run on the game's worker threads.

## E3h: where does each setup's thread start? (DLL prefix 75f266ca59214a86, run 18:10 to 18:13 UTC, read only, 0 faults)
Setups: #1 two_players (18:11:11), #2 single_player (18:11:47, free roam), #3 two_players (18:12:56). The game closed normally (18:13:14). `free_roam_two` was 0.

### OBSERVED (E3h)
- Setup #1 ran on thread 340, which starts at `mgsvtpp.exe+0x69b5f80` (the entry point of the game: the main thread). Its chain is `+0x2e699 ... +0x1a05df4`.
- Setups #2 and #3 ran on threads 412 and 388, which start at `MSVCR110.dll+0x24094` (the 29 worker threads). Their chain is `+0x2c24f +0x279c1`.
- All three package names are read correctly now (normal layout 2). Block sizes and shapes as before. Word 7 is non-zero only in setup #3 (E3g and E3h).
- Manager probe: two players, then one, then two. `S_IS_ONLINE` stays 0.

### INFERRED (E3h)
- The setup is a job. It runs on the main thread or on a worker, and the two chains are only the two kinds of thread. The package is not chosen by the thread or by the call path.
- So the package is chosen earlier, by whoever builds the job and its settings block, on a different stack than the one we see.

### UNKNOWN (E3h)
- Who builds the settings block, and where the choice (two or single) is made. Word 7 (non-zero only at the third setup) may be a hint.

## E3i: four-value swap at the free-roam setup (DLL prefix 2dc7c7c982f23169, run 18:45 to 18:51 UTC, `free_roam_two=1`, mode 1)
Setups: #1 two_players (18:46:00, main thread), #2 single_player (18:46:58, free roam, worker thread, swapped), #3 two_players (18:51:06, main thread, swap limit reached). Game closed normally 18:51:23. The block set `free_roam_two=0` again afterwards. No crash dump was made.

### OBSERVED (E3i)
- At setup #2 the loader changed four values (name text, holder length, holder hash, block size). Settings words 3 and 5 were left as the game made them. Read-back: ok.
- 0 faults. The game ran about 4 minutes in free roam after the swap (state changes, free-roam scripts loaded, normal exit). E3a, which also wrote words 3 and 5, closed the game right after the swap.
- Manager after the swap (first look 18:47:00, no change until the next load at 18:51:05): flags the same as a normal single-player setup, but total 2, realized 2, elements 2, local index 0. Player 0 is realized. Player 1 is not realized: realizer "rest 1, wanted 1, wanted ids 0". Info mask +0x170 is 0 (normal two players: 0x3). Parts-block controller: base slots 1, extra slots 0 (normal two players: extra slots 1).
- `S_IS_ONLINE` stays 0. Setup #3 has word 7 non-zero again.
- The tester saw nothing odd on screen in free roam: no second character (reported by the lead).

### INFERRED (E3i)
- The package name, hash and block size decide how many elements the manager gets. The game accepted the two-players package in free roam without the pair words.
- "Who is wanted" (wanted ids, mask +0x170, extra parts slot) did not follow. It probably comes from settings words 3 and 5 (pair 2 2), or from something set up later. E3a wrote those words and the game closed, so the crash probably comes from asking for the second player while words 4, 6 and 9 still have the single-player shape.

### UNKNOWN (E3i)
- What writes the wanted ids and the +0x170 mask, and when. Whether a second character exists in the world (nobody looked at the screen for it; the manager says it is not realized).

## E3j: four values plus word 3 at the free-roam setup (DLL prefix 02ebc7ada3cc102d, run 19:10 to 19:14 UTC, `free_roam_two=1`, mode 2)
Setups: #1 two_players (19:11:33), #2 single_player (19:12:19, free roam, swapped), #3 two_players (19:13:54). Game closed normally 19:14:14. The block set `free_roam_two=0` again afterwards.

### OBSERVED (E3j)
- At setup #2 the loader changed 5 values (the four of E3i plus settings word 3, written as `pair 2 2`). Read-back: ok. 0 faults, normal exit.
- Manager after the swap: the same as in E3i. Flags like single player (0x18487), total 2, realized 2, elements 2; player 0 realized, player 1 not realized (rest 1, wanted 1, wanted ids 0); mask +0x170 = 0; parts-block extra slots 0. It stayed so until the next load.
- Word 3 alone did not crash and did not change who is wanted.

### INFERRED (E3j)
- The E3a crash (all six values) did not come from word 3. It probably came from word 5, or from words 3 and 5 together.
- Word 3 is not what sets the wanted ids or the +0x170 mask.

### UNKNOWN (E3j)
- What word 5 does on its own (next run, mode 3).

## E3k: four values plus word 5 at the free-roam setup (DLL prefix 02ebc7ada3cc102d, run 19:20 to 19:22 UTC, `free_roam_two=1`, mode 3)
Setups: #1 two_players (19:21:33), #2 single_player (19:22:07, free roam, swapped). The game closed at 19:22:08 (crash).

### OBSERVED (E3k)
- At setup #2 the loader changed 5 values (the four of E3i plus settings word 5). Log line: `swapped 5 values ... (read-back ok)` at 19:22:07.496.
- About 1.3 s later: access violation 0xc0000005 at `mgsvtpp.exe+0x1d6ce` (thread 408), the game closed. A second identical fault followed during shutdown. Same place as E3a (six values).
- Crash call chain (offsets): +0x1d6ce, +0x1d4d7, +0x71386, +0x750af, +0x9b16c6, +0x9b59f9, then the shared setup callers (+0x9b9ad8 ...). Frame +0x9b59f9 is just after the start of the player-instance setup function (start +0x9b59d0).
- The manager probe never saw a state after the swap (the game was gone). The last sample before: t+00:10 callback address does not match (load).
- A crash dump was written on the tester's PC. It stays local and is not attached.

### INFERRED (E3k)
- Word 5 alone reproduces the E3a crash. Word 3 alone is safe (E3j). The crash is therefore tied to word 5 and is not caused by word 3.
- The crash happens inside the setup function itself, shortly after it starts, so the engine reads word 5 early.

### UNKNOWN (E3k)
- Why the two-players inline value in word 5 is not accepted when the single-player block follows. What the engine expects there (a pointer to a valid object, or the inline pair) is not confirmed.
- Whether a swap with word 5 made safe (right shape) would add the second player.

