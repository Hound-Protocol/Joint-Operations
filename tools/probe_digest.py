#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only WITH LicenseRef-JO-Steamworks-MGSV-exception
# Copyright (C) 2026 Hound Protocol and contributors
"""Short digest of probe reports: what each tester's session shows, in about 2 KB per report.

Usage:
  python3 tools/probe_digest.py JO-Report_*.zip [more.zip ...]

Reads the text files inside each zip in memory (summary.txt, jointops.log, link-status.txt, jointops-debug.log). It
never extracts the zip and never opens crash dumps (only their names and sizes are listed). Steam IDs in the logs are
already masked by the loader. The digest is for reading first; open the full log only when something looks odd.
"""
import re, sys, zipfile
from collections import Counter, OrderedDict
from datetime import datetime

LINE = re.compile(r"^(\d{4}-\d\d-\d\d \d\d:\d\d:\d\d)\.\d{3}  (.*)$")


def stamp(s):
    return datetime.strptime(s, "%Y-%m-%d %H:%M:%S")


def read(z, base):
    for n in z.namelist():
        if n.rsplit("/", 1)[-1] == base:
            return z.read(n).decode("utf-8", "replace")
    return ""


def last_session(log):
    i = log.rfind("Joint Operations loader ")
    if i < 0:
        return log
    return log[log.rfind("\n", 0, i) + 1:]


