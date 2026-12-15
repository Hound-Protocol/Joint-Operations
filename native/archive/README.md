# native/archive: Fox Engine archive tools

Read-only tools for the game's archive formats, used for the second-player research and the local runtime archive
([ADR 0025](../../Lexicon/decisions/0025-ddt-style-local-build.md), [ADR 0040](../../Lexicon/decisions/0040-ddt-reuse-with-authors-permission.md)).
They run on Linux and Windows and never write to an archive they read.

| Part | What it is |
|---|---|
| `third_party/ddt/` | CRC-32, inflate, FPK/FPKD, FOX2 string table and QAR v1, **adapted from Diamond Dogs Together by Taylor** (his permission, see `third_party/ddt/NOTICE.md`) |
| `digest.*`, `fileio.*` | Our own MD5, SHA-256 and portable file helpers (they replace DDT's Windows-only ones) |
| `datbuild.cpp` | `jo-arc`, the command line tool |
| `test/` | Host tests on synthetic data, and an independent QAR writer in Python (`qar_reference.py`) |

## jo-arc

```text
jo-arc hash <file>                                 size and SHA-256
jo-arc qar-list <archive.dat>                      entries: slot, hash, offset, sizes, MD5
jo-arc qar-check <archive.dat> [max-mb]            read every entry (unscramble, inflate, MD5)
jo-arc qar-extract <archive.dat> <hash16> <out>    one entry's plain bytes
jo-arc qar-find <archive.dat> <hexbytes> [max-mb]  entries whose bytes contain a pattern
jo-arc fpk-list <file>                             entries and references of a package
jo-arc fpk-extract <file> <entry-path> <out>       one entry of a package
jo-arc fox2-strings <file>                         string table and first-use order
```

Build and test: `native/archive/build.sh` (needs `g++`; adds a Windows `.exe` when `x86_64-w64-mingw32-g++` is installed).

## Rules

- **Game data stays on your PC.** Output of `qar-extract` and `fpk-extract` is game data: never commit it, upload it or
  paste it into chat (hard rule 1, ADR 0025). `*.fpk` and `*.exe` are already ignored by git; the checks fail on `.dat`.
- The tool only reads the files you name. It does not change the game folder.
- Entries that use the second encryption layer ("decrypt2") are refused, not guessed.
- Not yet verified on a real game archive: only synthetic data has run. UNKNOWN until the lead runs `qar-list` on a chunk.
