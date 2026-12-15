# Code adopted from Diamond Dogs Together (DDT)

Five modules in this folder come from **Diamond Dogs Together** by Taylor (`TrollTaylor`),
<https://github.com/TrollTaylor/diamond-dogs-together>, commit `047e87ed43fc66a620dcdc921ed1c6d240ee9a4c`
(2026-12-12). Taylor agreed in writing on 2026-12-13 that his code may be adopted; the lead holds the message
privately. The record is [ADR 0040](../../../../Lexicon/decisions/0040-ddt-reuse-with-authors-permission.md).

**Licence status: UNKNOWN as a licence.** DDT has no licence file. The permission is a short general message that names no
licence or terms. We follow ADR 0040: credit Taylor, mark every change, keep the code in this folder, and remove it from the
next release if he narrows or withdraws the permission. We have asked, as a follow-up, that he add a licence file.

## What was taken, and why it is his

| File here | DDT file | What it does | Evidence it is Taylor's own work (CONFIRMED = stated in his files, not verified by us) |
|---|---|---|---|
| `crc32.{hpp,cpp}` | `native/launcher/crc32.*` | CRC-32 and Adler-32 | Header says "Project-authored". DDT's `THIRD_PARTY_NOTICES.md` (0.14.0) lists CRC-32 as written from the format specifications. |
| `inflate.{hpp,cpp}` | `native/launcher/inflate.*` | Raw deflate and zlib decoder | Header says "Project-authored ... written from RFC 1951 ... No third-party code." |
| `fpk.{hpp,cpp}` | `native/launcher/fpk.*` | FPK / FPKD package reader and writer | Header says "Project-authored ... written from the layout recorded in docs/runtime-archive-builder.md". |
| `fox2.{hpp,cpp}` | `native/launcher/fox2.*` | FOX2 string-table rewrite (first-use order) | Header says "Project-authored". Listed in the 0.14.0 notice as written from format facts. |
| `qar.{hpp,cpp}` | `native/launcher/qar.*` | QAR v1 reader and writer | Header says "Project-authored ... written from the layout recorded in docs/runtime-archive-builder.md". |

**What we checked.** DDT's repository has one squashed commit, so its history cannot show who wrote each file. We checked the
text instead. None of the five files names or mentions Dynamite, tpp-mod, datfpk, unknown321 or alicealys, and none carries
a third-party licence header. We did not compare them with Dynamite's source (Dynamite stays read only, HP-POL-003).
Our own test also checks the QAR writer against an independent writer made from the format facts
(`native/archive/test/qar_reference.py`).

## What was NOT taken

- `zip.*`, `runtime_dat.*`, the launcher window and everything else in `native/launcher/`: not needed here.
- The two controller packages (`*.fpkd.bin`), and anything built on them: adapted from Dynamite (GPL-3.0 with Commons Clause).
  ADR 0040 point 2 excludes them.
- `native/archive_mount.cpp` and the native patches: they use tpp-mod and Dynamite material.
- DDT's `file_io` and `hash` (Win32 and BCrypt): replaced by our own portable `fileio` and `digest` in `native/archive/`.

## Changes by Hound Protocol

- Each file has a header naming the source commit and the changes.
- `#include` paths changed (`launcher/x.hpp` to `ddt/x.hpp`; `digest.hpp`, `fileio.hpp` from `native/archive/`).
- `qar.{hpp,cpp}`: file paths are UTF-8 `std::string` instead of `std::wstring`.
- No logic was changed. The namespace `ddt` is kept so the origin stays visible.
