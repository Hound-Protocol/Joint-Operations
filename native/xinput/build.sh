#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-only WITH LicenseRef-JO-Steamworks-MGSV-exception
# Copyright (C) 2026 Hound Protocol and contributors
# Builds out/xinput1_3.dll, the controller stand-in that counts the game rhythm (reproducible: no timestamp).
set -euo pipefail
cd "$(dirname "$0")"
mkdir -p out
x86_64-w64-mingw32-g++ -std=c++17 -O2 -Wall -Wextra -Wno-cast-function-type -shared -static -static-libgcc -static-libstdc++ \
  -o out/xinput1_3.dll xinput.cpp xinput1_3.def -Wl,--kill-at -Wl,--no-insert-timestamp
x86_64-w64-mingw32-objdump -p out/xinput1_3.dll | sed -n '/\[Ordinal\/Name Pointer\] Table/,/^$/p'
sha256sum out/xinput1_3.dll
