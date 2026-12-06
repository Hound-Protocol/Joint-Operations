"""Lays the HUD preview's panels (hud_preview.cpp) over a game picture and saves one PNG per moment.
usage: python3 hud_compose.py <dir> <width> <height> [backdrop.png]  (a screenshot of your own; none is kept in the repo)"""
import sys, glob, os
from PIL import Image, ImageDraw
d, W, H = sys.argv[1], int(sys.argv[2]), int(sys.argv[3])
def load(p):
    with open(p, "rb") as f:
        w, h = map(int, f.readline().split()); data = f.read()
    if not w or not h: return None
    im = Image.frombytes("RGBA", (w, h), data)
    # premultiplied to straight alpha
    px = im.load()
    for y in range(h):
        for x in range(w):
            R, G, B, A = px[x, y]
            if A and A < 255: px[x, y] = (min(255, R * 255 // A), min(255, G * 255 // A), min(255, B * 255 // A), A)
    return im
if len(sys.argv) > 4:
    bg0 = Image.open(sys.argv[4]).convert("RGB").resize((W, H), Image.LANCZOS)
else:
    bg0 = Image.new("RGB", (W, H), (40, 52, 48)); dr = ImageDraw.Draw(bg0)
    for i in range(0, W, 24): dr.line([(i, 0), (i - 200, H)], fill=(58, 72, 64), width=9)
for place in sorted(glob.glob(f"{d}/*.place")):
    n = os.path.basename(place)[:-6]
    bx, by, px_, py, lx, ly, rx, ry, sx, sy = [int(float(v)) for v in open(place).read().split()]
    bg = bg0.copy().convert("RGBA")
    for part, (x, y) in (("splash", (sx, sy)), ("banner", (bx, by)), ("prompt", (px_, py)), ("left", (lx, ly)), ("right", (rx, ry))):
        im = load(f"{d}/{n}.{part}.rgba")
        if im: bg.alpha_composite(im, (x, y))
    bg.convert("RGB").save(f"{d}/hud-{n}.png")
    print(f"{d}/hud-{n}.png")
