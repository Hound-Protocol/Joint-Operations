# Test run 13: under the hood (Probe 6-0A)

Date: 2026-12-05 · Testers: project lead (Portugal, Linux, Bazzite, Proton 11.0, solo), SHAK (India, Windows) and Azael (Windows) as a pair · Kit: Probe 6-0A, Workbench 0.10.0, loader 0.2.0 · All on the pinned build 1.0.15.4 · All borderless · All three sessions ended cleanly, 0 faults · Previous run: [test run 12](2026-12-05-link-quality-1.md)

## Results: how the game is built
Read-only: the loader read the exe's headers and code in memory, the exe file on disk, Windows' memory map and thread times. Nothing was written into the game. The three PCs agree on everything below.

| Question | Answer | What it means |
|---|---|---|
| Same address every start? | **Yes.** The exe loads at `0x140000000`, its preferred address; ASLR is off and the exe has no relocations | An address found once stays valid on every PC and every start (Windows and Proton alike) |
| Wrapped by Steam's DRM? | **No** (no `.bind` section) | Nothing between Steam and the game's code |
| Unpacked at start? | **No.** Every section has the same entropy on disk and in memory | What is on disk is what runs |
| Code layout | Unusual: the program starts in `.xdata`, a 114 MB section marked read, write and run, and the main thread starts there too (`mgsvtpp.exe+0x69b5f80`). `.xtext` (33 MB) is plain code; `.impdata` looks encrypted (entropy 7.85) | Much of the game's code sits in a writable section. This looks like a code-protection layout; the next probe looks at it more closely |
| Does the code change while playing? | **Almost not.** 2 of 2,305 blocks of 64 KB change in the first minute (`+0x3113000`, `+0x9bc3000`, both in `.xdata`), the same two on all three PCs, then nothing for 15 minutes | No ongoing self-rewriting or rolling self-checks were seen. The two blocks are probably data kept in that section |
| Code made at runtime | Proton: one 64 KB region. Windows: 26–47 small regions of 4 KB, growing slowly | Next to nothing is generated. The Windows regions are most likely small hooks from overlays and recording tools (one tester ran OBS) |
| Scripting | **Lua 5.1.5** is built into the exe (no public function names) | A route for mission and world logic exists |
| Busy threads | The main thread takes about 35% of a core; a second game thread (`mgsvtpp.exe+0x39a7d0`) up to 26%; about 2 cores in all | We know which thread runs the main loop |
| How the game reads input | It opens DirectInput but **never creates a device**, on Windows or Proton. The exe imports Raw Input (`RegisterRawInputDevices`, `GetRawInputData`) and XInput 1.3 | Keyboard and mouse come through Windows' Raw Input, controllers through XInput. Counting DirectInput reads gives nothing |

## Results: saves
Seen on both Windows PCs, none on Proton.
- **When:** `PERSONAL_DATA` once, about 25 s after start; then `TPP_GAME_DATA` often, every 1–2 minutes while playing (checkpoints, the helicopter), sometimes twice within a second.
- **Where:** the game writes `311340\remote\TPP_GAME_DATA` (through a temporary file and a `.stmp` stamp), then `287700\local\TPP_GAME_DATA1`, then Steam updates `287700\remotecache.vdf`. 311340 is the Steam number of Ground Zeroes: The Phantom Pain keeps its saves under it.
- **What it means:** saves are frequent, clean moments with a known file pattern: good sync points for a later host.

## Results: link, Windows ↔ Windows (SHAK and Azael)
Three quality tests in one session, all **LINK CONFIRMED**:

| Test (UTC) | SHAK received | Azael received | Steam ping |
|---|---|---|---|
| 1 · 03:22–03:24 | 2998 of 2999, **0.0% lost**, jitter 2.2 ms | 2999 of 2999, **0% lost**, jitter 2.0 ms | 348 ms |
| 2 · 03:25–03:27 | 2999 of 2999, **0% lost**, jitter 3.9 ms | 2999 of 2999, **0% lost**, jitter 1.9 ms | 348 ms |
| 3 · 03:29–03:31 | 2997 of 2999, **0.1% lost**, jitter 4.0 ms | 2999 of 2999, **0% lost**, jitter 2.2 ms | 348 ms |

- Relayed through Steam on both sides (Frankfurt near SHAK, Virginia near Azael): the longest route we have tested, and still almost no loss.
- The one-way loss seen in test run 12 (India → Proton) did not appear between two Windows PCs.
- The first round trip of each test is long (1–23 s): hellos queued while the connection opened. The minimum round trip (about 350 ms) matches Steam's ping.

## Problems found
1. **Game rhythm has no source.** The DirectInput stand-in saw no device. **Fix:** remove it, and measure the rhythm another way (see Next).
2. **No saves seen under Proton.** The watch followed Steam's folder inside the Proton prefix; under Proton the saves go to the Linux Steam folder. **Fix:** under Proton, watch the Linux Steam folder.
3. **Every file event is logged as a save:** one save writes about 11 lines. **Fix:** one `SAVE` line per save, with the files it touched.
4. **The "overall" fingerprint changes even when no block changes.** It included unset padding bytes. The per-block comparison was right. **Fix:** hash only the block values.
5. On Proton the memory counters for private memory and handles read 0 (a Proton limitation).

## Next
- A fixed build with fixes 1–4.
- **Rhythm:** count XInput reads (the game polls the controller every frame) with a second stand-in, `xinput1_3.dll`, built like the loader. Or measure frame times another way. To be decided with the lead.
- **Probe 6-1A:** look closer at `.xdata`: what the two changing blocks hold, and whether reading the main thread's state is stable. Still read-only.
