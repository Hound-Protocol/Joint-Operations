"""Draws the JO_Workbench icon (no artwork, plain geometry) and writes icon.png and icon.ico.
Run: python3 make_icon.py   (needs Pillow)"""
import math
from PIL import Image, ImageDraw

BG, AMBER, FG = (12, 15, 16, 255), (201, 162, 74, 255), (233, 237, 238, 255)
S = 1024

def hexagon(cx, cy, r):
    return [(cx + r * math.cos(math.radians(60 * i - 90)), cy + r * math.sin(math.radians(60 * i - 90))) for i in range(6)]

img = Image.new("RGBA", (S, S), (0, 0, 0, 0))
d = ImageDraw.Draw(img)
d.rounded_rectangle([24, 24, S - 24, S - 24], radius=180, fill=BG, outline=(77, 90, 96, 255), width=12)
d.polygon(hexagon(S / 2, S / 2, 380), outline=AMBER, width=46)
# two stacked chevrons: the "joint" of two operators
for i, y in enumerate((395, 545)):
    w, h, t = 210, 120, 62
    col = AMBER if i == 0 else FG
    d.polygon([(S / 2 - w, y), (S / 2, y + h), (S / 2 + w, y), (S / 2 + w, y + t), (S / 2, y + h + t), (S / 2 - w, y + t)], fill=col)
img = img.resize((256, 256), Image.LANCZOS)
img.save("icon.png")
img.save("icon.ico", sizes=[(16, 16), (24, 24), (32, 32), (48, 48), (64, 64), (128, 128), (256, 256)])
print("icon.png, icon.ico written")
