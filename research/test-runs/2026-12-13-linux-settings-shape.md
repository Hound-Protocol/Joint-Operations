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

## Not tested
- No game state was changed. Host tests do not count as live proof.
