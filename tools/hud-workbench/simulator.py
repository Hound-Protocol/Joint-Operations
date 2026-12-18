#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only WITH LicenseRef-JO-Steamworks-MGSV-exception
# Copyright (C) 2026 Hound Protocol and contributors
"""Builds the HUD simulator: one self-contained HTML file (fonts embedded, both OFL; the loader's sounds embedded).
   python3 tools/hud-workbench/simulator.py <out file>      Open the file in any browser.
   python3 tools/hud-workbench/simulator.py --silver <out file>   The Silver HUD (DDT base): status line, toasts, SYNC panel, sound map."""
import base64, sys, os
root = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..")
b64 = lambda p: base64.b64encode(open(os.path.join(root, p), "rb").read()).decode()
silver = "--silver" in sys.argv
args = [a for a in sys.argv[1:] if a != "--silver"]
here = os.path.dirname(os.path.abspath(__file__))
t = open(os.path.join(here, "simulator-silver.template.html" if silver else "simulator.template.html"), encoding="utf-8").read()
t = t.replace("{{SAIRA}}", b64("native/loader/assets/SairaSemiCondensed-Medium.ttf")).replace("{{JBM}}", b64("native/loader/assets/JetBrainsMono-Regular.ttf"))
t = t.replace("{{STM}}", b64("tools/hud-workbench/fonts/share-tech-mono-regular.woff")).replace("{{BAR}}", b64("tools/hud-workbench/fonts/barlow-semi-condensed-regular.woff")).replace("{{BARM}}", b64("tools/hud-workbench/fonts/barlow-semi-condensed-medium.woff"))
if silver:
    names = "boot shutdown search connected failed warning done step copy notify tick complete chat".split()
    t = t.replace("{{SOUNDS}}", ",".join("%s:'%s'" % (n, b64("native/loader/assets/%s.wav" % n)) for n in names))
else:
    for n in "boot shutdown search connected failed marker chat click warning".split():
        t = t.replace("{{SND_%s}}" % n, b64("native/loader/assets/%s.wav" % n))
out = args[0] if args else ("hud-simulator-silver.html" if silver else "hud-simulator.html")
open(out, "w", encoding="utf-8").write(t); print("wrote", out)
