**Pre-release (nightly). Silver 1-H (BETA): fixes and diagnostics after 1-G.** Replaces 1-G.

**What changed since 1-G**
- **Partner nametag.** New Silver look, an OPERATING line, and a higher tag in vehicles.
- **Lost link.** The partner body now hides 3 seconds after the link is lost (it used to freeze in place).
- **Punch (CQC).** Two candidate punch animations are mapped for the partner body. Whether they show the right punch on the other PC is NOT confirmed yet.
- **Diagnostics only (no gameplay change):** friendly-hit logging, vehicle sound logging, Proton Steam-gate and `steam_api64` identity logging. Lab-only tools: a read-only truck boarding watch and a four-slot census. Animals and prisoners sync has a design and a state ledger only; it is not in the game yet.

**Test status (please read)**
- CONFIRMED on a build machine: the Windows build and the full test run pass.
- NOT RUN in a game before this release: the punch animations, the 3 s hide, the nametag changes. MultiHUD and chat from 1-G are also still waiting for two-PC results.

**Please test:** CQC punch: does the other PC see a punch when you hit? Lose the link on purpose: does the partner vanish after about 3 seconds? Report with **Tools, Collect logs** on both PCs.

**Not changed:** supported areas are Mother Base, Afghanistan and Africa free roam, for two players. Not claimed: full campaign, identical enemy AI on both PCs, Linux gameplay acceptance, more than two players.

**Install (Windows):** unzip anywhere (the game folder is best) and run `DiamondDogsTogether.exe`. The first start builds the runtime archive on your PC from your own game files; it never leaves your PC. No game files are in this download. **Linux:** unzip, open a terminal in the folder and run `./jo-launcher` (`chmod +x jo-launcher` once if needed).

Source: `JointOperations-source-silver-1h.zip` (GPL). Windows 1-G users get this as an update in the launcher.
