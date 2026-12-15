**Pre-release. Silver 1-B (BETA): our first change on top of DDT.** Windows is tested by CI only. Linux (Wine, Proton, Bottles) is new in this build and has **not** been run live yet, so please report what you see.

**What changed (launcher only)**
- The launcher finds Steam and MGSV in more places: Wine and Proton, Flatpak and snap Steam, other drives, Steam libraries on other disks, and folders next to the game.
- If Steam is not found, the failure card and Settings offer **Search this PC** and **Choose folder**. The choice is remembered.
- **Install into my game folder:** run the launcher from any folder. It finds MGSV and copies Joint Operations into it (checked, with undo if something fails), then starts from there. It does not replace another mod's `dinput8.dll`.
- **Open my game folder** asks the Linux file manager under Wine and shows the Linux path with a Copy button.
- Cards have the HUD corner marks.

The loader and the game-side code are unchanged from DDT.

**Install:** unzip `DiamondDogsTogether-*.zip` anywhere (the game folder is best, next to `mgsvtpp.exe`), run `DiamondDogsTogether.exe`. The first start gets co-op ready by itself in about a minute: it builds the runtime archive on your PC from your own game files. That file never leaves your PC. It contains no game files and does not use Konami's online services. Both players need the same version.

**Do not press Update** in the launcher yet: it still checks Taylor's page.

Report bugs in the Discord bug channel. Use **Tools, Collect logs** on both PCs. On Linux, also tell us your setup (Bazzite, Proton version, Steam or Bottles) and whether Install and Open game folder worked. Source: `DDT-source-*.zip` (GPL).
