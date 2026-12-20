**Pre-release. Platinum 1-A (PRE-RELEASE): first test of Multiplayer (3 to 16 players).** Follows Silver 1-H.

**What is new**
- **Co-op | Multiplayer switch** on the Play page. **Co-op** is the normal two-player mode and stays the default. **Multiplayer** lets 3 to 16 players join one session over Steam (a player-count slider). The host and every guest must pick the same number.
- **Joint Operations naming.** The launcher now says Joint Operations in its text and generated files. Files from earlier builds are still recognised. The file name `DiamondDogsTogether.exe` stays for now so updates keep working.
- Under the hood: the 16-player link, crowd admission and state sync, and body slots for players 2 to 4.
- **Linux (Proton): Steam networking now starts** (issue #366). Before, the HUD showed `CO-OP [off] Steam unavailable` on Linux. The loader now accepts Wine's own Steam client when running under Proton. Windows keeps the strict check.
- **Sharper MultiHUD text** (whole-pixel sizes), a faint plate behind the "PRESS H" hint, and a `2 / 6 PLAYERS` progress line in Multiplayer.

**Test status (please read)**
- CONFIRMED on a build machine: the host tests for the crowd link and body logic pass, and the launcher builds and passes its checks.
- **NOT RUN in a real game with three or more players. Multiplayer has never been played live.** Bodies for players 3 and 4 have never run in the engine, and memory use with four bodies is not measured. **It can crash.** Players 5 to 16 are not shown yet; the first goal is 3 and 4 players.
- Co-op (two players) is unchanged in design but has not been re-tested by hand on this build.
- OBSERVED on one Linux PC (Proton, real Steam): the loader reaches Steam, and a solo Multiplayer start runs with the HUD status ticking. **A link between two or more PCs on Linux has not been tested.**

**Please test:** first a normal **Co-op** session (two players), then **Multiplayer with 3 or 4 players**: switch to Multiplayer, pick the same number on every PC, host, join. Do you see each other? Does the game stay up? Send host and guest logs with **Tools, Collect logs**. Look for `crowd=status` and `crowd_body=` lines. Do not post crash dumps in public.

**Not changed:** supported areas are Mother Base, Afghanistan and Africa free roam. Not claimed: full campaign, identical enemy AI on every PC, Linux gameplay acceptance, more than four players shown.

**Install (Windows):** unzip anywhere (the game folder is best) and run `DiamondDogsTogether.exe`. The first start builds the runtime archive on your PC from your own game files; it never leaves your PC. No game files are in this download. **Linux:** unzip, open a terminal in the folder and run `./jo-launcher`. Silver users will see this as an update in the launcher (Platinum is the next tier).

Source: `JointOperations-source-platinum-1a.zip` (GPL).
