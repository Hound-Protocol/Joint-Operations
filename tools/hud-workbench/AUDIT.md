# HUD audit (Dec 11 2026)

Done in the Workbench and `jo_hud.h` (design only, loader unchanged):

| Area | Change |
|---|---|
| Code | One `hudSigStyle` helper replaces five copies of the same signature tail. |
| Code | Design tokens (`kTypeSm/Md/Lg`, `kPadB`, `kGapB`, `kLineMd`, `kHintH`) for every new Bronze element. |
| Code | `check.py`: golden-picture check of every scene, and a check that every scene has a description. |
| Visual | Prompt logo watermark fainter (.09 to .06) now that the title is centred. |
| Visual | Error strip text sized from the tokens; sample texts shortened so nothing wraps to an orphan word. |
| Flow | The error strip and the log line no longer say the same thing (desync, refused, link lost: strip only). |
| Flow | Simulator: pairing shows stages (searching, then found and waiting), "Recovered" line when a fault clears, loss ends by itself, CONTROLS fades after 20 s linked. |

Needs the lead's go (not started):

1. Wire the Bronze HUD into `loader.cpp` behind `[hud] style=bronze`, fed from one session-state object instead of about 18 HUD globals.
2. Remove the probe panels and the probe key list (S6), then drop the `bronze` flag.
3. Split `jo_hud.h` (layout, drawing, animation) once the probe code is gone.
4. Apply the tokens to the older panels (changes their pixel layout).
5. Sounds for desync, loss, link lost and partner left (the simulator borrows existing ones).
6. Move chat from link channel 10 into a Packline lane (wire change, ADR 0031).
