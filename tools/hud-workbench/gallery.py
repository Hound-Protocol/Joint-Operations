#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only WITH LicenseRef-JO-Steamworks-MGSV-exception
# Copyright (C) 2026 Hound Protocol and contributors
"""Builds index.html in the output folder: every HUD scene with its description, grouped.
usage: python3 -I tools/hud-workbench/gallery.py <out dir>   (run after tools/overlay_preview/hud.sh <out dir>)"""
import html, json, os, sys
out = sys.argv[1]
here = os.path.dirname(os.path.abspath(__file__))
data = json.load(open(os.path.join(here, "scenes.json")))
have = {f[4:-4] for f in os.listdir(out) if f.startswith("hud-") and f.endswith(".png")}
known = {s["name"] for g in data["groups"] for s in g["scenes"]}
groups = list(data["groups"])
extra = sorted(have - known)
if extra: groups.append({"title": "Not described yet (add them to scenes.json)", "scenes": [{"name": n, "text": ""} for n in extra]})
p = ["<!doctype html><meta charset=utf-8><title>HUD Workbench</title>",
     "<style>body{background:#0a1214;color:#e9ece6;font:15px/1.4 system-ui,sans-serif;margin:24px}h1{color:#f2c14e;letter-spacing:.1em}h2{color:#f2c14e;margin-top:36px}",
     ".g{display:grid;grid-template-columns:repeat(auto-fill,minmax(560px,1fr));gap:18px}figure{margin:0;background:#101a1c;padding:10px;border:1px solid #2a3a3c}",
     "img{width:100%;display:block}figcaption{margin-top:6px}b{color:#a0dca0}small{color:#8a9a96}</style>",
     "<h1>HUD WORKBENCH</h1><p><small>Rendered by the loader's own drawing code (native/loader/jo_hud.h). Sample values over a placeholder background.</small></p>"]
for g in groups:
    items = [s for s in g["scenes"] if s["name"] in have]
    if not items: continue
    p.append("<h2>%s</h2><div class=g>" % html.escape(g["title"]))
    for s in items:
        p.append("<figure><img src='hud-%s.png' alt=''><figcaption><b>%s</b> %s</figcaption></figure>" % (html.escape(s["name"]), html.escape(s["name"]), html.escape(s["text"])))
    p.append("</div>")
open(os.path.join(out, "index.html"), "w").write("\n".join(p))
print("wrote %s/index.html (%d scenes)" % (out, len(have)))
