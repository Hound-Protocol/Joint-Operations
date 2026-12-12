# 0024: Spotter, cinematic tools for players
Status: Accepted · Date: 2026-12-05 · Deciders: project lead

## Context
Players make videos and screenshots of MGSV, and a multiplayer session is worth filming. The game has no photo mode or free camera. Our work already leads to what such tools need: the probes are finding the camera, and Packline sends every player's movement as small snapshots, which can be saved and played back.

ADR 0001 sets our scope as a multiplayer mod. Cinematic tools are an addition to that scope, so they get their own record.

## Decision
1. **Spotter** is the name of Joint Operations' cinematic tools. Design: [spotter.md](../spotter.md).
2. **In scope, three tiers:**
   - **Basics:** hide the HUD, free camera, field of view, time of day and weather.
   - **Directing:** camera paths with keyframes, slow motion and pause with the free camera, depth of field.
   - **Multiplayer:** record and replay a session, and a director slot (a player who joins only as a camera operator).
3. **Out of scope:** posing characters, choosing animations, placing extra soldiers or objects.
4. **After the first playable Bronze release.** Spotter is built once the multiplayer core works. One thing is done now: Packline is designed so its stream can be recorded.
5. **Same rules as the rest of the mod:** the first writes into the game (camera control) need their own green light like Probe 7 (ADR 0023); clean room for anything other mods do (HP-POL-003); offline only, nothing touches Konami's online services.

## Consequences
- The camera findings from the probes serve two goals: the second player's view and Spotter.
- Packline gets one requirement: a session's stream can be saved to a file and played back.
- Spotter is later-phase work after the first playable Bronze release; it does not delay Bronze 1.

## Alternatives considered
- **No cinematic tools:** less work, but leaves out a feature players ask for, which costs us little once Packline and camera control exist.
- **Full machinima suite (posing, animation choice, spawning):** needs deep knowledge of animation and spawn code; rejected for now.
