#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-only WITH LicenseRef-JO-Steamworks-MGSV-exception
# Copyright (C) 2026 Hound Protocol and contributors
# Builds dinput8.dll for 64-bit Windows with MinGW-w64 (Linux or WSL: apt install g++-mingw-w64-x86-64)
set -euo pipefail
cd "$(dirname "$0")"
mkdir -p out
x86_64-w64-mingw32-g++ -std=c++17 -O2 -Wall -Wextra -Wno-cast-function-type -shared -static -static-libgcc -static-libstdc++ \
  -o out/dinput8.dll loader.cpp assets.S dinput8.def -lbcrypt -lversion -ldbghelp -lpsapi -liphlpapi -lws2_32 -lgdi32 -luser32 -lwinmm -ldxguid -Wl,--kill-at -Wl,--no-insert-timestamp
x86_64-w64-mingw32-objdump -p out/dinput8.dll | sed -n '/Export Address Table/,/^$/p;/\[Ordinal\/Name Pointer\] Table/,/^$/p'
sha256sum out/dinput8.dll
