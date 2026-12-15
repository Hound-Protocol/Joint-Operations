**Pre-release. Not yet tested in a game by the Joint Operations team.** Windows build. Linux (Proton) is unknown.

Joint Operations now builds on **Diamond Dogs Together (DDT) 0.15.4** by TrollTaylor, which is based on **Dynamite** by unknown321 (GPLv3 with the Commons Clause: not for sale) and on tpp-mod. DDT's author gave his permission and added the GPL-3.0 licence. See `CREDITS.md` and ADR 0041 in the repository.

This first build is DDT's code as it was, compiled by our CI (Windows, release settings). The launcher is still named `DiamondDogsTogether.exe`; the rename comes in a later fix. Our HUD and Packline are not merged yet.

**Install (first test: use a COPY of your game folder)**
1. Copy your MGSV game folder to a new folder.
2. Unzip `JointOperations-silver-1a-windows.zip` into the copy, next to `mgsvtpp.exe`.
3. Run `DiamondDogsTogether.exe` and follow the setup screen. It builds the two-player runtime archive on your PC from your own game files; that file never leaves your PC.
4. This build replaces `dinput8.dll` in that folder.
It contains no game files. It does not touch Konami's online services.

**Source (GPL):** `JointOperations-source-silver-1a.zip` is the source at the tag. MinHook is cloned at revision `c3fcafdc10146beb5919319d0683e44e3c30d537` during the build (see `ddt/IMPORT.md`).

