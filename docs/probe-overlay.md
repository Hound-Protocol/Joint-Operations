# Probe overlay: in-game HUD design

Author: TrueMan, with Claude (AI agent) · Date: 2026-12-05 · Status: **Design locked, build not started** (needs a green light; comes after the Probe 7 order is settled)

The probe overlay is what testers see on the game screen while a probe runs: the current step, the verdicts, the processor watch and the controls. It replaces the plain link window text with something that sits with MGSV's own HUD instead of on top of it. Our own shapes, colours, fonts and sounds; no game art, icons, fonts or logos.

A clickable preview with the real sounds was made during design (private, kept by TrueMan).

## 1. Rules
- **Never cover the game's HUD.** Every element stays out of the zones in section 2.
- **Quiet by default.** Nothing moves or plays when nothing changes.
- **Cheap.** Flat boxes and text the loader already draws; no images, shaders or particles.
- **Observation only.** The overlay reads and draws; it never touches game memory or game timing.

## 2. Screen layout (1080p reference)
Sizes are in pixels at 1920×1080 and scale with screen height (1440p ×1.33, 4K ×2). Edge margin is 48 px on every side.

Game zones to keep clear, measured from an in-game screenshot:

| Game element | Zone (x, y, width, height) |
|---|---|
| Small icon, top left | 461, 108, 50, 50 |
| Tape player bar and time; loading spinner | 1382, 60, 511, 44 |
| Weapon box and ammo | 1565, 842, 328, 142 |
| Subtitles | 480, 900, 960, 110 |
| Reticle, threat indicators, markers | 660, 300, 600, 480 |

Our elements:

| Element | Position | Size | Content |
|---|---|---|---|
| Prompt panel | Top centre, y 150 | about 300 wide | Probe name, step (13/18), what to do, timer, write and read bars |
| Verdict panel | Left, x 48, y 240 | about 180 wide | Up to 5 verdict rows |
| Event log | Under the verdict panel, 10 px gap | auto | Up to 3 lines |
| Controls | Right, 48 from the edge, y 300 | about 170 wide | Key list (section 5) |
| Version | Bottom left, 48 / 40 | text only | `JO 0.5.0` |

The verdict panel and the event log are one column: the log's position comes from the panel's height, so they never overlap.

Still to check: the game's notification log (Fulton, task complete) may sit on the left. If it meets our left column, the column moves up to the icon's row.

## 3. Look
| Part | Value |
|---|---|
| Panel backing | Black-green `rgba(6,10,9,0.38)`; controls `0.28`. Opacity is a setting (section 7) |
| Panel border | 1 px, white at 28% |
| Corners | Top-left and bottom-right cut at 45°, 6 px |
| Header tab | Solid off-white at 75% with dark text, 12 px, letter spacing 2 px |
| Main text | Off-white `#E9ECE6` at 88%, 1 px dark shadow |
| Attention | Amber `#F2C14E`, with a soft 5 px glow. The only colour that glows |
| Failure | Soft red `#F0786E` |
| Waiting, unused | White at 40% |
| Bars | 10 blocks, 3 px high, 2 px gaps |
| Fonts | Barlow Semi Condensed (labels), JetBrains Mono (numbers, keys). Both already in the loader, SIL OFL 1.1 |
| Text sizes | Prompt 17, timer 18, verdicts 13, log and controls 14, tabs 12, small labels 11 |

State is shown by shape as well as colour: ■ done, □ waiting.

## 4. Behaviour
- **Loading screens:** hidden completely.
- **Probe running:** shown. The verdict panel fades out about 5 s after every verdict is OK.
- **Event log:** a line fades about 6 s after it appears; at most 3 lines.
- **Controls:** shown for about 8 s when a probe starts or the overlay comes back, then shrinks to one line: `F7 hide`.
- **Alert and reflex:** the overlay dims. This needs the game's alert state, which a probe has not found yet; until then F7 is the answer.
- **F7:** hides and shows the whole overlay.

## 5. Controls
| Key | Action | Status |
|---|---|---|
| F11 (pad: Back+Start 2 s) | Run the guided routine | Exists |
| F10 (or Ctrl+Alt+M) | Drop a marker | Exists |
| F9 | Link test | Exists |
| F8 | Show the position live | Exists |
| F7 | Hide or show the overlay | New |

