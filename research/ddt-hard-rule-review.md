# DDT against our hard rules: first review

Author: Claude (AI agent), for the project lead · Date: 2026-12-15 · Subject: `ddt/` snapshot, upstream commit `3a03cec1` (ADR 0041)

Labels: CONFIRMED (seen in the source or a log), OBSERVED (read in DDT's own documents), INFERRED, UNKNOWN. Nothing was built or run for this note. It is a first pass from DDT's notes and targeted searches, not a full code audit. Each part is reviewed again, in its own pull request, before it is enabled.

## Result in one table
| Area | What DDT does | Rule | State |
|---|---|---|---|
| Player connection | Steam networking between the two players. A code join and a Steam invite. No port forwarding. | no Konami servers | OBSERVED: no Konami address is contacted for play. To check in the code before enabling. |
| `S_IS_ONLINE` | The partner code says this flag is never written by DDT. | ADR 0033, 0034 | CONFIRMED in the source comments; to re-check in each patch before enabling. |
| Konami gate address | A loader routine can swap the game's master-server gate address (`.../tppstm/gate`) for a local one, in memory only. Its notes describe it for single-PC lab runs behind a safety gate. | ADR 0036 (no stand-in master server), hard rule 3 | OBSERVED. **Not enabled.** Needs the lead's decision: it is a stand-in master server in effect. |
| Game session creation | DDT creates and joins a game session so the game's own co-op code runs. Parts were adapted from Dynamite and tpp-mod. | ADR 0033, 0034 ("never fake a session") | OBSERVED. **Not enabled** until reviewed and the lead decides. |
| FOB-path patches | Patches for ghost, team, damage, respawn, result and similar code paths that the game also uses in FOB (Dynamite-derived). | hard rule 3 (no FOB) | OBSERVED. **Not enabled** until reviewed. They change how the game's code behaves; they do not contact Konami (INFERRED). |
| Single-PC lab mode | A fake local Steam ID for the second instance on the same PC, local loopback traffic. Its notes say the fake ID must never reach Steam or Konami. | hard rule 3 | OBSERVED. Lab only. **Not enabled.** |
| Updater | The launcher checks Taylor's GitHub release page and can download and install a new version. | nothing public / our releases only | CONFIRMED (address in the source). **Must be pointed at our releases or turned off before any build is shared.** |
| Game files | DDT builds its runtime archive on the player's PC from the player's own installation. | hard rule 1, ADR 0025 | OBSERVED. Nothing game-derived is in the snapshot. Controller packages are mod-authored data in `.bin` files. |
| Saves | It backs up real saves and plays on a copy. | player safety | OBSERVED. |
| Tester data | Steam IDs in the snapshot are formulas and placeholders. No IP addresses. Example user paths appear only in test strings. | hard rule 5 | CONFIRMED by search. |
| Art | The Diamond Dogs emblem and gameplay screenshots are Konami art. | hard rules 1 and 7 | Not imported. |

## What this means for enabling
1. **Can be enabled first (after a normal code review):** the archive tools, the runtime-archive builder, the partner body and input code, the Steam transport, the tests.
2. **Needs your decision before it is enabled:** the master-server redirect (ADR 0036), the session creation (ADR 0033 and 0034), and the FOB-path patches. These are the parts that make DDT work the way it does, so the likely outcome is that ADR 0033, 0034 and 0036 are amended, as 0041 already did for provenance. I do not decide that.
3. **Must change before any build is shared:** the updater address, the name and the logo.

## Not yet checked
- Whether anything in DDT contacts a Konami address at runtime in a normal player run (UNKNOWN until the code is read and a run is logged).
- Whether the master-server redirect is compiled into the player build or only the lab build (UNKNOWN; the build script sets every "local experiment" option off for packages, but this redirect is part of the main loader library).
- How many of the Dynamite-derived patches are on by default.
