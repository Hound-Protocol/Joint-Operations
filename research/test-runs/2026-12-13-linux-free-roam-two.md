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

