# 0037: One-time launcher, signed updates, and web join
Status: Accepted · Date: 2026-12-12 · Deciders: project lead (decided in conversation, recorded by Claude)

## Context
Players should not download from Releases by hand. They should open the sessions page, press Join, and be led through a one-time install. The Workbench window is no longer the normal path for players. The loader already runs through Steam on Linux (lead's own test), so the Proton side works at least once. Nothing in this ADR is built yet.

## Decision
1. **A launcher program** ("JO-Launcher") for Windows (`.exe`) and Linux (one binary or a one-line install script). It reuses the Workbench's tested install code in a headless form. The Workbench stays for testers and reports.
2. **A small window**, in the website's style (its own colors, HUD look and OFL fonts; no Konami fonts). It shows a live console with one line per step, a pass or fail mark and a plain reason on failure, and a **Done** button for both success and failure. "Copy report" masks Steam IDs, home folders and user names (hard rule 5). It opens only for the first install or an update. Otherwise the launcher just starts the game.
3. **Install steps**, each checked: find the game; check the game build hash (1.0.15.4); download the loader; verify its hash; back up existing files; install; re-check the installed files; register the `jointops://` link. A failed check rolls back to the backup and says why.
4. **Finding the game works on any setup, not only the default folder.** Order: Steam's `libraryfolders.vdf` (all libraries, all drives); where Steam lives (Windows registry; on Linux the native, Flatpak, Snap and Steam Deck locations); the game's `appmanifest` in each library; a bounded search of local drives and mounted disks (skips system folders and network shares, shows progress); a Browse button. Every candidate is verified by the exe hash before anything is written. Found paths stay on the user's PC.
5. **Updates.** Each start checks a **signed manifest** (latest loader version, file hashes, minimum launcher version). The signing key stays on the lead's machine (hard rule 4); the launcher holds only the public key. Stable channel by default; pre-releases only when the lead approves one (hard rule 6). The launcher replaces itself on the next start, also signature-checked. No internet: launch the installed version and warn. No updates while the game runs.
6. **Join link** `jointops://join/<session>`. The Workbench-free launcher parses it strictly (a session ID only; no paths, no commands), asks "Join session X?", updates the loader to the host's version, then starts the game through Steam. Nothing handles the link: the page offers the installer download.
7. **Website.** A banner on the sessions page: "Playing Joint Operations for the first time? Download the one-time installation package." It shows to everyone (a page cannot see installed software), has a dismiss button (kept in that browser only), and also shows after a Join click that nothing answered. Until the launcher exists it links to Releases. A website release needs the changelog entry, the version in `config.json` and a `web` contract. Nothing goes live without the lead's approval. The site's look stays fixed.
8. **Sessions list (later, after live two-PC play works).** A lobby service lists running sessions: host display name, players (reported by the host), loader version, **location** (work in progress; depends on what the observer shows we can read: scene or mission code mapped to names from our own table, never from game files), and **ping** (an estimate from region to region before joining, real ping in the HUD after joining; shown only if we can get it). Join must always work. If scene data is missing, the row still has Join, and the launcher warns when the joiner may need to load into the same area first. The lobby needs its own decision on storage and on the site's `connect-src` list. The list shows display names only, never Steam IDs or IP addresses.
9. **Uninstall:** `--uninstall` now; an in-game menu entry later.
10. **No telemetry.** The launcher sends nothing except its downloads.
11. **Hard rules unchanged.** No game files in the package. The loader never sets `S_IS_ONLINE` and never touches Konami services.

## Consequences
- Risks to plan for, none solved yet: SmartScreen warnings on an unsigned `.exe`; antivirus false positives for a program that writes a DLL into a game folder (publish source and hashes; a Windows code-signing certificate is optional and costs money); the Linux Proton launch option for the `dinput8` override must be set automatically and tested on the lead's Bazzite machine.
- The first build tests the riskiest part (Linux and Proton) before Windows polish.
- The signing key is a one-time step only the lead can do.
- The session list is empty until live two-PC play is proven.

## Alternatives considered
- Keep the Workbench as the player entry: rejected by the lead.
- A browser-only install: impossible, browsers cannot write into a game folder.
- A local helper port the page can call to detect the install: rejected for browser-security complexity.
