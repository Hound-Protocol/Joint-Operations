**Pre-release. Silver 1-F (BETA): a native Linux launcher.** Replaces 1-E.

**What changed:** the release now has two zips. `JointOperations-silver-1f-windows.zip` is the Windows launcher as in 1-E. `JointOperations-silver-1f-linux.zip` is new: a launcher that runs **natively on Linux** (no Wine, no Bottles). It finds Steam and your game folder, installs, updates and starts MGSV through Steam. Under Bottles the launcher could not see a game that Steam starts through Proton; the native launcher does not have that problem.

**Linux:** unzip anywhere, open a terminal in the folder and run `./jo-launcher` (if it says "permission denied": `chmod +x jo-launcher` once). It needs SDL2 and curl. More in `mgs-coop/README-LINUX.txt`. Linux testers: this is the first live test. It ran in automatic tests and a hidden window only, not yet on a real desktop. Please report what you see.

**Windows:** the launcher is unchanged. Windows 1-E users get this as an update in the launcher.

**Not fixed in this build:** in the game, the top right may still say "Steam unavailable" on Linux (Proton). That is the loader, not the launcher, and it comes in a later build. The loader is the same as in 1-E.

**Install (Windows):** unzip anywhere (the game folder is best) and run `DiamondDogsTogether.exe`. The first start builds the runtime archive on your PC from your own game files; it never leaves your PC. No game files in this download. No Konami online services. Both players need the same version.

Report bugs in the Discord bug channel. **Tools, Collect logs** on both PCs. Source: `JointOperations-source-silver-1f.zip` (GPL).
