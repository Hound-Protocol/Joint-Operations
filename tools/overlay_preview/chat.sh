#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-only WITH LicenseRef-JO-Steamworks-MGSV-exception
# Copyright (C) 2026 Hound Protocol and contributors
# Renders the loader's partner chat (jo_hud.h) in typical moments over a game picture:
#   tools/overlay_preview/chat.sh <out dir> [width height] [screenshot.png]     (needs g++ and Python with Pillow)
set -euo pipefail
cd "$(dirname "$0")/../.."
OUT=${1:-/tmp/chat-preview}; W=${2:-1920}; H=${3:-1080}; mkdir -p "$OUT"
g++ -std=c++17 -O2 -w -o "$OUT/chat_preview" tools/overlay_preview/chat_preview.cpp
"$OUT/chat_preview" "$OUT" "$W" "$H"
python3 - "$OUT" "$W" "$H" ${4:-} <<'PY'
import sys, glob, os
from PIL import Image, ImageDraw
d, W, H = sys.argv[1], int(sys.argv[2]), int(sys.argv[3])
def load(p):
    with open(p, "rb") as f:
        w, h = map(int, f.readline().split()); data = f.read()
    if not w or not h: return None
    im = Image.frombytes("RGBA", (w, h), data); px = im.load()
    for y in range(h):
        for x in range(w):
            R, G, B, A = px[x, y]
            if A and A < 255: px[x, y] = (min(255, R * 255 // A), min(255, G * 255 // A), min(255, B * 255 // A), A)
    return im
if len(sys.argv) > 4: bg0 = Image.open(sys.argv[4]).convert("RGB").resize((W, H), Image.LANCZOS)
else:
    bg0 = Image.new("RGB", (W, H), (40, 52, 48)); dr = ImageDraw.Draw(bg0)
    for i in range(0, W, 24): dr.line([(i, 0), (i - 200, H)], fill=(58, 72, 64), width=9)
for place in sorted(glob.glob(f"{d}/*.place")):
    n = os.path.basename(place)[:-6]; x, y = [int(float(v)) for v in open(place).read().split()]
    bg = bg0.copy().convert("RGBA"); im = load(f"{d}/{n}.chat.rgba")
    if im: bg.alpha_composite(im, (x, y))
    bg.convert("RGB").save(f"{d}/{n}.png"); print(f"{d}/{n}.png")
PY
