# Manager probe with observer hooks, Bazzite (Linux, Proton), 2026-12-13 (run E2)

Build 1.0.15.4, loader 0.20.0 (DLL sha256 prefix 30282fff968248f7, the thunk build). Settings: `[hooks] observe=1` (T1 and T2) and `[bronze] manager_probe=1`. One run of about 2 minutes 10 seconds: title, free roam, back to the helicopter, quit. Read only: nothing in the game was changed.

## Health
- CONFIRMED: the game started, reached free roam and closed normally. The loader logged "0 faults". Chunk #115 (the old hang point) passed. 192 chunks logged.
- CONFIRMED: controller reads stayed at about 60 a second with no stalls.
- Note: a quick `grep` in the collection block counted 21 "faults" by matching the words "fault" and "exception". They are thread-naming lines and "0 faults" lines. The log's own count is 0.

## What the manager probe saw, next to the T1 setups
Probe times are counted from the probe start (60 s after game start, 03:16:53 UTC). The match with the setup times is by calculation from that start, so treat it as INFERRED to within a few seconds.

| Probe time | Clock (UTC) | Last T1 setup before it | Manager total / realized | Extra slot | Flags |
|---|---|---|---|---|---|
| +0:00 | 03:16:53 | #1 two_players (03:16:30) | 2 / 2, two elements | 1 | 0x3E487 |
| +0:10 | 03:17:03 | between loads | callback check failed, probe read nothing | n/a | n/a |
| +0:15 | 03:17:08 | #2 single_player (03:17:04) | 1 / 1, one element | 0 | 0x18487 |
| +1:50 | 03:18:43 | #2 (heli load just starting) | 1 / 1 | 0 | 0x18CA5 |
| +1:55 | 03:18:48 | #3 two_players (03:18:44) | 2 / 2 | 1 | 0x3E4A5 |
| +2:05 | 03:18:58 | #3 | 2 / 2 | 1 | 0x3E487 |

- OBSERVED: the manager's declared player count follows the package that was loaded last. Single-player package gives 1/1. Two-players package gives 2/2, with two elements, an extra slot and ids 0 and 1 "realized".
- OBSERVED: the flag word differs between the two states by bits 13, 14 and 17 (0x3E487 against 0x18487). Our earlier static work named bits 13 and 14 for the two-player package, so this is the first live sighting.
- OBSERVED: `S_IS_ONLINE` stayed 0 throughout. `S_IS_NO_TIME_ELAPSE_MISSION` was 1 in the two-player scenes and 0 in free roam. UNKNOWN whether that byte is a cause or a side effect.
- OBSERVED: the probe stop "callback address does not match" at +0:10 was one sample taken in the middle of a load. The next sample (5 s later) read the manager normally. Earlier guess "the manager may not exist in free roam" is REFUTED: it exists and reads 1/1 there.
- INFERRED (three package events, three manager states): the player count is set by which player package the mission load picks. For free roam to hold two players, the free-roam load must end with the two-players package (or an equal count). This is layer 1 of the theory in `research/more-than-two-players-theory.md`.
- UNKNOWN: whether a second body is visible or usable in the helicopter or title scenes, where the manager already says 2/2. UNKNOWN: whether the free-roam scripts accept the two-players package.

## Small findings
- The loader prints `private 117440455 MB` in its memory line. The unit is wrong (cosmetic, from before this work).
- The player-object probe (probe6) finds a position at +0x2ba04a8 about 40 s after start; the route-scan record of 2026-12-12 already notes that this object is the camera.

Nothing here is a game file or derived from one: counts, flag bits, package names and exe offsets only. Steam IDs in the raw logs are masked by the loader.
