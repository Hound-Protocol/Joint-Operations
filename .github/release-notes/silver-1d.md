**Pre-release. Silver 1-D (BETA): second fix for Linux (Bazzite, Proton).** Replaces 1-C. Windows is unchanged.

**What was wrong:** after co-op setup worked, **Play** said "Steam is not running or not logged in" although Steam was open. Under Wine/Proton the launcher could not read the Steam account from the registry or from `loginusers.vdf`.

**Fixed:** the launcher now falls back to the Steam account that holds your MGSV saves, or the only account folder there is.

Everything else is as in 1-B and 1-C: Search this PC, Choose folder, Install into my game folder, Open my game folder with the Linux path and Copy. Linux is still not fully tested live. If Play gets further, tell us what happens next.

**Install:** unzip anywhere (the game folder is best) and run `DiamondDogsTogether.exe`. The first start builds the runtime archive on your PC from your own game files; it never leaves your PC. No game files in this download. No Konami online services. Both players need the same version. **Do not press Update** in the launcher yet.

Report bugs in the Discord bug channel. **Tools, Collect logs** on both PCs. Source: `JointOperations-source-silver-1d.zip` (GPL).
