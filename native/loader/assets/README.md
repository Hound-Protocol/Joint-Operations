# Loader assets

Built into `dinput8.dll` by `../assets.S`, and some into the Workbench (`workbench/src/sound.rs`). Listed in `THIRD_PARTY_NOTICES.md`.

| File | What it is | Used for | Licence |
|---|---|---|---|
| `BarlowSemiCondensed-Medium.ttf`, `JetBrainsMono-Regular.ttf` | Typefaces (copies of `workbench/assets/fonts`) | Link window text | SIL OFL 1.1 |
| `tick.wav` | *UI Sound 40*, juniorsoundays | Searching ping (every 2 s) | Pixabay Content License |
| `connected.wav` | *UI Sound 47*, juniorsoundays | Link connected | Pixabay Content License |
| `failed.wav` | *UI Sound 32*, juniorsoundays | No link, errors | Pixabay Content License |
| `marker.wav` | *UI Sound 132*, juniorsoundays | F10 marker | Pixabay Content License |
| `click.wav` | *UI Sound 123*, juniorsoundays | Workbench buttons | Pixabay Content License |
| `done.wav` | *UI Sound 138*, juniorsoundays | Workbench: install, remove, report done | Pixabay Content License |
| `step.wav` | *UI Sound 06*, juniorsoundays | 6-1A routine: next step | Pixabay Content License |
| `redo.wav` | *UI error pop*, soundshelfstudio | 6-1A routine: do it again | Pixabay Content License |
| `copy.wav` | *UI Sound 28*, juniorsoundays | Workbench: copied | Pixabay Content License |
| `notify.wav` | *UI AI system notification*, soundshelfstudio | Workbench: a newer probe is out | Pixabay Content License |

The sounds are trimmed (silence removed), turned to mono 48 kHz 16-bit WAV and levelled so they play at a similar loudness. They are part of our programs, not offered as sound files on their own. The fonts are unchanged.
