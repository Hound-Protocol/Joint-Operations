# Loader assets

Built into `dinput8.dll` by `../assets.S`, and some into the Workbench (`workbench/src/sound.rs`). Listed in `THIRD_PARTY_NOTICES.md`.

| File | What it is | Used for | Licence |
|---|---|---|---|
| `SairaSemiCondensed-Medium.ttf` | Saira Semi Condensed Medium (Saira Project Authors, `LICENSES/OFL-SairaSemiCondensed.txt`), chosen for its likeness to the game's menu type | HUD text and titles | SIL OFL 1.1 |
| `JetBrainsMono-Regular.ttf` | Typeface (copy of `workbench/assets/fonts`) | HUD key boxes and the chat | SIL OFL 1.1 |
| `jo-mark.bin` | Our own Joint Operations mark, grey and alpha (made by `tools/hud_logo/make.py` from the website's `joint-operations-mark.svg`) | Faint mark behind the HUD's banner and prompt | Ours (Hound Protocol) |
| `tick.wav` | *UI Sound 40*, juniorsoundays | Workbench: connection test ping (the loader uses the sonar ping since 0.6.0) | Pixabay Content License |
| `search.wav` | *Sonar ping* (95840), freesound_community; cut to 1.4 s with a fade | Link test: searching ping (every 2 s) | Pixabay Content License |
| `boot.wav` | *UI movement menu, window open small* (230486), rescopicsound | HUD: start-up banner appears, F7 shows the HUD | Pixabay Content License |
| `shutdown.wav` | *UI alert menu, pop-up small* (230480), rescopicsound | HUD: banner folds away, F7 hides the HUD | Pixabay Content License |
| `warning.wav` | *UI Sound 85* (527871), juniorsoundays | HUD: the watch stopped early (busy guard) | Pixabay Content License |
| `startup.wav` | *Startup* (87026), freesound_community; bass removed (high-pass 320 Hz), cut to 3.2 s with a fade | HUD: the splash (0.6.1) | Pixabay Content License |
| `complete.wav` | *UI Sound 133* (540442), juniorsoundays | HUD: the routine is complete | Pixabay Content License |
| `connected.wav` | *UI Sound 47*, juniorsoundays | Link connected, position found | Pixabay Content License |
| `failed.wav` | *UI Sound 32*, juniorsoundays | No link, errors, wrong game build, processor watch not taken | Pixabay Content License |
| `marker.wav` | *UI Sound 132*, juniorsoundays | F10 analysis marker | Pixabay Content License |
| `click.wav` | *UI Sound 123*, juniorsoundays | Workbench buttons | Pixabay Content License |
| `done.wav` | *UI Sound 138*, juniorsoundays | Workbench: install, remove, report done; HUD: start-up checks ready | Pixabay Content License |
| `chat.wav` | *UI Sound 123* (5404402), juniorsoundays; trimmed, levelled to the routine sounds | HUD: a chat message from your partner arrives | Pixabay Content License |
| `step.wav` | *UI Sound 06*, juniorsoundays | 6-1A routine: next step | Pixabay Content License |
| `redo.wav` | *UI error pop*, soundshelfstudio | 6-1A routine: repeat the step | Pixabay Content License |
| `copy.wav` | *UI Sound 28*, juniorsoundays | Workbench: copied | Pixabay Content License |
| `notify.wav` | *UI AI system notification*, soundshelfstudio | Workbench: a newer probe is out | Pixabay Content License |

The sounds are trimmed (silence removed), turned to mono 48 kHz 16-bit WAV and levelled so they play at a similar loudness. They are part of our programs, not offered as sound files on their own. The fonts are unchanged.
