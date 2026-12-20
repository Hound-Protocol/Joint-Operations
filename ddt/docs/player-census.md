# Player census (lab only)

**Status: built, NOT run in game.** Added 2026-12-19. This is a read-only look at the player manager. It is the first step of the four-player test. It does not make a third or fourth player appear.

## Why

Only two players have ever been shown to work (CONFIRMED). The manager object behind the partner body keeps small arrays with room for four entries (OBSERVED in the contract and in DDT's player notes). We do not know if entries 2 and 3 hold real data in Silver, or if they are empty memory (UNKNOWN). This census answers that one question before any code tries to realize a third body.

## How to switch it on

Lab mode only. It is forced off in play mode, like every `debug_*` key.

```ini
debug_player_census=1
```

Use the usual lab safety: offline, redirected saves, a backup first, and the loader hash gate. Running a labelled block is the lead's "go".

## What it logs

`script-observer.log` gets one line per change, at most 48 lines per mission, then `partner_player_census=capped; limit=48`.

```
partner_player_census=ok; count=N; realized=N; local=N; flags=0x........; ids=....,....,....,....; pool=..,..,..,..; parts=..,..,..,..; q170_194_198=0x..,0x..,0x..
partner_player_census=refused; reason=<name>
```

| Field | Meaning |
|---|---|
| `count`, `realized` | manager total and realized counts |
| `local` | local index |
| `ids`, `pool`, `parts` | up to 16 entries each (4 when only four are readable); `?` when the array could not be read |
| `q170_194_198` | the existence mask and the two realize bit words; `?` when unreadable |

No addresses, offsets or field layouts are printed (ADR 0038). Offsets stay in the contract header and the private lab repository.

## How to read the result (INFERRED rules)

| What you see | What it suggests |
|---|---|
| `count=2` and entries 2, 3 empty (`ffff`/`ff`/`00`) | Silver does not allocate a third slot with this package. Stage A must change how the package is selected. |
| `count=4` and entries 2, 3 filled | The player package loaded. Stage C (realize index 2) can be designed. |
| entries 2, 3 hold odd values at `count=2` | They may be unallocated memory. Do not read anything into them. |

## What it never does

- No writes, no game calls, no hooks. It uses the same guarded reads as the partner state.
- It refuses when the player object is absent, the vtable differs, the online bit is set, or a sync object exists.
- It does not change the partner driver. The driver still refuses unless the count is 2, so it stays inert at count 4.
- It never touches Konami's online services.

## Tests

`tests/partner_player_census_tests.cpp` (synthetic player object in this process) and `TestFourSlotCensus` in `tests/partner_driver_tests.cpp` (off by default, one line per change, refusal line, cap). Windows CI runs them. The author's Linux host could not run them (wine was broken); they were only syntax-checked there.
