#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only WITH LicenseRef-JO-Steamworks-MGSV-exception
# Copyright (C) 2026 Hound Protocol and contributors
"""HUD Workbench checks (no game needed). Run after render.sh:
   python3 tools/hud-workbench/check.py <render dir>            compare every scene with tools/hud-workbench/golden.json
   python3 tools/hud-workbench/check.py <render dir> --update   accept the current pictures as the new golden set
Also fails when a scene in hud_preview.cpp has no description in scenes.json, so the gallery cannot drift."""
import hashlib, json, os, re, sys, glob
here = os.path.dirname(os.path.abspath(__file__)); root = os.path.join(here, "..", "..")
out = sys.argv[1]; upd = "--update" in sys.argv
gold_p = os.path.join(here, "golden.json")
# pixel hash of each picture (the PNG bytes can differ by library version, the pixels do not)
from PIL import Image
now = {}
for f in sorted(glob.glob(os.path.join(out, "hud-*.png"))):
    im = Image.open(f).convert("RGB"); now[os.path.basename(f)[4:-4]] = hashlib.sha256(im.tobytes()).hexdigest()[:16]
bad = []
src = open(os.path.join(root, "tools/overlay_preview/hud_preview.cpp")).read()
m = re.search(r"const char \*scenes\[\] = \{(.*?)\};", src, re.S); listed = re.findall(r'"([^"]+)"', m.group(1)) if m else []
desc = {s["name"] for g in json.load(open(os.path.join(here, "scenes.json")))["groups"] for s in g["scenes"]}
for n in listed:
    if n not in desc: bad.append("scene without a description in scenes.json: " + n)
if upd:
    json.dump(now, open(gold_p, "w"), indent=1, sort_keys=True); print("golden updated:", len(now), "scenes")
else:
    gold = json.load(open(gold_p)) if os.path.exists(gold_p) else {}
    for n, h in now.items():
        if n not in gold: bad.append("new scene, no golden picture yet: " + n)
        elif gold[n] != h: bad.append("picture changed: " + n)
    for n in gold:
        if n not in now: bad.append("golden scene not rendered: " + n)
    print("scenes:", len(now), "problems:", len(bad))
for b in bad: print(" -", b)
sys.exit(1 if bad and not upd else 0)
