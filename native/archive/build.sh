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