def digest(path):
    out = []
    with zipfile.ZipFile(path) as z:
        summ = read(z, "summary.txt")
        log = last_session(read(z, "jointops.log"))
        dbg = read(z, "jointops-debug.log")
        dumps = [(i.filename.rsplit("/", 1)[-1], i.file_size) for i in z.infolist() if i.filename.endswith(".dmp")]
    s = dict(l.split(": ", 1) for l in summ.splitlines() if ": " in l and not l.startswith("  "))
    lines = [(stamp(m.group(1)), m.group(2)) for m in map(LINE.match, log.splitlines()) if m]
    msgs = [m for _, m in lines]
    t0, t1 = (lines[0][0], lines[-1][0]) if lines else (None, None)
    plat = next((m.split(": ", 1)[1] for m in msgs if m.startswith("platform: ")), "?")
    out.append(f"## {s.get('tester', '?')} · {plat} · Probe {s.get('probe', '?')} · {s.get('JO_Workbench Probe ' + s.get('probe', ''), '').strip() or ''}".rstrip(" ·"))
    kit = re.search(r"\(app ([\d.]+)\)", summ)
    ld = re.search(r"Joint Operations loader ([\d.]+)", log)
    build = s.get("mgsvtpp.exe sha256", "")
    out.append(f"- kit: Workbench {kit.group(1) if kit else '?'}, loader {ld.group(1) if ld else '?'}; game {'1.0.15.4 pinned' if 'pinned' in build and 'NOT' not in build else 'NOT the pinned build' if build else '?'}")
    closed = any(m.startswith("game closing") for m in msgs)
    faults = sum(1 for m in msgs if m.startswith("crash: fault"))
    unh = sum(1 for m in msgs if "crash: UNHANDLED" in m)
    mins = int((t1 - t0).total_seconds() // 60) if t0 else 0
    out.append(f"- session: {mins} min, {'ended cleanly' if closed else 'did NOT end cleanly'}, faults {faults}, unhandled {unh}, dumps in report {len(dumps)}"
               + (f" ({', '.join(f'{n} {sz // 1024} KB' for n, sz in dumps)})" if dumps else ""))
    disp = [m for m in msgs if m.startswith("display: ")]
    if disp:
        out.append(f"- {disp[-1]}")
    # marks, loads, saves (one per burst of 3 s)
    marks = [t.strftime("%H:%M:%S") for t, m in lines if m.startswith("MARK ")]
    loads = sum(1 for m in msgs if re.match(r"LOAD \d+ start", m))
    saves, last = [], None
    for t, m in lines:
        if m.startswith("SAVE "):
            if not last or (t - last).total_seconds() > 3:
                saves.append(t)
            last = t
    out.append(f"- markers: F10 x{len(marks)}{' at ' + ' '.join(marks[:10]) if marks else ''}; loads {loads}; saves {len(saves)}"
               + (f" (first {saves[0]:%H:%M:%S}, gaps {', '.join(str(int((b - a).total_seconds())) + 's' for a, b in zip(saves, saves[1:]))[:120]})" if saves else ""))
    mem = [int(x) for x in re.findall(r"memory \([^)]*\): working set (\d+) MB", log)]
    if mem:
        out.append(f"- memory: working set {mem[0]} → peak {max(mem)} MB")
    # link
    res = [m for m in msgs if m.startswith("link: RESULT") or m.startswith("link: QUALITY")]
    if res:
        out.append("- link:")
        for m in res[-6:]:
            m = re.sub(r"^link: RESULT \S+ ", "RESULT ", m)
            m = re.sub(r", round trip min ([\d.]+) / avg [\d.]+ / max [\d.]+ ms", r", rtt min \1 ms", m)
            out.append(f"  - {m[6:] if m.startswith('link: ') else m}")
    elif any(m.startswith("link: started") for m in msgs):
        why = [m for m in msgs if "session ended by" in m]
        out.append(f"- link: no result; {len([m for m in msgs if 'link: attempt' in m])} attempts; last: {why[-1][6:120] if why else 'none'}")
    lost = sum(1 for m in msgs if m.startswith("link: LOST"))
    pv = sorted({re.search(r"partner runs loader (\S+)", m).group(1) for m in msgs if "partner runs loader" in m})
    if lost or pv:
        out.append(f"- link extras: lost {lost}×; partner loaders {', '.join(pv) or 'same'}")
    # probe 6: the last line of each kind, shortened
    kinds = OrderedDict()
    skip = ("section ", "layout", "wrapper: section", "wrapper: entropy", "saves: watching")
    for m in msgs:
        if m.startswith("probe6: ") and not m[8:].startswith(skip):
            kinds[re.split(r" \(|:", m[8:], maxsplit=1)[0]] = m[8:]
    for k, m in kinds.items():
        if k == "busy threads":
            m = m.split("; ", 2)[0] + "; " + m.split("; ")[1] if "; " in m else m
        out.append(f"- p6 {m[:230]}")
    # probe 7-1A: the findings lines (camera hunt, instances, pose, aim, clock, environment, area), shortened
    p7 = OrderedDict()
    for m in msgs:
        mm = re.match(r"(p7(?:cam|inst|pose|aim|time|env|area)?): (.*)", m)
        if mm and not mm.group(2).startswith(("heap scan started", "pan:")):
            p7[(mm.group(1), re.split(r"[ :(]", mm.group(2), maxsplit=1)[0])] = m
    for m in list(p7.values())[-24:]:
        out.append(f"- {m[:220]}")
    rh = [m for m in msgs if m.startswith("rhythm (")]
    if rh:
        rates = [float(x) for x in re.findall(r"read ([\d.]+) times a second", " ".join(rh))]
        st = sum(int(x) for x in re.findall(r"stalls (\d+)", " ".join(rh)))
        out.append(f"- rhythm: {len(rh)} samples, reads/s median {sorted(rates)[len(rates) // 2] if rates else '?'}, stalls {st}; last: {rh[-1][:160]}")
    # anything unusual, once each
    odd = Counter()
    for m in msgs:
        if re.search(r"WARNING|ERROR|FAIL|UNHANDLED|crash: fault|could not|cannot|not loaded", m) and not m.startswith("link: RESULT"):
            odd[re.sub(r"\d+", "#", m)[:150]] += 1
    if odd:
        out.append("- unusual:")
        out += [f"  - {k}{f' (x{n})' if n > 1 else ''}" for k, n in odd.most_common(8)]
    if dbg.strip():
        uniq = OrderedDict((re.sub(r"^\[[^\]]*\]\[[^\]]*\] ", "", l)[:110], 1) for l in dbg.splitlines() if l.strip())
        out.append(f"- debug log: {len(dbg.splitlines())} lines; " + " | ".join(list(uniq)[:3]))
    return "\n".join(out), {"addr": next((m for m in msgs if "load address" in m), ""), "blocks": next((re.sub(r", overall \w+.*", "", m.split("first at ")[-1]) for m in reversed(msgs) if "code fingerprint" in m and "first at" in m), "")}


def main(paths):
    if not paths:
        print(__doc__); return 2
    shared = []
    for p in paths:
        text, facts = digest(p)
        print(text + "\n")
        shared.append(facts)
    if len(shared) > 1:
        same = lambda k: len({f[k] for f in shared if f[k]}) <= 1
        print(f"## Across {len(shared)} reports: load address {'same' if same('addr') else 'DIFFERS'}; changed code blocks {'same' if same('blocks') else 'DIFFER'}")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
