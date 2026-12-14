# SPDX-License-Identifier: GPL-3.0-only WITH LicenseRef-JO-Steamworks-MGSV-exception
# Copyright (C) 2026 Hound Protocol and contributors
"""Turns the preview's raw images into PNGs: each state over a dark, busy backdrop (to show the glass), and one sheet."""
import sys, os, glob
from PIL import Image, ImageDraw, ImageFilter
out = sys.argv[1]
def load(p):
    with open(p, "rb") as f:
        w, h = map(int, f.readline().split()); data = f.read()
    im = Image.frombytes("RGBA", (w, h), data)
    # premultiplied to straight alpha
    px = im.load()
    for y in range(h):
        for x in range(w):
            r, g, b, a = px[x, y]
            if a: px[x, y] = (min(255, r * 255 // a), min(255, g * 255 // a), min(255, b * 255 // a), a)
    return im
def backdrop(w, h):
    bg = Image.new("RGB", (w, h), (52, 60, 50)); d = ImageDraw.Draw(bg)
    for i in range(0, w, 18): d.line([(i, 0), (i - 120, h)], fill=(70, 82, 66), width=7)
    d.ellipse([w * .55, -h * .4, w * 1.2, h * .9], fill=(150, 140, 110))
    return bg.filter(ImageFilter.GaussianBlur(3))
order = ["preparing", "searching", "retry", "connected", "done-ok", "failed", "nopartner", "lost", "running", "step", "again", "live", "partner"]
tiles = []
for n in order:
    im = load(f"{out}/{n}.rgba"); pad = 22
    bg = backdrop(im.width + pad * 2, im.height + pad * 2).convert("RGBA"); bg.alpha_composite(im, (pad, pad))
    bg.convert("RGB").save(f"{out}/overlay-{n}.png"); tiles.append(bg)
W = max(t.width for t in tiles); sheet = Image.new("RGB", (W * 2, sum(t.height for t in tiles[::2])), (20, 24, 26))
y = 0
for i in range(0, len(tiles), 2):
    sheet.paste(tiles[i], (0, y))
    if i + 1 < len(tiles): sheet.paste(tiles[i + 1], (W, y))
    y += tiles[i].height
sheet.save(f"{out}/overlay-sheet.png")
big = load(f"{out}/x15/searching.rgba"); bg = backdrop(big.width + 40, big.height + 40).convert("RGBA"); bg.alpha_composite(big, (20, 20)); bg.convert("RGB").save(f"{out}/overlay-searching-150.png")
print("wrote", len(order) + 2, "images to", out)
