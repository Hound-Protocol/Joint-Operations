# Settings block of the player-instance setup, Bazzite (Linux, Proton), 2026-12-13 (runs E2b and E2c)

Build 1.0.15.4, loader 0.20.0, `[hooks] observe=1`, `manager_probe=0`. Read only: the loader changed nothing in the game. E2b used DLL prefix 5859633b55dc24ae, E2c used 2c8e877315a21b4e. Both runs closed normally with "0 faults".

## Setups in the E2c run (UTC)
| # | Time | Package | Block size | Before it |
|---|---|---|---|---|
| 1 | 04:11:23 | two_players | 1126400 | title, heli scripts |
| 2 | 04:12:22 | single_player | 563200 | free roam f30010 scripts |
| 3 | 04:14:43 | single_player | 563200 | quest and trap scripts, no full free-roam load |
| 4 | 04:14:56 | two_players | 1126400 | heli scripts |
| 5 | 04:15:41 | two_players | 1126400 | no script load between #4 and #5 |

## OBSERVED
- The settings block has 12 words. Word 0 leads to a holder object, whose first word is the pointer to the package text (the "name layout 2" in the log).
- Word 1 is the block size as a plain number. Words 3 and 5 are `pair 2 2` in every two-players call and pointers to read-only zeros in every single-player call. Word 2 and word 8 (exe+0x2174CE0) are the same in all five calls. Words 4, 6 and 9 point to per-call heap objects.
- The settings block, the holder and the package text are writable in all five calls. The text is not inside the game image.
- The package text is a different object (different address) in every call, also for repeated calls with the same package.
- Setups can repeat without a script load (#4 and #5).

## INFERRED
- The 16 bytes before the text look like heap-allocator header bytes, so the text is probably a plain buffer.
- The two-players path (60 characters) is shorter than the single-player path (62), so an in-place overwrite fits. Not tested; the real length is logged from E2d on.
- The holder's two values after the text pointer are not small numbers and not readable pointers. They may be path hashes. E2d tests this.

## UNKNOWN
- Whether the engine reads the text or a hash, and what words 4, 6, 9 and the `pair 2 2` words mean.
- Whether a swapped free-roam setup would give two players, one, or crash.


## E2d: holder hash test (DLL prefix 91ed972e5fc278fa, run 14:23 to 14:32 UTC, 0 faults)
| # | Time | Package | Holder text length |
|---|---|---|---|
| 1 | 14:24:09 | two_players | 60 |
| 2 | 14:25:51 | single_player | 62 |
| 3 | 14:28:33 | two_players | 60 |
| 4 | 14:29:22 | single_player | 62 |
| 5 | 14:31:07 | two_players | 60 |
| 6 | 14:31:35 | two_players | 60 (no script load since #5) |

### OBSERVED (E2d)
- The terminator was found in all 6 calls. The real path lengths are 60 (two players) and 62 (single player).
- Holder word 2 equals the previous call with the same package in all 4 comparisons and differs from the other package every time. It is a large number, not a pointer.
- Holder word 1 reads as `pair 60 ...` or `num 60` for two players, differs between packages, and is "other" in some calls.

### INFERRED (E2d)
- The holder is {text pointer, text length (low half of word 1), path hash (word 2)}. The upper half of word 1 looks like noise.
- A swap must change text, length and hash together. The hash can be copied by value from an earlier two-players call.

### UNKNOWN (E2d)
- Whether the engine uses the text or the hash, what words 4, 6, 7 and 9 mean, and whether a free-roam load survives the two-players package. E3a (`[hooks] free_roam_two=1`) is the first test of this.
## Not tested
- No game state was changed. Host tests do not count as live proof.
