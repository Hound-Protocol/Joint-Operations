#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-only WITH LicenseRef-JO-Steamworks-MGSV-exception
# Copyright (C) 2026 Hound Protocol and contributors
# Builds and tests jo-arc, the read-only archive tool. Host build (Linux) runs the tests; the Windows
# build (MinGW-w64) is built only when the cross compiler is installed.
set -euo pipefail
cd "$(dirname "$0")"
mkdir -p out
SRC="digest.cpp fileio.cpp third_party/ddt/crc32.cpp third_party/ddt/inflate.cpp third_party/ddt/fpk.cpp third_party/ddt/fox2.cpp third_party/ddt/qar.cpp"
FLAGS="-std=c++17 -O2 -Wall -Wextra -I. -Ithird_party"
g++ $FLAGS -o out/archive_test test/archive_test.cpp $SRC
./out/archive_test out/sample.dat
g++ $FLAGS -o out/jo-arc datbuild.cpp $SRC
# CLI smoke test on the synthetic archive written by the tests
./out/jo-arc qar-list out/sample.dat | grep -q '3 entries'
./out/jo-arc qar-check out/sample.dat | grep -q '3 ok, 0 failed'
./out/jo-arc qar-extract out/sample.dat 18e19c9e359926d7 out/sample-entry.bin >/dev/null
[ "$(cat out/sample-entry.bin)" = "ok" ]
./out/jo-arc qar-find out/sample.dat 6f6b | grep -q '1 entries match'
# Write commands: build a package from nothing, edit it, put it in an archive, read everything back
./out/jo-arc fpk-add - /Assets/test/a.fox2 out/sample-entry.bin out/t1.fpkd >/dev/null
./out/jo-arc fpk-add out/t1.fpkd /Assets/test/b.fox2 out/sample-entry.bin out/t2.fpkd >/dev/null
./out/jo-arc fpk-list out/t2.fpkd | grep -q '2 entries'
./out/jo-arc fpk-remove out/t2.fpkd /Assets/test/a.fox2 out/t3.fpkd >/dev/null
./out/jo-arc fpk-list out/t3.fpkd | grep -q '1 entries'
./out/jo-arc fpk-extract out/t3.fpkd /Assets/test/b.fox2 out/t3-entry.bin >/dev/null
cmp out/sample-entry.bin out/t3-entry.bin
if ./out/jo-arc fpk-remove out/t3.fpkd /Assets/test/nope.fox2 out/t4.fpkd 2>/dev/null; then echo "missing entry was accepted"; exit 1; fi
if ./out/jo-arc fpk-add out/t3.fpkd /Assets/test/c.fox2 out/sample-entry.bin out/t3.fpkd 2>/dev/null; then echo "same-file output was accepted"; exit 1; fi
./out/jo-arc qar-build out/built.dat 3011E0 0123456789abcdef=out/t3.fpkd fedcba9876543210=out/sample-entry.bin >/dev/null
./out/jo-arc qar-list out/built.dat | grep -q '2 entries'
./out/jo-arc qar-check out/built.dat | grep -q '2 ok, 0 failed'
./out/jo-arc qar-extract out/built.dat 0123456789abcdef out/back.fpkd >/dev/null
cmp out/back.fpkd out/t3.fpkd
if ./out/jo-arc qar-build out/dup.dat 3011E0 01=out/t3.fpkd 01=out/t3.fpkd 2>/dev/null; then echo "duplicate hash was accepted"; exit 1; fi
if command -v python3 >/dev/null 2>&1; then
  [ "$(python3 test/qar_reference.py)" = "$(sha256sum out/sample.dat | cut -d' ' -f1)" ]
  echo "reference writer matches"
fi
echo "CLI smoke test passed"
if command -v x86_64-w64-mingw32-g++ >/dev/null 2>&1; then
  x86_64-w64-mingw32-g++ $FLAGS -static -static-libgcc -static-libstdc++ -o out/jo-arc.exe datbuild.cpp $SRC -Wl,--no-insert-timestamp
  sha256sum out/jo-arc.exe
fi
sha256sum out/jo-arc
