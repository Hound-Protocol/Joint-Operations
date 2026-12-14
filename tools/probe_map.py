#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only WITH LicenseRef-JO-Steamworks-MGSV-exception
# Copyright (C) 2026 Hound Protocol and contributors
"""Turn a probe report (zip, or jointops.log) into a readable map of the game: build, layout, imports grouped by
purpose, the Steam interface probe, and a timeline of threads, modules, memory and the tester's markers.

Usage:
  python3 tools/probe_map.py JO-Report_Probe-4-0A_<name>_<time>.zip [--out map.md]
  python3 tools/probe_map.py path/to/jointops.log

Reads only text logs from the report. Crash dumps are never opened by this tool. The output holds facts about how
the game runs (names of Windows and Steam functions, offsets, timings), no game files or game code.
"""
import io, re, sys, zipfile
from datetime import datetime

LINE = re.compile(r"^(\d{4}-\d\d-\d\d \d\d:\d\d:\d\d\.\d{3})  (.*)$")
# What an imported DLL tells us about the game, for the map's "imports by purpose" table
PURPOSE = [
    ("Networking", r"ws2_32|wsock32|winhttp|wininet|iphlpapi|dnsapi|mswsock"),
    ("Steam", r"steam_api"),
    ("Graphics", r"d3d|dxgi|opengl|nvapi|d3dcompiler"),
    ("Audio", r"xaudio|dsound|winmm|msacm|mmdevapi"),
    ("Input", r"dinput|xinput|hid"),
    ("Media", r"mfplat|mfreadwrite|mfuuid|avrt"),
    ("Runtime", r"msvc|vcruntime|ucrt|api-ms-win-crt"),
    ("System", r"kernel32|user32|gdi32|advapi32|shell32|ole32|oleaut32|shlwapi|version|psapi|setupapi|imm32|crypt|bcrypt|dbghelp"),
]


def read_logs(path):
    """Returns {name: text} for jointops.log (and the previous session's log if present)."""
    if path.endswith(".zip"):
        with zipfile.ZipFile(path) as z:
            out = {}
            for n in z.namelist():
                base = n.rsplit("/", 1)[-1]
                if base in ("jointops.log", "jointops.previous.log", "summary.txt"):
                    out[base] = z.read(n).decode("utf-8", "replace")
            return out
    return {"jointops.log": open(path, encoding="utf-8", errors="replace").read()}


def parse(text):
    rows = []
    for l in text.splitlines():
        m = LINE.match(l)
        if m:
            rows.append((datetime.strptime(m.group(1), "%Y-%m-%d %H:%M:%S.%f"), m.group(2)))
    return rows


def purpose(dll):
    d = dll.lower()
    for name, rx in PURPOSE:
        if re.search(rx, d):
            return name
    return "Other"


