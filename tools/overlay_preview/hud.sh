#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-only WITH LicenseRef-JO-Steamworks-MGSV-exception
# Copyright (C) 2026 Hound Protocol and contributors
# Renders the loader's probe HUD (jo_hud.h) in typical moments over a game picture:
#   tools/overlay_preview/hud.sh <out dir> [width height] [screenshot.png]     (needs g++ and Python with Pillow)
set -euo pipefail
cd "$(dirname "$0")/../.."
OUT=${1:-/tmp/hud-preview}; W=${2:-1920}; H=${3:-1080}; mkdir -p "$OUT"
g++ -std=c++17 -O2 -w -o "$OUT/hud_preview" tools/overlay_preview/hud_preview.cpp
"$OUT/hud_preview" "$OUT" "$W" "$H"
python3 tools/overlay_preview/hud_compose.py "$OUT" "$W" "$H" ${4:-}
