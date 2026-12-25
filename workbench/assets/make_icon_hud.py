# SPDX-License-Identifier: GPL-3.0-only WITH LicenseRef-JO-Steamworks-MGSV-exception
# Copyright (C) 2026 Hound Protocol and contributors
# Generator for the JO_Workbench icon (Probe 5-1A): needs Playwright and a checkout of joint-operations-web next to this repository (its brand mark and font). Run: python3 make_icon_hud.py; it writes /tmp/icon/icon-a-1024.png, from which icon.png, icon-256.png, icon-512.png and icon.ico are scaled.
"""JO_Workbench app icon, in the Joint Operations website's style: slate panel, white HUD corner brackets, orange accent,
the Joint Operations shield. Two variants for review. Drawn in code."""
import asyncio, base64, io, pathlib
from playwright.async_api import async_playwright
from PIL import Image
S = str(pathlib.Path(__file__).resolve().parents[3] / "joint-operations-web" / "site" / "assets")
JOC_MARK = base64.b64encode(pathlib.Path(f"{S}/brand/joint-operations-mark.svg").read_bytes()).decode()
JOW = base64.b64encode(pathlib.Path(f"{S}/brand/joint-operations-mark-white.svg").read_bytes()).decode()
MONO = base64.b64encode(open(f"{S}/fonts/share-tech-mono-regular.woff", "rb").read()).decode()
CSS = f"@font-face{{font-family:Mono;src:url(data:font/woff;base64,{MONO}) format('woff')}}"
BG, BG2, LINE, JOC, AMB = "#0c0f10", "#161d20", "#2c3538", "#f28c28", "#c9a24a"
def corners(inset, c, w, col="#fff", op=.85):
    a, b = inset, 1024 - inset
    return "".join(f'<path d="{d}" fill="none" stroke="{col}" stroke-width="{w}" opacity="{op}" stroke-linecap="square"/>' for d in
                   [f"M{a} {a+c}V{a}H{a+c}", f"M{b-c} {a}H{b}V{a+c}", f"M{b} {b-c}V{b}H{b-c}", f"M{a+c} {b}H{a}V{b-c}"])
DEFS = f"""<defs><linearGradient id="bg" x1="0" y1="0" x2="0" y2="1"><stop offset="0" stop-color="{BG2}"/><stop offset="1" stop-color="{BG}"/></linearGradient>
<filter id="tint"><feColorMatrix type="matrix" values="0 0 0 0 0.949  0 0 0 0 0.549  0 0 0 0 0.157  0 0 0 1 0"/></filter>
<filter id="glow" x="-20%" y="-20%" width="140%" height="140%"><feGaussianBlur stdDeviation="18" result="b"/><feMerge><feMergeNode in="b"/><feMergeNode in="SourceGraphic"/></feMerge></filter>
<pattern id="grid" width="64" height="64" patternUnits="userSpaceOnUse"><path d="M64 0H0V64" fill="none" stroke="#fff" stroke-opacity=".04" stroke-width="3"/></pattern></defs>"""
def base(inner):
    return f"""<svg xmlns="http://www.w3.org/2000/svg" width="1024" height="1024" viewBox="0 0 1024 1024">{DEFS}
<rect x="40" y="40" width="944" height="944" rx="120" fill="url(#bg)"/><rect x="40" y="40" width="944" height="944" rx="120" fill="url(#grid)"/>
<rect x="42" y="42" width="940" height="940" rx="118" fill="none" stroke="{LINE}" stroke-width="6"/>{inner}</svg>"""
A = base(f'<image href="data:image/svg+xml;base64,{JOC_MARK}" x="212" y="210" width="600" height="555"/>'
         + corners(130, 150, 30) + f'<rect x="300" y="826" width="424" height="26" fill="{JOC}"/>')
B = base(corners(130, 150, 30) +
         f'<image href="data:image/svg+xml;base64,{JOW}" x="262" y="160" width="500" height="462" filter="url(#tint)"/>' +
         f'<text x="512" y="806" text-anchor="middle" font-family="Mono" font-size="150" letter-spacing="26" fill="#e9edee">WB</text>' +
         f'<rect x="130" y="130" width="22" height="764" fill="{JOC}"/>')
async def main():
    async with async_playwright() as p:
        b = await p.chromium.launch(); pg = await b.new_page(viewport={"width": 1024, "height": 1024})
        out = {}
        for n, svg in [("a", A), ("b", B)]:
            await pg.set_content(f"<html><head><style>{CSS} body{{margin:0;background:transparent}}</style></head><body>{svg}</body></html>"); await pg.wait_for_timeout(300)
            im = Image.open(io.BytesIO(await pg.screenshot(omit_background=True))).convert("RGBA"); im.save(f"/tmp/icon/icon-{n}-1024.png"); out[n] = im
        await b.close()
    sheet = Image.new("RGB", (2 * 420 + 40, 380), (230, 232, 235)); dark = Image.new("RGB", (2 * 420 + 40, 380), (32, 34, 37))
    for k, (n, im) in enumerate(out.items()):
        x = 20 + k * 420
        for sheetimg in (sheet, dark):
            big = im.resize((256, 256), Image.LANCZOS); sheetimg.paste(big, (x, 20), big)
            for j, s in enumerate([16, 24, 32, 48, 64]):
                sm = im.resize((s, s), Image.LANCZOS); sheetimg.paste(sm, (x + 270 + (0 if j < 5 else 0), 20 + sum([16, 24, 32, 48, 64][:j]) + j * 8), sm)
    both = Image.new("RGB", (sheet.width, 760)); both.paste(sheet, (0, 0)); both.paste(dark, (0, 380)); both.save("/tmp/icon/compare.png")
asyncio.run(main())
