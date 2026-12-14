#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only WITH LicenseRef-JO-Steamworks-MGSV-exception
# Copyright (C) 2026 Hound Protocol and contributors
"""Turns our own Joint Operations mark (joint-operations-web: assets/brand/joint-operations-mark.svg) into the small
grey-and-alpha image the loader's HUD draws faintly behind its panels: native/loader/assets/jo-mark.bin.

Format: width and height as two little-endian 32-bit numbers, then width*height pairs of bytes (grey, alpha).
Usage: python3 tools/hud_logo/make.py <path to joint-operations-mark.svg>   (needs Playwright with Chrome, and Pillow)
The image is our own brand mark, made by hand (no generative AI)."""
import asyncio, io, pathlib, struct, sys
from PIL import Image
from playwright.async_api import async_playwright

H = 200
OUT = pathlib.Path(__file__).resolve().parents[2] / "native/loader/assets/jo-mark.bin"

async def render(svg):
    async with async_playwright() as p:
        b = await p.chromium.launch(executable_path="/usr/bin/google-chrome")
        pg = await b.new_page(viewport={"width": 400, "height": 400})
        await pg.set_content(f'<html><body style="margin:0;background:transparent"><img id="m" src="data:image/svg+xml;base64,'
                             + __import__("base64").b64encode(svg.encode()).decode() + f'" style="height:{H}px;display:block"></body></html>')
        png = await pg.locator("#m").screenshot(omit_background=True)
        await b.close()
    return png

def main():
    svg = pathlib.Path(sys.argv[1]).read_text()
    im = Image.open(io.BytesIO(asyncio.run(render(svg)))).convert("RGBA")
    w, h = im.size
    data = bytearray(struct.pack("<II", w, h))
    px = im.tobytes()
    for i in range(0, len(px), 4):
        r, g, b, a = px[i:i + 4]
        data += bytes(((r * 299 + g * 587 + b * 114) // 1000, a))
    OUT.write_bytes(data)
    print(f"{OUT}: {w}x{h}, {len(data)} bytes")

if __name__ == "__main__":
    main()
