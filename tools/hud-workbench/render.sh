#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-only WITH LicenseRef-JO-Steamworks-MGSV-exception
# Copyright (C) 2026 Hound Protocol and contributors
# HUD Workbench: renders everything a player sees and builds a gallery page.
#   bash tools/hud-workbench/render.sh [out dir] [width height] [screenshot.png]
# Needs g++ and Python with Pillow. Opens nothing: open <out dir>/index.html yourself.
set -euo pipefail
cd "$(dirname "$0")/../.."
OUT=${1:-/tmp/hud-workbench}; W=${2:-1920}; H=${3:-1080}; BG=${4:-}
mkdir -p "$OUT"
bash tools/overlay_preview/chat.sh "$OUT/chat" "$W" "$H" $BG >/dev/null                   # chat first: the panel scenes show it
bash tools/overlay_preview/hud.sh "$OUT" "$W" "$H" $BG >/dev/null                       # panels: banner, session, sync, controls, splash
g++ -std=c++17 -O1 -w -o "$OUT/marker_preview" tools/overlay_preview/marker_preview.cpp -I native/loader/test/shim -lpthread
"$OUT/marker_preview" "$OUT" "$W" "$H"                                                    # world: partner marker, pins, compass, build line
python3 -I tools/overlay_preview/hud_compose.py "$OUT" "$W" "$H" $BG >/dev/null
for f in "$OUT"/chat/chat-*.png; do cp "$f" "$OUT/hud-$(basename "$f")"; done
python3 -I tools/hud-workbench/simulator.py "$OUT/hud-simulator.html" >/dev/null
python3 -I tools/hud-workbench/gallery.py "$OUT"
echo "open $OUT/index.html"
