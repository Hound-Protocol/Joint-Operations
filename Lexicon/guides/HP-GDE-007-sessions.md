# Sessions Guide: Hosting, Joining and Synchronization
Code: HP-GDE-007 · Version 1.2 · Effective 2026-12-16 · Owner: Development · For: players

Code: HP-GDE-007 · Version 1.2 · Effective 2026-12-16 · Owner: Development · For: players

This guide describes the current Silver 1 beta session flow. Joint Operations currently supports a two-player baseline in Mother Base, Afghanistan free roam and Africa free roam. The [current status](../current-status.md) records the capability boundaries.

## Host and guest

- One player hosts; one player joins.
- Both players run their own MGSV installation and their own game process.
- The current connection uses Steam Networking Messages / Steam relay. Keep Steam running; manual port forwarding is not required.
- Both players must use the same compatible Joint Operations release and supported MGSV build.
- Host migration and larger session sizes are not implemented or demonstrated.

## Hosting

1. Open the Joint Operations launcher.
2. Choose **Play → Host → Host game**.
3. The launcher starts MGSV and copies a new join code to the clipboard.
4. Send the code to your partner, or use the Steam overlay to invite them after entering the game.
5. Continue into Mother Base or supported free roam. The host plays Snake.

## Joining

1. Open the launcher and choose **Play → Join**.
2. Select your supported guest character.
3. Paste the host's current join code and choose **Join game**, or enable **Wait for a Steam invite** and accept the invitation through Steam.
4. Choose **Continue** in MGSV.
5. Meet the host in the same supported area. If the guest's co-op save cannot reach the host's supported scene, use the title-screen save-handoff flow described in the release instructions.

The join code is regenerated for each hosted session. Do not reuse an old code after the host restarts hosting.

## Supported areas and progress

Co-op pairing is available in:
- Mother Base (30050);
- Afghanistan free roam (30010);
- Africa free roam (30020).

Both game copies must be in a compatible supported scene. The hospital opening, story missions, side ops and cutscenes are not generally co-op. A browser-based public Session Browser or production lobby is not available yet.

The mod maintains a separate co-op save copy. A supported save handoff can align the joiner's progress to the host at the title screen, then restart the joiner's game once. Normal single-player saves are kept separate. Back up saves before testing and follow the current release notes.

## What is synchronized?

The current runtime shares selected player movement/actions, session events and world facts. The inherited world-sync design uses host commitment for key shared outcomes such as enemy life-state transitions, alert escalations, clock and weather. It also contains travel/progress, checkpoint, supply, Fulton and vehicle-related flows.

This is not a fully centralized simulation:
- each PC still runs its local game and local enemy AI/perception;
- enemy animation, perception and some movement can differ;
- not every vehicle, companion, mission objective or world object is synchronized;
- some advanced features are gated or supported by lab/hidden-worker evidence rather than a complete live acceptance matrix.

Do not assume that a single synchronized event means every consequence and animation is identical on both PCs. The [world-sync design](../../ddt/docs/world-sync-design.md) and [protocol record](../../ddt/docs/world-sync-protocol.md) describe the implementation and its limitations.

## Connection and recovery

Keep the launcher open for partner status and diagnostic collection. If the connection drops, record what both screens show, whether the host continues, how the guest recovers and whether either player must restart. Host migration is not available; do not claim that a guest can take over the session.

For a useful report, include:
- both players' Joint Operations and MGSV versions;
- operating system and Proton version, if applicable;
- area and activity when the issue occurred;
- approximate session duration and displayed latency;
- whether the issue affected the host, guest or both;
- logs collected from both PCs, with personal identifiers removed.

## Detection and enemy behaviour

The synchronization model shares selected alert escalation and outcome information. Each copy still runs its own enemy perception and AI, so it is not accurate to promise that guards see, target or react to both players identically. Improvements to this behaviour are part of Priority 1 work.

## Platform note

Windows is the current gameplay validation path. Silver 1-F includes a native Linux launcher, but real desktop installation and Linux/Proton gameplay acceptance remain outstanding. See the [Linux and Proton guide](HP-GDE-002-linux-proton.md).
