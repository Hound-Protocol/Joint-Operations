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

