# Player Guide: Installing and Playing
Code: HP-GDE-001 · Version 1.2 · Effective 2026-12-16 · Owner: Administration · For: players

Code: HP-GDE-001 · Version 1.2 · Effective 2026-12-16 · Owner: Administration · For: players

> **Status:** Silver 1-F (BETA) provides a playable two-player co-op baseline in Mother Base, Afghanistan free roam and Africa free roam. Story missions, side ops, the hospital prologue and cutscenes are not generally co-op yet. The [current status](../current-status.md) lists the evidence and limitations.

## What you need

- Your own copy of **Metal Gear Solid V: The Phantom Pain** on Steam.
- MGSV PC build **1.0.15.4**, as required by the release.
- Steam running and signed in on both PCs.
- The same Joint Operations release on both PCs.
- A save that can Continue into Mother Base or supported free roam. A save still in the hospital opening cannot join free-roam co-op directly.

## Windows install

1. Download the Windows package from the [Silver 1-F release](https://github.com/Hound-Protocol/Joint-Operations/releases/tag/silver-1f).
2. Extract the package to a folder you can access.
3. Run the included launcher. It searches for Steam and MGSV; use **Search this PC** or **Choose folder** if the automatic search does not find the game.
4. Use **Install into my game folder** when prompted. The launcher checks the copy operation and offers recovery if installation fails.
5. Keep the launcher open while playing. Its in-game page shows the session and partner status.

The first setup builds the mod's runtime data locally from your own game installation. The download does not contain MGSV game files. Joint Operations uses a separate co-op save copy; your normal save is not the co-op session save.

## Linux and Proton

Silver 1-F includes a native Linux launcher package. It runs without Wine or Bottles and requires SDL2 and curl. The release instructions use `./jo-launcher`; add execute permission once with `chmod +x jo-launcher` if required.

**Platform status:** the native launcher has passed automated and hidden-window checks, but a real desktop installation has not yet been accepted. Linux/Proton in-game co-op is also not yet accepted. Treat Linux gameplay as experimental until a release explicitly marks the full platform test as passed. Do not infer in-game compatibility from the launcher starting.

## Host a session

1. Start the launcher and open **Play → Host**.
2. Choose **Host game**. MGSV starts and the launcher copies a join code to the clipboard.
3. Send the code to your partner, or invite them through the Steam overlay once you are in the game.
4. The host plays Snake.

## Join a session

1. Open **Play → Join** in the launcher.
2. Choose your character, paste the host's current code and press **Join game**. You can also enable **Wait for a Steam invite** and accept the host's invite.
3. Choose **Continue** in MGSV. Meet the host in the same supported area.
4. Keep the launcher open until you have finished playing.

Available guest character choices depend on your save and story state. The launcher offers the supported story character, Ocelot, a male or female Diamond Dogs soldier, or your custom character.

## Supported play areas

- Mother Base.
- Afghanistan free roam.
- Africa free roam.

Both games must enter the same supported scene. This is not a claim that story missions, side ops, the hospital prologue or cutscenes are co-op.

## Progress and saves

The mod keeps a co-op copy separate from your normal save. If the guest cannot join because their co-op progress is at a different supported point, the save-handoff flow can stage the host's progress at the guest's title screen and restart the guest's game once. Read the current release notes before using or troubleshooting save handoff. Keep backups before testing.

## Known limitations

- The playable baseline is two players. Larger player counts are not demonstrated.
- Enemy AI and perception still run locally on each PC; selected enemy outcomes and world facts are synchronized, not every AI decision or animation.
- Vehicle, damage, companion and mounted behaviour has feature-specific limits and different levels of test evidence.
- The Session Browser is not yet a live lobby service.
- Host migration is not implemented.
- Linux/Proton gameplay is not yet accepted.

## Stay safe

- Play offline from Konami's online services. Nothing we test may access MGO, FOB or anti-cheat.
- Use only releases linked from the official website or this repository.
- Never send anyone your Steam password, authentication code, game files or memory dumps.
- Do not combine the beta with another mod that replaces the same loader file unless the release notes explicitly say it is supported.

## Problems

Check the release's **Known issues** first. Then report the problem on GitHub or in the Discord bug-report channel. Include the Joint Operations release, game build, Windows/Linux and Proton details, what you were doing, expected behaviour, actual behaviour and logs from both PCs where relevant. Never attach game files or unredacted personal data.

## New here?

- [Joining the Discord](HP-GDE-008-discord-members.md)
- [Reporting a Problem](HP-GDE-016-reporting-a-problem.md)
- [Current project status](../current-status.md)
- [Roadmap](../../ROADMAP.md)

## Uninstall

Use the launcher or the release's uninstall instructions. Confirm that the original loader file is restored before starting MGSV without Joint Operations.
