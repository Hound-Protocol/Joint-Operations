#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-only WITH LicenseRef-JO-Steamworks-MGSV-exception
# Copyright (C) 2026 Hound Protocol and contributors
# Builds jo-linktest.exe (the Workbench's connection test) for 64-bit Windows with MinGW-w64. No console window.
set -euo pipefail
cd "$(dirname "$0")"
mkdir -p out
x86_64-w64-mingw32-g++ -std=c++17 -O2 -Wall -Wextra -Wno-cast-function-type -municode -mwindows -static -static-libgcc -static-libstdc++ \
  -I../loader -o out/jo-linktest.exe linktest.cpp -Wl,--no-insert-timestamp
sha256sum out/jo-linktest.exe
