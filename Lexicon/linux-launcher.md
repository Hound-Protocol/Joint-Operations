# Native Linux launcher (jo-launcher)

The launcher also exists as a native Linux program, `jo-launcher`. It shows the same pages as the Windows launcher
(`DiamondDogsTogether.exe`) and uses the same launcher core. It exists because under Wine or Bottles the launcher could not see
a game that Steam starts through Proton: they run in different Wine prefixes.

## What it is, what it is not

| | Windows launcher | Linux launcher |
|---|---|---|
| File | `DiamondDogsTogether.exe` | `jo-launcher` |
| Window | Win32 + DirectX 11 + Dear ImGui | SDL2 + OpenGL 3 + Dear ImGui |
| Runs under | Windows (or Wine) | Linux, no Wine needed |
| Steam and game folder search | same code | same code, Linux places first |
| Starts the game | Steam (`steam://`) | Steam (`xdg-open`, then `steam`) |
| Fixes "Steam unavailable" in the game | no | **no** (that is the loader, see below) |

It does **not** change the loader. The in-game "Steam unavailable" text comes from the loader's Steam check under Proton, not
from the launcher.

## How it is built

One source tree. The Windows files are not changed for Linux. A small compatibility layer (`ddt/native/launcher/linux/`) gives the
core the Win32 calls it uses, on POSIX:

- `compat/windows.h` and friends: the types and calls (files, mutexes, events, processes, SHA-256, MD5, HTTP).
- `win32_shim.cpp`: the implementation. Paths stay Windows-style inside the launcher (`Z:\home\you\...`); the layer maps them to
  `/home/you/...` at the file system. HTTP runs the system `curl`.
- `core/core_env_linux.cpp`: the Linux `Env` (game process list from `/proc`, `xdg-open`, Steam search places).
- `launcher_main_linux.cpp`: the window (SDL2, OpenGL 3, ImGui) and the same command line as the Windows launcher.
- `png_io.cpp`: PNG reading and writing for the logo and the page screenshots (no extra library).

Build: `cmake -S ddt -B build-linux -DCMAKE_BUILD_TYPE=Release && cmake --build build-linux --target jo_launcher`. It needs
`g++`, `cmake` and `libsdl2-dev`. Set `MGS_COOP_TIER_TAG` (for example `silver-1f`) so the launcher knows its release.

## Package and updates

The release carries `JointOperations-<tag>-linux.zip` next to the Windows zip. `ddt/tools/make_linux_package.py` makes it from the
Windows zip: same `dinput8.dll` and licences, `jo-launcher` instead of `DiamondDogsTogether.exe`, a `package.json` that lists it,
and `mgs-coop/README-LINUX.txt`. The Linux launcher's Update button looks for the `-linux.zip` asset. The Windows launcher is not
affected.

## Evidence (what ran, what did not)

| Claim | Label |
|---|---|
| Builds and links on Ubuntu with g++, only SDL2 and libc as shared libraries | CONFIRMED |
| Built-in self-test (17 launcher checks, 13 core checks) | CONFIRMED |
| Shim tests (files, rename, SHA-256, mutex, event, child process): `jo_linux_shim_tests` | CONFIRMED |
| Steam search and tier host tests on Linux (`jo_steam_locate_host_tests`, `jo_tier_host_tests`) | CONFIRMED |
| All 37 pages render in a hidden window (Xvfb) | CONFIRMED |
| Update against a local feed: download, apply 5 files, restart handoff, rollback when the new program exits at once | CONFIRMED (test feed, stand-in files) |
| Real window on a desktop, Wayland and HiDPI, file dialogs (`zenity`, `kdialog`) | UNKNOWN |
| Steam and game folder search on a real Bazzite install | UNKNOWN |
| Install and Play on Bazzite with real game files | UNKNOWN |
| Windows launcher unchanged in behaviour | INFERRED (the Windows files only gained `#ifdef DDT_LINUX_NATIVE` branches that Windows does not compile); the Windows CI build has not run on this change |

## Known limits

- A download is received completely before the progress shows (the HTTP layer runs `curl` and then reads its file).
- A second start of `jo-launcher` just exits; it does not bring the first window forward.
- The local two-window test is Windows only (it moves Windows game windows).
- No game file is read, added or uploaded by the package (hard rule 1). The runtime archive is still built on the player's PC from
  their own game (ADR 0025).
