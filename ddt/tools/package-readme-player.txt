MGSV: JOINT OPERATIONS @VERSION@
Two-player online co-op for METAL GEAR SOLID V: THE PHANTOM PAIN.
Silver 1 (BETA) - Mother Base - Afghanistan free roam - Africa free roam
An unofficial fan project by Hound Protocol; not affiliated with Konami.

WHAT YOU NEED
- Your own Steam copy of MGSV: The Phantom Pain, game version 1.0.15.4.
- Steam running and signed in on both PCs.
- The same Joint Operations release on both PCs.
- A save that can Continue into Mother Base or supported free roam.
- Windows 10 or 11 for this Windows package.
- No other mod replacing the same dinput8.dll loader file.

CURRENT SCOPE
The playable baseline is two players: one host and one guest.
Supported areas: Mother Base, Afghanistan free roam and Africa free roam.
Story missions, the hospital prologue, side ops and cutscenes are not
generally co-op yet. Three-or-more-player capacity is not demonstrated.
Enemy AI/perception still runs locally on each PC; not every AI action,
animation, vehicle or world object is identical on both screens.

INSTALL
1. Quit MGSV.
2. Run the launcher included in this Windows package. Its executable keeps
   the legacy filename DiamondDogsTogether.exe in this beta; the window
   and product identity are Joint Operations.
3. Let it search for Steam and MGSV. If it does not find the game, use
   Search this PC or Choose folder.
4. Use Install into my game folder to install the mod into the MGSV folder.
   The launcher checks the copy and offers recovery if installation fails.
5. The first setup checks the game, backs up the real saves and creates a
   separate co-op save copy. It builds the runtime data locally from your
   own game files. No MGSV game files are included in this package.
6. Keep the launcher open while playing. Its In game page shows the session
   and your partner's status.

Starting MGSV normally from Steam remains the normal single-player game.
The co-op save is separate from your original Steam saves.

HOST
- Open Play, choose Host and press Host game.
- MGSV starts and the launcher copies a new join code to the clipboard.
- Send that code to your partner, or invite them through the Steam overlay
  once you are in the game. A new code is generated for each hosted session.
- The host plays as Snake.

JOIN
- Open Play, choose Join, select your supported character and paste the
  host's current code. Press Join game.
- Or enable Wait for a Steam invite and accept the host's Steam invite.
- Both players choose Continue and meet in the same supported area.
- Keep the launcher open until you have finished playing.

SAME PROGRESS
Co-op pairing requires both games to enter the same supported scene.
If the joiner's co-op save cannot reach the host's scene, the supported
save-handoff flow can stage the host's progress for the guest at the title
screen and restart the guest's game once. The normal single-player saves
are not the co-op session save. Back up your saves before testing.

LINUX
Silver 1-F has a separate native Linux launcher package. Use the Linux
release instructions for that package. It requires SDL2 and curl and can
run without Wine or Bottles.
Important: the native launcher package does not mean Linux/Proton gameplay
has passed acceptance. A real desktop launch and two-PC Linux gameplay
test are still pending. Treat Linux gameplay as experimental.

TROUBLESHOOTING
- If the game build is not accepted, verify the MGSV files in Steam
  (Properties > Installed Files) and confirm game version 1.0.15.4.
- If the launcher reports a different or missing dinput8.dll, use the
  launcher's install/repair path and confirm the correct package is used.
- Both PCs must be online in Steam and on the same Joint Operations release.
  The joiner needs the host's current code or a new Steam invite.
- Both players must be in Mother Base, Afghanistan free roam or Africa
  free roam. The hospital opening and story missions are not supported
  co-op scenes.
- Collect logs on both PCs after quitting MGSV normally. Do not send join
  codes, link keys, passwords, memory dumps or game files.
- Report the exact release, game build, Windows version, steps to reproduce
  and what each player's screen showed.

UNINSTALL
1. Quit MGSV.
2. Open the launcher, use Tools and choose Uninstall.
3. Confirm that the original loader file is restored before starting MGSV
   without Joint Operations.
4. Keep the co-op save/backup folder until you no longer need it. Do not
   delete backups before checking that your normal saves remain intact.

LICENCES AND SOURCE
The third-party notices and licence texts are in the package's mgs-coop
folder. The matching source archive is published with this release on the
Joint Operations GitHub Releases page. Use the source archive matching the
exact release tag; do not assume a later repository commit is the source
of an older published binary.

NETWORK
The launcher checks the Joint Operations GitHub Releases page for a newer
matching tier release and downloads the matching package only when the
player chooses to update. Co-op gameplay uses Steam networking/relay.
It does not use Konami online services, MGO, FOB or anti-cheat.
