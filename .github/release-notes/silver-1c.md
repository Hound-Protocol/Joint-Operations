**Pre-release. Silver 1-C (BETA): fix for Linux (Bazzite, Proton).** Replaces 1-B. Windows is unchanged.

**What was wrong:** on Bazzite one Steam folder was found twice (as `Z:\home\...` and `Z:\var\home\...`), counted as two, and co-op setup stopped with "Steam was not found" even after you chose the folder.

**Fixed:** the folder you choose is used first, and one folder under two spellings counts once. Search results list it once too.

Everything else is as in Silver 1-B: Search this PC, Choose folder, Install into my game folder, Open my game folder with the Linux path and Copy. Linux is still not tested live: tell us what you see.

**Install:** unzip anywhere (the game folder is best) and run `DiamondDogsTogether.exe`. The first start builds the runtime archive on your PC from your own game files; it never leaves your PC. No game files in this download. No Konami online services. Both players need the same version. **Do not press Update** in the launcher yet.

Report bugs in the Discord bug channel. **Tools, Collect logs** on both PCs. Source: `JointOperations-source-silver-1c.zip` (GPL).
