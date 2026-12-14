#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only WITH LicenseRef-JO-Steamworks-MGSV-exception
# Copyright (C) 2026 Hound Protocol and contributors
"""Builds the HUD simulator: one self-contained HTML file (fonts embedded, both OFL; the loader's sounds embedded).
   python3 tools/hud-workbench/simulator.py <out file>      Open the file in any browser."""
import base64, sys, os
root = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..")
b64 = lambda p: base64.b64encode(open(os.path.join(root, p), "rb").read()).decode()
t = open(os.path.join(os.path.dirname(os.path.abspath(__file__)), "simulator.template.html"), encoding="utf-8").read()
t = t.replace("{{SAIRA}}", b64("native/loader/assets/SairaSemiCondensed-Medium.ttf")).replace("{{JBM}}", b64("native/loader/assets/JetBrainsMono-Regular.ttf"))
for n in "boot shutdown search connected failed marker chat click warning".split():
    t = t.replace("{{SND_%s}}" % n, b64("native/loader/assets/%s.wav" % n))
out = sys.argv[1] if len(sys.argv) > 1 else "hud-simulator.html"
open(out, "w", encoding="utf-8").write(t); print("wrote", out)
