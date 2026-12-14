#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-only WITH LicenseRef-JO-Steamworks-MGSV-exception
# Copyright (C) 2026 Hound Protocol and contributors
# Renders the in-game link window in every state, at 100% and 150% scaling, over a dark test backdrop:
#   tools/overlay_preview/preview.sh <out dir>        (needs g++ and Python with Pillow)
set -euo pipefail
cd "$(dirname "$0")/../.."
OUT=${1:-/tmp/overlay-preview}; mkdir -p "$OUT"
g++ -std=c++17 -O2 -w -o "$OUT/preview" tools/overlay_preview/preview.cpp
"$OUT/preview" "$OUT" 1 && mkdir -p "$OUT/x15" && "$OUT/preview" "$OUT/x15" 1.5
python3 tools/overlay_preview/compose.py "$OUT"
