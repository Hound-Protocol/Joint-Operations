# Route scan, Bazzite (Linux, Proton), 2026-12-12

Build 1.0.15.4, loader 0.20.0, `[bronze] route_scan=1`. One run, free roam, standing still. Read only: nothing in the game was changed.

- CONFIRMED: the scan ran at 60 s and wrote 83 lines.
- OBSERVED: both fixed pointers lead to the same object with a valid position at +0x60; 52 other heap objects share its class table.
- INFERRED (static work, not yet run-time proven): that class table belongs to the engine's Camera, so the scan's "player object" is a camera, and its "other player-like objects" are cameras. Earlier route-scan conclusions that rely on it need a re-check.
- UNKNOWN: where the Player2 manager sits in memory. The manager probe (`[bronze] manager_probe=1`) is the read-only way to find out.

Nothing here is a game file or derived from one: counts and exe offsets only.
