# HUD Workbench

The place to design, review and change the in-game HUD without starting the game. It renders every HUD panel with the
loader's own drawing code (`native/loader/jo_hud.h`, `ov_render.h`), so what you see is what the game will draw.
No Windows, no game, no Steam.

## Use it
```bash
bash tools/hud-workbench/render.sh /tmp/hud-workbench 1920 1080     # needs g++ and Python with Pillow
# then open /tmp/hud-workbench/index.html in a browser
bash tools/hud-workbench/render.sh /tmp/hud-720 1280 720            # another size: the HUD scales with the game's height
bash tools/hud-workbench/render.sh /tmp/hud-shot 1920 1080 my-screenshot.png   # over a screenshot of your own (never committed)
```
The sample values are made up. The background is a placeholder pattern.

## Checks
`python3 tools/hud-workbench/check.py <out dir>` after `render.sh` compares every scene with `golden.json` (pixel hashes) and checks every scene has a description. When you change the look on purpose, run it with `--update` and commit `golden.json`. Open items of the latest audit: `AUDIT.md`.

## The simulator
`python3 tools/hud-workbench/simulator.py hud-simulator.html` (also written by `render.sh`) builds one HTML file you open in any browser. Buttons and keys play the Bronze HUD: pairing, partner events, faults, partner position, chat, pins, hide panels. It is a mock of the design in `simulator.template.html`; it does not run the loader's code, so change the design in `jo_hud.h` first and mirror it there.

### The Silver simulator (DDT base)
`python3 tools/hud-workbench/simulator.py --silver hud-simulator-silver.html` builds the page for the Silver HUD: the status line (compact and full), up to three toasts, an optional SYNC panel fed by what the DDT link really publishes (state, route, ping, jitter, loss, build, peer, world pairing, save transfer), the real sentences of `ddt/native/coop_hud.cpp` and `coop_reason_text.cpp`, and a sound for each event (the loader's own, already licensed sound files). It also previews the partner chat (T opens, Enter sends, Esc closes; the Bronze chat on the Silver look). It is a design preview: the look, the panel rows and the sound map are proposals until the lead approves them; the loader does not use them yet. The page also previews the partner marker (the DDT "name tag", `ddt/docs/partner-nametag.md`): the same rules (full opacity to 40 m, 40% from 150 m, hidden beyond 300 m, height by stance, green while you aim at him, names cut at 24 characters, the same hide reasons) in the Silver look, plus a distance readout that is a proposal. SNAPSHOTS, DESYNC, FRAME and PLAYERS of the Bronze panel are not shown because the DDT link does not publish them.

## Change something
| I want to | Edit |
|---|---|
| Change how a panel looks (spacing, colours, fonts, animation) | `native/loader/jo_hud.h` |
| Change which keys the controls panel lists | `kHudKeys` (probe list) and `kHudKeysBronze` (Bronze list) in `jo_hud.h` |
| Add or change a scene (the content a panel shows) | the scene list and `if (n == "...")` blocks in `tools/overlay_preview/hud_preview.cpp` |
| Describe a scene in the gallery | `tools/hud-workbench/scenes.json` |
| Check sizes and fit on small and tall screens | `native/loader/test/hud_layout_test.cpp` (run `bash native/loader/test/run.sh`) |

Rules (CLAUDE.md, site and mod): the look is fixed unless the lead asks; no Konami fonts or assets (fonts here are OFL);
no generative-AI art; screenshots of the game stay on your PC.

## How the pieces fit
- `jo_hud.h` only paints. It turns a small struct (`HudBanner`, `HudPrompt`, `HudLeft`, `HudRight`, `HudSplash`) into a picture.
- `loader.cpp` fills those structs from live state (link, Packline session, counters) and shows each picture in its own
  small layered window. This is the part only the game can run.
- `hud_preview.cpp` fills the same structs with sample values and saves the pictures; `hud_compose.py` lays them on a
  background the way the game would.

## State (Dec 11 2026)
- **Bronze design (S6):** five scenes: `bronze-banner`, `bronze-alone`, `bronze-session`, `bronze-trouble`, `bronze-refused`,
  plus the short Bronze key list. **Design only: `loader.cpp` does not use it yet.**
- **Left column "SYNC":** SLOT, PROTOCOL, LINK, PING, LOSS, JITTER, SNAPSHOTS, DESYNC, FRAME, PLAYERS.
- **Top panel "SESSION":** headline (TWO PLAYERS, WAITING FOR PARTNER, LINK TROUBLE, REFUSED), session timer, SNAP and LINK bars.
- **Controls:** F9 pair and cancel, F10 analysis marker, F6 reset counters, Pin Y, Chat T, F7 hide.
- **Short log text:** the log line clips at the panel edge, so the loader must use short messages ("Refused: update to Packline 2"),
  not the full REFUSE text.

## Open points (the lead decides)
1. The approved HUD reference named in the Bronze work order is not in the repo. Until it is supplied, this follows the S6 text and the current style.
2. S6 says to remove the partner marker. It stays until a second body exists, because it is how a test shows the partner.
3. Which probe panels stay behind a tester setting (off by default) and which go.
4. Which game values feed FRAME and SNAPSHOTS in the loader (the loader already counts both).

## Next steps
1. Lead reviews the five Bronze scenes.
2. Wire the Bronze panels in `loader.cpp` behind `[hud] style=bronze`, then make it the default.
3. Remove the probe panels (S6), keep the preview scenes for reference until then.

Fonts in `fonts/` (Share Tech Mono, Barlow Semi Condensed) are OFL; licence texts are next to them.
