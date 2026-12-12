# Probe Overlay — Historical In-game HUD Reference

Author: TrueMan, with Claude (AI agent) · Date: 2026-12-05 · Status: Retired; historical reference only. Bronze 1 uses the current loader and Workbench design in the [Bronze work order](work-orders/bronze-1a.md). Do not build new Probe overlay features.

Historical status: **Built in loader 0.6.0; tester feedback in 0.6.1** (code: `native/loader/jo_hud.h`, drawing; `loader.cpp`, windows and state)

The probe overlay is what testers see on the game screen: a start-up banner when the game opens, then, while a probe runs, the current step, the verdicts, an event log and the controls. It replaced the link window in loader 0.6.0. It sits with MGSV's own HUD instead of on top of it. Our own shapes, colours, fonts and sounds; no game art, icons, fonts or logos.

Check it without Windows: `tools/overlay_preview/hud.sh <out dir> [width height] [screenshot.png]` draws the loader's real panels in typical moments, over a screenshot of your own (none is kept in the repository).

## 1. Rules
- **Never cover the game's HUD.** Every element stays out of the zones in section 2.
- **Quiet by default.** Nothing moves or plays when nothing changes.
- **Cheap.** Flat boxes and text in small windows of our own; no images apart from our mark, no shaders, no particles.
- **Observation only.** The overlay reads and draws; it never touches game memory or game timing.

## 2. Screen layout (1080p reference)
Sizes are in pixels at 1920×1080 and scale with the game window's height (1440p ×1.33, 4K ×2). Edge margin is 48 px.

Game zones to keep clear, measured from in-game screenshots:

| Game element | Zone (x, y, width, height) |
|---|---|
| Small icon, top left | 461, 108, 50, 50 |
| Tape player bar and time; loading spinner | 1382, 60, 511, 44 |
| Weapon name, box, ammo and its tick gauge | 1350, 810, 543, 180 |
| Subtitles | 480, 900, 960, 110 |
| Reticle, threat indicators, markers | 660, 300, 600, 480 |

Our elements:

| Element | Position | Size | Content |
|---|---|---|---|
| Splash (0.6.1) | Centre of the screen | 520 × 300 | Our mark, JOINT OPERATIONS, the loader's version, a tick gauge; 2.8 s |
| Start-up banner | Top centre, y 20 | 560 wide | Five checks, a status, a tick gauge |
| Prompt panel | Top centre, y 56 | 430 wide | Title tab, step or source, what to do, timer, one line of detail, one or two gauges |
| Verdict column | Left, x 48, y 240, tilted | 250 wide | Steps while the routine runs (6 rows), verdicts after it (9 rows); the event log under it (up to 3 lines) |
| Controls | Right, 48 from the edge, y 240, tilted | 250 wide | Key list, always up (0.6.1); with the HUD hidden, one line: `Show HUD F7` |

The banner and the prompt are both centred on x 960; the two side panels mirror each other. The side panels lean inward toward the player, like the game's weapon box (outer edge nearer, inner edge about 8% smaller).

Still to check: the game's notification log (Fulton, task complete) may sit on the left. If it meets our column, the column moves up.

## 3. Look
| Part | Value |
|---|---|
| Panel backing | `#060A09` at 38% (`hud_opacity`); controls at three quarters of that |
| Frame | 1 px edge at 10% white, and corner brackets: 16 px arms, 2 px, white at 75% |
| Header tab | Off-white at 75% with dark text, 17 px, letter spacing 2 px |
| Main text | `#E9ECE6` at 90%, soft dark shadow |
| Attention | Amber `#F2C14E`, with a faint glow |
| Failure | Soft red `#F0786E`, with a faint glow |
| Good | Soft green `#A0DCA0` |
| Waiting, unused | White at 45% |
| Gauges | Tick marks 2 px wide every 6 px, 11 px high, like the game's ammo gauge |
| Mark | Our Joint Operations mark at 9%, behind the banner and the prompt |
| Fonts | Saira Semi Condensed (labels and titles, since 0.17.1), JetBrains Mono (numbers, keys); both built into the loader, SIL OFL 1.1 |
| Text sizes (em, as in the design) | Headline 25, timer 26, rows 17, log and controls 19, tabs 17, detail 16, gauge labels 14 |

State is shown by shape as well as colour: ■ done or found, □ waiting or none.

## 4. Splash and start-up banner
The splash shows once, as soon as the game window appears: our mark, the name and the loader's version, with the start-up sound, for 2.8 s. Then the banner, once. The checks land one by one (0.38 s apart, each waiting until the loader knows it):

