#!/usr/bin/env bash
# HUD Workbench: renders every HUD scene and builds a gallery page.
#   bash tools/hud-workbench/render.sh [out dir] [width height] [screenshot.png]
# Needs g++ and Python with Pillow. Opens nothing: open <out dir>/index.html yourself.
set -euo pipefail
cd "$(dirname "$0")/../.."
OUT=${1:-/tmp/hud-workbench}; W=${2:-1920}; H=${3:-1080}
bash tools/overlay_preview/hud.sh "$OUT" "$W" "$H" ${4:-} >/dev/null
python3 -I tools/hud-workbench/gallery.py "$OUT"
echo "open $OUT/index.html"
