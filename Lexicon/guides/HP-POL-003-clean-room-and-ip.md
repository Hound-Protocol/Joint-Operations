# Clean-Room and Intellectual Property Policy
Code: HP-POL-003 · Version 1.0 · Effective 2026-10-22 · Owner: Administration · Applies to: all research, code and content

## 1. Purpose
Joint Operations modifies a commercial game. Staying independent and respectful of others' rights is what keeps the project alive. This policy turns [legal.md](../legal.md) into working rules. It is not legal advice.

## 2. The game
- Every contributor uses their own legal copy of MGSV.
- **No game files** in the repository, issues, Discord or releases: no executables, archives, extracted scripts, textures, models, audio or text.
- **Accepted local-build rule (ADR 0025):** JO releases contain no game-derived data. The launcher may build required runtime data locally on each player's PC from that player's own installed game and JO's own packages. That output stays on the player's PC; it is never uploaded, hosted or downloaded from JO. This does not permit sharing or committing generated game-derived files.
- Research describes game behavior **in our own words**, with archive paths and the game build, never pasted content.
- **Local build (ADR 0025, Accepted 2026-12-08):** game-derived data is built on each player's own PC from their own legal copy. We host none of it. The design and implementation are ours, informed by DDT. Code that DDT's author wrote may be reused with his permission ([ADR 0040](../decisions/0040-ddt-reuse-with-authors-permission.md)); its packages and Dynamite-derived formats are not used. A legal opinion is still required before public release of the local-build step; it has not been obtained.
- Reverse engineering is done for interoperability, on your own copy, as allowed by EU Directive 2009/24/EC Article 6 and similar laws. Results are used only for Joint Operations.

## 3. Other mods and projects
| Source | Rule |
|---|---|
| Open-source with a compatible license (for example IHHook, MIT; GzsTool, MIT) | May be reused with attribution, in a separate folder, with its license kept |
| Source without a license (for example Infinite Heaven) | Read for understanding only. Copy nothing |
| Licenses with restrictions we can't accept (for example Commons Clause) | Read for understanding only. Copy nothing. **Exception:** Dynamite and tpp-mod parts that come inside DDT are adopted with the whole of DDT under [ADR 0041](../decisions/0041-continue-ddt.md): they keep their licence, may not be sold, and are marked in `THIRD_PARTY_NOTICES.md` |
| Code whose author has given us permission (for example code Taylor wrote in DDT, ADR 0040) | May be reused after review, in a separate folder, with credit and a line in `THIRD_PARTY_NOTICES.md`. Since ADR 0041 the whole of DDT is adopted, including the parts the author adapted from others, with their licences kept. If the author narrows or withdraws the permission, adapted code is removed from the next release |
| Closed tools (for example FoxBrowser) | Use on your machine. Never redistribute, never copy |

When you learn something from another project, credit it in the research note.

## 4. Konami's property
- No Konami logos, artwork, music or trademarks in our branding. The emblem and site art are original.
- Names like "Metal Gear Solid" are used only to describe what the mod works with, with the unofficial disclaimer.
- No commercial use: the mod is free, and the project takes no donations ([ADR 0039](../decisions/0039-no-donations.md)).

## 5. Our own work
- The project license is set by accepted [ADR 0005](../decisions/0005-license.md): code is GPL-3.0-only with the additional permission documented in [LICENSING.md](../../LICENSING.md); documentation is CC BY-SA 4.0; brand assets are reserved.
- The website's design and text belong to Hound Protocol and are not covered by the code license unless stated.

## 6. Reporting
If you spot copied code, game files or a rights problem, tell the Administration Department privately. It is removed first and discussed after.