| Check | Shows |
|---|---|
| Loader | Its version |
| Game build | `1.0.15.4`; `WRONG BUILD` in red; `NOT CHECKED` in amber when no hash is pinned |
| Steam | `READY`, or `NOT LOADED` in amber |
| Probe plan | The probe's name (`[plan] probe=` in `probe-plan.ini`), `BUILT-IN` when the file is missing |
| Display | `WINDOWED`, `BORDERLESS`, or `FULLSCREEN` in amber (exclusive fullscreen can hide our windows) |

All in: `READY · F11 TO START`, then it folds away 6 s later (0.6.1; 2.6 s was too short to read). A wrong game build: `STOPPED` in red, and it stays 20 s. F11 or F7 folds it at once.

## 5. Behaviour
- **Probe running** (routine or watch): the prompt, the verdict column and the controls show.
- **Prompt sources, in order:** the writer watch (KEEP WALKING AROUND, WRITE and READ gauges), a notice (NO PARTNER SET, POSITION FOUND…), the routine (step, timer, STEP and ALL gauges; amber to stand, green to move, red for REPEAT THE STEP), the live position (F8), the link test (state, partner, time, TEST gauge).
- **Verdicts** stay 45 s after the routine ends (and while the watch runs); they land one by one.
- **Event log:** a line slides in, older ones dim; each fades after 6 s.
- **Controls:** always up while the HUD is shown (0.6.1). Hidden with F7, everything goes except one line at the same place, `Show HUD F7`, so there is always a way back.
- **Headlines** decode when their words change, not their numbers: `PARTNER 12.3 AWAY` counts without scrambling (0.6.1).
- **Loading screens and alerts:** not detected yet (needs probe data). Until then F7 is the answer; probes do not run during loading.

## 6. Controls
| Key | Action |
|---|---|
| F11 (pad: Back+Start 2 s) | Run the guided routine |
| F10 (or Ctrl+Alt+M) | Analysis marker: marks this moment in the log for us (beep and a line on screen) |
| Ctrl+Alt+Z / X / D / B | Probe 6-2J marker checks: field of view from a pin at the left / right screen edge, distance check, test partner on or off (no link) |
| Ctrl+Alt+N / V | Probe 7: freeze the test partner 20 units ahead (bot on); real lens or manual angle |
| Ctrl+Alt+K | Probe 7: memory diff of the exe data sections; press, change one thing in the game, wait 2 s, press again (`jointops-diff.log`) |
| F9 | Link test; while one runs or searches, F9 cancels it (0.6.1) |
| F8 | Show the position live |
| F7 | Hide or show the HUD |
| F6 | Reset the in-game tests: routine, watch, verdicts, live position and a running link test (0.6.1) |

F7 is not bound in MGSV's default PC controls, and the loader reads keys only while the game window is in front. A player who bound F7 in the game picks another key with `hud_hide_key`. A pad combination for hiding is an open question.

## 7. Animation
All animation runs on the wall clock, so it looks the same at any frame rate and never depends on game timing. `hud_motion=0` makes every change instant.

| Animation | When | Length | What changes |
|---|---|---|---|
| Open | A panel appears | about 0.7 s | Width opens from the left with a bright edge; contents fade in; labels decode |
| Text decode | New headline, row, log line | 0.25–0.4 s | Random symbols settle into the real text, left to right |
| Rows in | After opening | 70 ms apart | Each row slides 6 px and fades in |
| Gauges | Progress | continuous | Tick marks light up |
| Verdict lands | After the routine | 0.7 s, 120 ms apart | A white flash under the row fades |
| Log line | New event | 0.3 s in, 1 s out | Slides in; fades after 5 s |
| Close | Panel no longer needed | 0.32 s | Squeezes to a line, then shrinks and fades |
| Wait pulse | A row marked NOW | 1.2 s loop | Transparency only |

## 8. Sounds
Played with Windows `PlaySound` from memory, asynchronous. It plays one sound at a time, so the quiet decode tick from the design is left out: it would cut the louder sounds short. `sound=0` mutes all of them.

| Event | File |
|---|---|
| Splash | `startup.wav` (0.6.1) |
| F7 shows | `boot.wav` |
| Checks ready | `done.wav` |
| Banner folds, F7 hides, F6 reset, F9 cancel | `shutdown.wav` |
| Routine start, next step | `step.wav` |
| Repeat the step | `redo.wav` |
| Routine complete | `complete.wav` |
| Position found, link connected | `connected.wav` |
| Watch stopped early (busy guard) | `warning.wav` |
| Wrong build, watch not taken, errors | `failed.wav` |
| Marker | `marker.wav` |
| Link searching (every 2 s) | `search.wav` (replaces `tick.wav` in the loader) |