def build_map(rows, title):
    if not rows:
        return f"## {title}\n\nNo loader lines in this log.\n"
    t0 = rows[0][0]
    ts = lambda t: f"{int((t - t0).total_seconds() // 60):02d}:{int((t - t0).total_seconds() % 60):02d}"
    get = lambda prefix: [m for _, m in rows if m.startswith(prefix)]
    md = [f"## {title}", ""]
    head = [m for m in get("Joint Operations loader")] + get("platform:") + get("file version:") + get("build check:") + get("crash handler:")
    md += [f"- {m}" for m in head] + [""]

    # layout
    secs = [m[len("map: section "):] for m in get("map: section ")]
    img = get("map: image base")
    if img or secs:
        md += ["### Layout of the game's executable", ""]
        md += [f"- {img[0][5:]}" for _ in img[:1]]
        md += [f"- {m[5:]}" for m in get("map: TLS")]
        if secs:
            md += ["", "| Section | Offset | Size | Access |", "|---|---|---|---|"]
            for s in secs:
                p = s.split()
                if len(p) >= 5:
                    md.append(f"| `{p[0]}` | {p[1]} | {p[2]} {p[3]} | {p[4]} |")
        md.append("")

    # imports
    totals = {}
    names = {}
    for m in get("map: import "):
        body = m[len("map: import "):]
        if " total " in body and ":" not in body:
            dll, n = body.rsplit(" total ", 1)
            totals[dll] = int(n)
        elif ": " in body:
            dll, funcs = body.split(": ", 1)
            names.setdefault(dll, []).extend(funcs.split())
    if totals:
        md += ["### What the game imports, by purpose", "", "| Purpose | DLLs (functions) |", "|---|---|"]
        groups = {}
        for dll, n in totals.items():
            groups.setdefault(purpose(dll), []).append(f"{dll} ({n})")
        for g in [p[0] for p in PURPOSE] + ["Other"]:
            if g in groups:
                md.append(f"| {g} | {', '.join(sorted(groups[g]))} |")
        md.append("")
        for g in ("Networking", "Steam"):
            for dll in sorted(d for d in names if purpose(d) == g):
                md += [f"<details><summary>{dll}: {len(names[dll])} functions</summary>", "", " ".join(f"`{f}`" for f in names[dll]), "", "</details>", ""]

    # steam
    st = [m for _, m in rows if m.startswith(("steam: Steam API is up", "steam: no Steam pipe", "steam: probing", "steam: probe ", "steam: interface "))]
    if st:
        md += ["### Steam interfaces from inside the game (R13 step 2)", ""] + [f"- {m[7:]}" for m in st] + [""]

    # thread names and network shape
    names = [m for m in get("thread name (")]
    if names:
        md += ["### Thread names", ""] + [f"- {m[len('thread name '):]}" for m in names] + [""]
    net = [(t_, m) for t_, m in rows if m.startswith("net (")]
    if net:
        md += ["### Network shape (remote addresses shown as categories only)", "", "| Time | Sockets |", "|---|---|"]
        md += [f"| {ts(t_)} | {m.split(': ', 1)[1] if ': ' in m else m} |" for t_, m in net] + [""]

    # handshake (Probe 5)
    hs = [(t_, m) for t_, m in rows if m.startswith("handshake")]
    if hs:
        md += ["### Steam handshake", "", "| Time | Event |", "|---|---|"] + [f"| {ts(t_)} | {m.replace('|', '/')} |" for t_, m in hs] + [""]
    loads = [m for m in get("LOAD ") if " end " in m]
    if loads:
        md += ["### Loads (automatic)", ""] + [f"- {m}" for m in loads] + [""]

    # timeline
    events = []
    for t, m in rows:
        if m.startswith("MARK ") or m.startswith("LOAD ") or m.startswith("handshake: RESULT"):
            events.append((t, "**" + m + "**"))
        elif m.startswith("memory step") or m.startswith("focus:") or m.startswith("handshake: started") or m.startswith("handshake: first"):
            events.append((t, m))
        elif m.startswith("threads (") and not m.startswith("threads (start)"):
            events.append((t, m))
        elif m.startswith("modules (") and "(start)" not in m:
            events.append((t, m))
        elif m.startswith("net ("):
            events.append((t, m))
        elif m.startswith("memory ("):
            events.append((t, m))
        elif m.startswith("crash:") and ("fault" in m or "UNHANDLED" in m):
            events.append((t, m))
        elif m.startswith("game closing") or m.startswith("game called DirectInput8Create"):
            events.append((t, m))
    start_threads = get("threads (start)")
    if start_threads:
        md += ["### Threads at start", "", start_threads[0], ""]
    if events:
        md += ["### Timeline", "", "| Time | Event |", "|---|---|"]
        md += [f"| {ts(t)} | {e.replace('|', '/')} |" for t, e in events]
        md.append("")
    marks = len(get("MARK "))
    md += [f"Session length: {ts(rows[-1][0])} · markers: {marks} · ended cleanly: {'yes' if get('game closing') else 'no'}", ""]
    return "\n".join(md)


def main():
    args = [a for a in sys.argv[1:] if not a.startswith("--")]
    out = sys.argv[sys.argv.index("--out") + 1] if "--out" in sys.argv else None
    args = [a for a in args if a != out]
    if len(args) != 1:
        sys.exit(__doc__)
    logs = read_logs(args[0])
    md = ["# Game map from a probe report", "", f"Source: `{args[0].rsplit('/', 1)[-1]}`", ""]
    if "summary.txt" in logs:
        keep = [l for l in logs["summary.txt"].splitlines() if l.split(":")[0] in ("probe", "tester", "os", "mgsvtpp.exe sha256", "loader embedded")]
        md += [f"- {l}" for l in keep] + [""]
    md.append(build_map(parse(logs.get("jointops.log", "")), "This session"))
    if logs.get("jointops.previous.log"):
        md.append(build_map(parse(logs["jointops.previous.log"]), "Previous session"))
    text = "\n".join(md)
    if out:
        open(out, "w", encoding="utf-8").write(text)
        print(f"Map written to {out}")
    else:
        print(text)


if __name__ == "__main__":
    main()