F7 is not bound in MGSV's default PC controls, and the loader reads keys only while the game window is in front. A player who has bound F7 in the game's Key Assignments menu would trigger both; the loader's ini will allow another key. A pad combination for hiding is an open question.

## 6. Animation
All animation runs on the wall clock, not the frame count, so it looks the same at any frame rate and never depends on game timing. `hud_motion=0` makes every change instant.

| Animation | When | Length | What changes |
|---|---|---|---|
| Boot-up | Probe starts | about 0.6 s | Panel width opens from the left with a bright edge; contents fade in. Panels start 130 ms apart |
| Text decode | New label | 0.25–0.4 s | Random characters settle into the real text, left to right |
| Rows in | After boot-up | 70 ms apart | Each row slides 6 px and fades in |
| Bars fill | Progress | 45 ms per block | One block lights at a time |
| Verdict lands | Check passes or fails | 0.7 s | White (or red) flash under the row fades; the value decodes |
| Log line | New event | 0.3 s | Slides in; older lines dim |
| Shut down | Probe ends or F7 | about 0.3 s | Panel squeezes to a line, then shrinks and fades |
| Wait pulse | While waiting | Loops, 1.2 s | Transparency only; stops when nothing waits |

## 7. Sounds
Played with the loader's existing method (Windows `PlaySound` from memory, asynchronous). `sound=0` in `[overlay]` of `jointops.ini` mutes all of them.

| Event | File | Notes |
|---|---|---|
| Boot-up | `boot.wav` | New |
| Next step, prompt changes | `step.wav` | Existing |
| Text decode | `decode.wav` | New; half volume, once per event, never per label |
| Verdict OK | `done.wav` | Existing (Workbench); new in game |
| Verdict failed, do it again | `redo.wav` | Existing |
| Position found | `connected.wav` | Shared with link connected until a lock-on sound is chosen |
| Probe complete | `complete.wav` | New |
| Busy guard (watch stopped early) | `warning.wav` | New |
| Watch not taken, errors | `failed.wav` | Existing |
| Marker | `marker.wav` | Existing |
| Link searching (every 2 s) | `search.wav` | New; replaces `tick.wav` |
| Shut down | `shutdown.wav` | New |
| Rows, bar blocks, log lines | none | Too frequent |

New sources (Pixabay Content License, added to `native/loader/assets/README.md` and `THIRD_PARTY_NOTICES.md` with the build): rescopicsound *window open small* (230486) and *pop-up small* (230480); freesound_community *sonar ping* (95840) and *digital noise* (56746); juniorsoundays *UI Sound 85* (527871) and *UI Sound 133* (540442). Treated like the others: silence trimmed, mono 48 kHz 16-bit WAV, levelled; longer files trimmed with a fade (sonar to 1.4 s so it fits the 2 s ping, digital noise to a 0.35 s slice).

## 8. Settings
In `JointOps\jointops.ini`, section `[overlay]`:

| Key | Default | Meaning |
|---|---|---|
| `show` | 1 | 0 hides the overlay (exists) |
| `sound` | 1 | 0 mutes the sounds (exists) |
| `hud_motion` | 1 | 0 turns animation off |
| `hud_opacity` | 38 | Panel backing, percent |
| `hud_hide_key` | F7 | Key that hides the overlay |

## 9. Open questions
1. Lock-on sound for position found, so it stops sharing `connected.wav`.
2. Text height against the game's own lettering: needs a full-resolution 1080p screenshot.
3. The game's notification log against our left column: needs a screenshot right after a Fulton.
4. Detecting alert and reflex for dimming: needs probe data.
5. Backing opacity on bright decks: testers try 38% and report.
6. A pad combination for hiding.

## 10. Build order
1. Drawing: panels, text, bars, layout and scaling, F7.
2. Animation set and `hud_motion`.
3. Sounds into `assets/`, the README and the notices.
4. Settings in `jointops.ini`.
5. Workbench tester notes and `TESTERS.txt`: how the overlay looks and the F7 key.