Sources and licences: `native/loader/assets/README.md` and `THIRD_PARTY_NOTICES.md`.

## 9. Settings
In `JointOps\jointops.ini`, section `[overlay]`:

| Key | Default | Meaning |
|---|---|---|
| `show` | 1 | 0 switches the HUD off |
| `sound` | 1 | 0 mutes the sounds |
| `hud_motion` | 1 | 0 turns animation off |
| `hud_opacity` | 38 | Panel backing, percent (0 to 90) |
| `hud_hide_key` | F7 | F1 to F12 |

`corner=` (the old link window's place) no longer does anything.

## 10. How it is drawn
- Six windows of our own (splash, banner, prompt, verdict column, controls, chat): layered, always on top, click-through, never focused, placed on the game window's client area.
- Each picture is painted in software (`jo_hud.h` on `ov_render.h`), then shown with `UpdateLayeredWindow` only when it changed (a checksum of the pixels).
- Up to 60 frames a second while something moves (0.6.1), 10 for a pulse or a gauge, 4 when nothing does; a panel whose picture did not change is not painted again. The pictures are small (about 250 to 560 px wide).
- The tilt and the open and close effects are one resampling pass per panel.
- Known limits: exclusive fullscreen and Gamescope (SteamOS or Bazzite game mode) may hide extra windows; the banner says FULLSCREEN when it can tell.

## 10a. Text that does not fit (0.8.0)
- Every text with a box stays inside it: a little too wide, it shrinks to at most 80% of its size; still too wide, it rolls slowly from right to left (the start shows 1.5 s, it slides 40 px a second at 1080p, the end shows 1.5 s, it fades back), with both edges faded where letters are hidden.
- The headline next to the timer never rolls: it shrinks, then ends in an ellipsis. With `hud_motion=0` nothing rolls: long text ends in an ellipsis.
- A panel whose text rolls is painted 30 times a second while it rolls.

## 10b. Partner chat (0.8.0, Probe 6-2C)
- **Place:** bottom left, above the subtitle line, clear of the weapon box (bottom right) and the controls (top right). Hidden with the rest of the HUD (F7).
- **Open (T):** a CHAT tab with the partner's name and ping (or LINKING…, NOT LINKED · F9), the last 8 rows of messages, a line for who is typing or a hint, and the input line with an amber caret and ENTER SEND · ESC CLOSE.
- **Closed:** new messages show as lines for 10 s, then fade; when they have faded, a tag CHAT · n NEW · T says how many came in.
- **Keys:** T opens, Enter sends and closes (on an empty line: closes), Esc closes and keeps the text (twice within half a second: clears it), Left/Right/Home/End/Backspace/Delete edit, Ctrl+Backspace deletes a word, Up recalls the last message, Ctrl+V pastes, Page Up/Down and the mouse wheel scroll back through the last 50. While open, key presses go to the chat, not the game (a low-level keyboard hook of our own); key releases always pass, and Alt+Tab, Alt+F4 and the Windows key work.
- **Messages:** free text, at most 120 characters, one every 2 s; long messages wrap (up to 4 rows). Each player has their own colour: the session's Steam IDs are sorted, and the n-th player takes the n-th tone of a contrast-ordered list (16 tones, no red or amber). Your own lines say YOU; a message the partner's loader does not confirm within 5 s says NOT DELIVERED. Joined and left show as grey lines.
- **Input block (0.10.0):** while open, the game's raw keyboard and mouse reads return blank data and the pad reads at rest; on Proton the chat also takes window focus and returns it on close. If the key hook is silent for 200 ms, typing falls back to polling the keyboard. `[chat] block_input=0` / `focus=0` switch these off.
- **Network:** channel 10 of the link, reliable; the link stays open up to 4 hours for chat. Older loaders never read channel 10.
- **Privacy:** chat text is never written to the log or the report, only counts. `[chat] enabled=0` in `jointops.ini` switches it off.
- **Preview without Windows:** `tools/overlay_preview/chat.sh`.

## 11. Open questions
1. Lock-on sound for position found, so it stops sharing `connected.wav` with link connected.
2. The game's notification log against our left column: needs a screenshot right after a Fulton.
3. Detecting loading screens, alert and reflex: needs probe data.
4. Backing opacity on bright decks: testers try 38% and report.
5. A pad combination for hiding.
