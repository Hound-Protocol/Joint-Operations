# Credits

MGSV: Joint Operations stands on other people's work. This page names them. Code from these projects is listed, with its licence and source revision, in [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).

## Diamond Dogs Together (DDT): Taylor
**Taylor** (GitHub [`TrollTaylor`](https://github.com/TrollTaylor)) wrote [Diamond Dogs Together](https://github.com/TrollTaylor/diamond-dogs-together), a two-player co-op mod for MGSV 1.0.15.4. When he stopped maintaining it, he pointed people to this project, added a GPL-3.0 licence file on 2026-12-15 and gave us his blessing to continue it. Joint Operations builds on his code, under our own name and symbols ([ADR 0041](Lexicon/decisions/0041-continue-ddt.md)). Thank you.

## Dynamite: unknown321
**unknown321** wrote [Dynamite](https://github.com/unknown321/dynamite), a public multiplayer mod for MGSV:TPP. It is the closest earlier work to ours. The project is written in Go and C++ and runs on Windows and on Linux through Proton. It connects players through Steam networking.

- **What we use:** parts of DDT were adapted from Dynamite (the notice file of DDT lists them, from the pinned revision `c90f252f8200765f66c005d6bf4357fda0c0d98e`). They come to us through DDT and keep their licence and credit.
- **Licence:** GPLv3 with the Commons Clause. In plain words: the code is open to read, use and change, but it may not be sold. Joint Operations takes no donations and sells nothing ([ADR 0039](Lexicon/decisions/0039-no-donations.md)), and nobody may sell a build that contains these files.
- **More:** what Dynamite documents about how it works is summarised in our own words in [research/prior-art/dynamite.md](research/prior-art/dynamite.md).

We plan to tell unknown321 about this project as a courtesy.

## Other upstream work
| Project | What it gave | Licence |
|---|---|---|
| tpp-mod | Archive-creation signature and session connect layout, adapted inside DDT | GPLv3, as marked in DDT's notices |
| IHHook (the `dinput8.dll` loader idea used by Dynamite) | Loader approach, as adapted in DDT | MIT, as marked in DDT's notices |
| MinHook, Dear ImGui and other components | Hooking and interface code | their own licences, listed in the notices |

The exact list is the notices file of DDT and our `THIRD_PARTY_NOTICES.md`. If a name or licence here is wrong, tell us and we correct it.
