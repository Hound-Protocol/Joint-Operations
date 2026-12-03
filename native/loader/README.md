# Loader, first stage

Status: built, not yet run on a real game · Contracts C04, C05 · Research R2, R3, R13 (first evidence)

A `dinput8.dll` proxy, written from scratch with the Windows API only. Windows loads it from the game folder when MGSV starts. It changes nothing in the game: it passes every DirectInput call to the real system `dinput8.dll` and writes `JointOps\jointops.log` next to `mgsvtpp.exe` with:

| Line | Answers |
|---|---|
| `platform:` | Windows, or Wine/Proton with its version |
| `game executable`, `file version`, `size`, `sha256` | Which build this is. The hash of build 1.0.15.4 gets pinned from the first real log |
| `build check:` | PASS or FAIL against `JointOps\jointops.ini` `[game] sha256=`. Until a hash is pinned it only logs |
| `steam:` lines | When `steam_api64.dll` loads, its version, and which Steam exports it offers. First evidence for R13 (Steam networking from the game) |
| `game called DirectInput8Create` | The proxy is really in the input path |

## Build
```
./build.sh        # needs g++-mingw-w64-x86-64; writes out/dinput8.dll and prints its exports
```

## Install and run
1. Back up any `dinput8.dll` already in the game folder (Infinite Heaven's IHHook uses the same name).
2. Copy `out/dinput8.dll` into the folder that holds `mgsvtpp.exe`.
3. Linux (Proton) only: Steam → MGSV → Properties → Launch Options: `WINEDLLOVERRIDES="dinput8=n,b" %command%`
4. Start the game, reach the title screen, wait 30 seconds, quit.
5. Send `JointOps/jointops.log` to the project.

To remove it, delete `dinput8.dll` and the `JointOps` folder, and restore the backup.

## Next stage
Pin the 1.0.15.4 hash, then: refuse to activate on any other build, and the IHHook plugin build of the same code (ADR 0004).
