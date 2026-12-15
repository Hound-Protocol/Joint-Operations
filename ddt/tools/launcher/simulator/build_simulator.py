#!/usr/bin/env python3
"""Builds launcher-simulator.html: one self-contained page (fonts and logo embedded) that mirrors the launcher's
look so it can be tuned in a browser. Run from anywhere: python3 ddt/tools/launcher/simulator/build_simulator.py"""
import base64, pathlib
here = pathlib.Path(__file__).resolve().parent
launcher = here.parents[2] / "native" / "launcher"
b64 = lambda p: base64.b64encode(p.read_bytes()).decode()
s = (here / "template.html").read_text()
s = s.replace("@@MONO@@", b64(launcher / "fonts" / "ShareTechMono-Regular.ttf"))
s = s.replace("@@BODY@@", b64(launcher / "fonts" / "BarlowSemiCondensed-Regular.ttf"))
s = s.replace("@@LOCKUP@@", b64(launcher / "resources" / "jo_lockup.svg"))
s = s.replace("@@HPMARK@@", b64(launcher / "resources" / "hp_mark.svg"))
(here / "launcher-simulator.html").write_text(s)
print("wrote", here / "launcher-simulator.html")
