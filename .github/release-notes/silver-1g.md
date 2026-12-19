**Pre-release (nightly). Silver 1-G (BETA): MultiHUD in the game, new launcher.** Replaces 1-F.

**What is new**
- **MultiHUD in the game.** The status line, toasts and a new SYNC panel (link, route, ping, jitter, loss, build, peer, world, save) use the Joint Operations HUD look. **H** shows or hides it. Turn it off with `multihud=0` in `coop.ini`.
- **Lean.** The panels tilt a little toward the screen centre, like the HUD simulator. Turn it off with `multihud_lean=0`.
- **Partner chat (on by default).** **T** opens the chat, **Enter** sends, **Esc** closes. The chat is drawn only while it is open. Put `multihud_chat=0` in `coop.ini` to turn it off. Up to 120 plain characters, one message every 2 seconds. Sent messages show "..." and then "delivered", or "NOT DELIVERED" after 5 seconds. While the chat is open the game ignores key presses.
- **Launcher 0.9.0.** The launcher shows version 0.9.0 and the current tier. Linux and Wine/Proton fixes from 1-F and later are included.

**Test status (please read)**
- CONFIRMED on a build machine: the pure parts (lean warp, chat rules, settings) pass their host tests; the Windows build and test run passes.
- NOT RUN in a game before this release: MultiHUD, lean and chat on screen, the H and T keys (especially on Proton), capital letters and symbols in chat, a two-PC chat. This is exactly what this nightly is for.
- Chat needs a partner on 1-G too. An older build ignores chat messages; it does not break the link.

**Please test:** HUD readable on your screen size? Does H work? With chat on: T, type, Enter; does the other side see it? Do your game keys still work after closing the chat? Report with **Tools, Collect logs** on both PCs.

**Not changed:** supported areas are Mother Base, Afghanistan and Africa free roam, for two players. Not claimed: full campaign, identical enemy AI on both PCs, Linux gameplay acceptance, more than two players.

**Install (Windows):** unzip anywhere (the game folder is best) and run `DiamondDogsTogether.exe`. The first start builds the runtime archive on your PC from your own game files; it never leaves your PC. No game files are in this download. **Linux:** unzip, open a terminal in the folder and run `./jo-launcher` (`chmod +x jo-launcher` once if needed).

Source: `JointOperations-source-silver-1g.zip` (GPL). Windows 1-F users get this as an update in the launcher.
