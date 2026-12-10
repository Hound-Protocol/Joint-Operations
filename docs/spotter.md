# Spotter: cinematic tools

Author: TrueMan, with Claude (AI agent) · Date: 2026-12-05 · Status: **Design, built after the first playable Bronze release** ([ADR 0024](decisions/0024-spotter-cinematic-tools.md))

Spotter lets players film and photograph MGSV: a free camera, control over time and weather, smooth camera moves, and replays of whole multiplayer sessions. A sniper's spotter watches the field and frames the shot; this is that role for video makers.

## 1. Who it is for
- **Video makers:** trailers, montages, cinematic shots of missions.
- **Screenshot takers:** a clean frame with no HUD, at the right moment and angle.
- **Squads:** watch back a session, or have one friend film while the others play.

## 2. Features
### Tier 1: Basics
| Feature | What the player gets |
|---|---|
| Hide HUD | A clean picture, with one key |
| Free camera | Detach the camera and fly anywhere; speed control; the game keeps running |
| Field of view | Wide to telephoto |
| Time of day | Set the clock, or stop it |
| Weather | Pick clear, cloudy, rain, sandstorm, fog |

### Tier 2: Directing
| Feature | What the player gets |
|---|---|
| Camera paths | Place keyframes (position, direction, field of view); Spotter plays a smooth move through them; save and load paths |
| Follow and orbit | Lock the camera on a player or a point and circle it |
| Slow motion and pause | Slow the whole game or freeze it, then fly the free camera around the frozen moment |
| Depth of field | Focus distance and blur strength |

### Tier 3: Multiplayer
| Feature | What the player gets |
|---|---|
| Record a session | Save the session's Packline stream to a file while playing |
| Replay | Play a recording back offline: players move as they did, with a free camera, pause, speed and camera paths |
| Director slot | Join a session as a camera operator: invisible, not counted by the enemy AI, free camera and follow/orbit on any player |

Out of scope (ADR 0024): posing characters, choosing animations, placing soldiers or objects.

## 3. Controls
- **Keyboard:** one key opens the Spotter panel (to be chosen; not F8 to F12, which the probes use). In free camera: WASD to move, mouse to look, Shift and Ctrl for speed, Q and E for up and down, mouse wheel for field of view.
- **Controller:** sticks to move and look, bumpers for up and down, triggers for speed.
- **Panel:** a small in-game window in the style of the probe window: tabs for Camera, Time, Weather, Paths, Replay.

## 4. How it works
| Feature | Approach | Depends on |
|---|---|---|
| Hide HUD, time, weather | The game's own Lua controls where they exist | Finding those controls in the exe (Ghidra) |
| Free camera, field of view | Our code sets the camera's position and direction each frame, in place of the game's | The camera found and confirmed (Probe 6-2A watches its candidates), then writing to it (its own green light) |
| Camera paths | Smooth curves through keyframes, played at a steady speed; saved as a small text file | Free camera |
| Slow motion, pause | The game's own time speed (the engine already slows time for Reflex mode) | Finding the time-speed control |
| Depth of field | The engine's own depth of field, used in cutscenes | Finding its settings; may be the last Tier 2 item |
| Record | Every Packline message received or sent, with its session tick, written to a file | Packline |
| Replay | The file fed back in as if it came from the network; other players are shown the same way as live | Packline and remote players working |
| Director slot | A Packline player type with no character: it receives everything and sends only its camera | Packline, and the host keeping the enemy AI blind to it |

### Recording format
- One file per session: a short header (Packline version, game build, map, date, players by slot, never full Steam IDs), then the messages in order with their ticks.
- Size: about the same as the session's network traffic, so roughly 1 to 5 MB a minute for a full session; a squad of four far less.
- A recording made by any player shows the whole session as that player received it.

## 5. Multiplayer rules
- The director slot counts as a player slot (up to 16), so the host decides whether to allow one.
- The director is never seen, heard or targeted. Other players see a small camera icon on the map so they know someone is filming.
- Slow motion and pause work only in replays and solo play, never in a live multiplayer session (they would stop everyone).

## 6. Risks and open questions
- **Camera control:** the game may set the camera from several places each frame; we may need to take over at the right point in its code.
- **Free camera and streaming:** the world loads around the player; flying far away may show empty or low-detail areas.
- **Time controls:** does the Reflex-mode slow-down affect everything (sound, physics, AI) evenly?
- **Replays across game updates:** recordings name the Packline and game build; an old recording may not play after a change.
- **Enemy AI in replays:** a replay shows enemies as recorded, not a re-run of their AI.

## 7. Build order
1. **Now:** Packline keeps the stream recordable (done in the spec, section 9).
2. **During the probes:** find the camera (6-2A), the time speed, the HUD switch, the weather and clock controls (Ghidra).
3. **After the first playable Bronze release, Tier 1:** hide HUD, free camera, field of view, time and weather.
4. **Tier 2:** camera paths, follow and orbit, slow motion and pause, depth of field.
5. **Tier 3:** record, replay, director slot.
