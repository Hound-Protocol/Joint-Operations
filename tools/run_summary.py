#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only WITH LicenseRef-JO-Steamworks-MGSV-exception
# Copyright (C) 2026 Hound Protocol and contributors
"""Summarise one live run from the loader's own logs, in a fixed shape (method idea from the DDT test records, own code).

Reads (text only, never a dump): jointops.log, and optionally manager-probe.log. Prints a Markdown summary:
hooks placed or not (and why), Lua chunks in order, player-instance setups per call, manager probe facts.
Names and numbers only. Steam IDs are masked, addresses and home folders are never printed.
Works the same on Linux and Windows (plain text, no OS calls).

  python3 tools/run_summary.py jointops.log [manager-probe.log]
  python3 tools/run_summary.py --self-test
"""
import re
import sys

STAMP = re.compile(r"^\d{4}-\d\d-\d\d \d\d:\d\d:\d\d\.\d{3}  (.*)$")
HOOK_PLACED = re.compile(r"^hook (.+?): placed \((\d+) bytes, observer only\)$")
HOOK_NOT = re.compile(r"^hook (.+?): (.*): not placed$")
CHUNK = re.compile(r"^hook: lua chunk #(\d+) name=(.*?) size=(\d+) kind=(\w+)(?: sha256=([0-9a-fA-F]{64}|unread))?$")
CREATE = re.compile(r"^hook: player instance setup #(\d+) package=(.*?) block size=(\S+)$")
STEAMID = re.compile(r"\b7656\d{13}\b")
PATHISH = re.compile(r"(/home/[^\s]+|/Users/[^\s]+|[A-Za-z]:\\\\?Users\\[^\s]+|\b\d{1,3}(?:\.\d{1,3}){3}\b)")
CHUNK_SHOW = 40


BUILD = re.compile(r"\b1\.0\.15\.\d\b")   # the game build number looks like an address, keep it


def clean(s):
    s = STEAMID.sub(lambda m: "7656..." + m.group(0)[-4:], s)
    keep = []
    s = BUILD.sub(lambda m: keep.append(m.group(0)) or "\x00", s)
    s = PATHISH.sub("(removed)", s)
    for k in keep:
        s = s.replace("\x00", k, 1)
    return s


def parse_log(lines):
    r = {"hooks_state": None, "placed": [], "not_placed": [], "chunks": [], "creates": [], "other_hooks": 0}
    for raw in lines:
        m = STAMP.match(raw.rstrip("\n"))
        if not m:
            continue
        t = m.group(1)
        if t.startswith("hooks: off"):
            r["hooks_state"] = "off"
        elif t.startswith("hooks: observer on"):
            r["hooks_state"] = "on"
        elif t.startswith("hooks: the game is not at its usual address"):
            r["hooks_state"] = "wrong base"
        elif HOOK_PLACED.match(t):
            g = HOOK_PLACED.match(t); r["placed"].append((g.group(1), int(g.group(2))))
        elif HOOK_NOT.match(t):
            g = HOOK_NOT.match(t); r["not_placed"].append((g.group(1), g.group(2)))
        elif CHUNK.match(t):
            g = CHUNK.match(t); r["chunks"].append({"n": int(g.group(1)), "name": g.group(2), "size": int(g.group(3)), "kind": g.group(4), "sha": g.group(5) or "none"})
        elif CREATE.match(t):
            g = CREATE.match(t); r["creates"].append({"n": int(g.group(1)), "package": g.group(2), "block": g.group(3)})
        elif t.startswith("hook"):
            r["other_hooks"] += 1
    return r


def parse_probe(text):
    """Keeps the LAST block (the probe writes only on change). Returns a dict of facts."""
    blocks = text.split("manager probe (read only")
    b = blocks[-1] if len(blocks) > 1 else ""
    f = {"blocks": max(0, len(blocks) - 1)}
    if not b:
        return f
    def grab(pat, cast=str):
        m = re.search(pat, b)
        return cast(m.group(1)) if m else None
    f["manager_found"] = grab(r"manager found: (.+)")
    f["flags"] = grab(r"flags (0x[0-9A-Fa-f]+)")
    f["online_bit"] = grab(r"online-mode bit 0x100: (\w+)")
    m = re.search(r"total (\d+), realized (\d+), elements (\d+), local index (\d+)", b)
    if m:
        f["total"], f["realized"], f["elements"], f["local"] = map(int, m.groups())
    f["consistent"] = grab(r"counts consistent: (\w+)")
    f["realized_ids"] = re.findall(r"^id (\d+): (not realized|realized as player \d+ in element \d+)$", b, re.M)
    m = re.search(r"parts-block controller: base slots (\d+), extra slots (\d+), slot states([\d ]*)", b)
    if m:
        f["base_slots"], f["extra_slots"] = int(m.group(1)), int(m.group(2)); f["slot_states"] = m.group(3).split()
    f["s_is_online"] = grab(r"S_IS_ONLINE byte: (-?\d+)")
    f["borrow"] = "avatar-borrow byte" in b
    f["stopped"] = grab(r"stopped: (.+)")
    return f


def summarize(log_lines, probe_text=None):
    r = parse_log(log_lines)
    o = ["# Run summary (from the loader's own logs)", "",
         "Labels: OBSERVED means a line in the log. Nothing here is an effect proof.", ""]
    o.append("## Hooks")
    o.append("- observer state: **%s**" % (r["hooks_state"] or "no hook line found (observe was not on, or an older loader)"))
    for n, k in r["placed"]:
        o.append("- `%s`: placed (%d bytes, observer only)" % (n, k))
    for n, why in r["not_placed"]:
        o.append("- `%s`: **not placed**: %s" % (n, clean(why)))
    if not r["placed"] and not r["not_placed"]:
        o.append("- no placement line")
    o.append("")
    o.append("## Lua chunks seen (%d logged)" % len(r["chunks"]))
    if r["chunks"]:
        o.append("| # | name | size | kind | sha256 (first 12) |")
        o.append("|---|---|---|---|---|")
        for c in r["chunks"][:CHUNK_SHOW]:
            o.append("| %d | %s | %d | %s | %s |" % (c["n"], clean(c["name"]), c["size"], c["kind"], c["sha"][:12]))
        if len(r["chunks"]) > CHUNK_SHOW:
            o.append("| ... | %d more not shown | | | |" % (len(r["chunks"]) - CHUNK_SHOW))
        names = {}
        for c in r["chunks"]:
            names.setdefault(c["name"], set()).add((c["size"], c["sha"]))
        diff = sorted(n for n, v in names.items() if len(v) > 1)
        if diff:
            o.append("")
            o.append("Same name, different content (size or hash): %s" % ", ".join("`%s`" % clean(n) for n in diff))
    o.append("")
    o.append("## Player-instance setups (%d logged)" % len(r["creates"]))
    if r["creates"]:
        o.append("| # | package | block size |")
        o.append("|---|---|---|")
        for c in r["creates"][:CHUNK_SHOW]:
            o.append("| %d | %s | %s |" % (c["n"], clean(c["package"]), c["block"]))
    o.append("")
    o.append("## Manager probe")
    if probe_text is None:
        o.append("- not provided")
    else:
        f = parse_probe(probe_text)
        if not f.get("blocks"):
            o.append("- no probe block in the file")
        else:
            o.append("- blocks written: %d (only on change)" % f["blocks"])
            if "total" in f:
                o.append("- last block: total %d, realized %d, elements %d, local index %d, consistent: %s" % (f["total"], f["realized"], f["elements"], f["local"], f.get("consistent")))
                o.append("- flags %s, online-mode bit: %s" % (f.get("flags"), f.get("online_bit")))
            else:
                o.append("- manager found: %s" % f.get("manager_found"))
            if f.get("realized_ids"):
                o.append("- ids: " + "; ".join("%s %s" % (a, b) for a, b in f["realized_ids"]))
            if "base_slots" in f:
                o.append("- parts-block controller: base slots %d, extra slots %d, slot states %s" % (f["base_slots"], f["extra_slots"], " ".join(f["slot_states"])))
            o.append("- S_IS_ONLINE byte: %s (the loader never sets it)" % f.get("s_is_online"))
            o.append("- avatar-borrow byte logged: %s" % ("yes" if f["borrow"] else "no"))
            if f.get("stopped"):
                o.append("- probe stopped: %s" % clean(f["stopped"]))
    return "\n".join(o) + "\n"


SELF_LOG = """2026-12-12 23:31:00.100  hooks: observer on ([hooks] observe=1): two pinned hooks that only log names and numbers; the game's data and arguments are not changed
2026-12-12 23:31:00.101  hook player_instance_setup: placed (6 bytes, observer only)
2026-12-12 23:31:00.102  hook luaext_loadbuffer: the first bytes are not the ones recorded for build 1.0.15.4 (found 48 89 5c 24 10 57): not placed
2026-12-12 23:31:05.000  hook: lua chunk #1 name=@Tpp/start.lua size=1234 kind=text sha256=1e9bc38cbf860b9ec31918b065f9b52476c549a782e0e7990bed8ce3868d2371
2026-12-12 23:31:05.010  hook: lua chunk #2 name=@Tpp/start.lua size=1235 kind=text sha256=2e9bc38cbf860b9ec31918b065f9b52476c549a782e0e7990bed8ce3868d2371
2026-12-12 23:31:05.020  hook: lua chunk #3 name=(none or not readable) size=50 kind=compiled
2026-12-12 23:31:06.000  hook: player instance setup #1 package=/Assets/tpp/pack/player/x.fpk block size=563200
2026-12-12 23:31:06.500  link: 7656119900000001 from 192.168.1.5 in C:\\Users\\bob\\x
2026-12-12 23:31:07.000  some other line
"""
SELF_PROBE = """manager probe (read only; nothing in the game was changed)
manager found: yes
flags 0x4 (online-mode bit 0x100: clear, host bit 4: set)
total 1, realized 1, elements 1, local index 0
counts consistent: yes
id 0: realized as player 0 in element 0
id 1: not realized
parts-block controller: base slots 2, extra slots 0, slot states 1 0
status S_IS_ONLINE byte: 0
stopped: 30 minutes passed
"""


def self_test():
    fails = []
    def check(c, msg):
        if not c:
            fails.append(msg)
    r = parse_log(SELF_LOG.splitlines())
    check(r["hooks_state"] == "on", "state")
    check(r["placed"] == [("player_instance_setup", 6)], "placed")
    check(len(r["not_placed"]) == 1 and r["not_placed"][0][0] == "luaext_loadbuffer" and "found 48 89" in r["not_placed"][0][1], "not placed reason")
    check([c["n"] for c in r["chunks"]] == [1, 2, 3] and r["chunks"][2]["sha"] == "none" and r["chunks"][0]["sha"].startswith("1e9bc3"), "chunks")
    check(r["creates"] == [{"n": 1, "package": "/Assets/tpp/pack/player/x.fpk", "block": "563200"}], "creates")
    check(parse_log(["garbage", "", "2026-12-12 23:31:00.100  "])["hooks_state"] is None, "garbage safe")
    out = summarize(SELF_LOG.splitlines(), SELF_PROBE)
    check("7656119900000001" not in out and "192.168" not in out and "bob" not in out, "privacy: nothing leaks")
    check("Same name, different content" in out and "@Tpp/start.lua" in out, "different content flagged")
    check("**not placed**" in out and "total 1, realized 1" in out and "base slots 2, extra slots 0" in out and "S_IS_ONLINE byte: 0" in out, "summary content")
    check("probe stopped: 30 minutes passed" in out, "stopped")
    check(clean("id 76561198000000001 at 10.0.0.2 in /home/forge/x") == "id 7656...0001 at (removed) in (removed)", "clean")
    check(clean("recorded for build 1.0.15.4 (found 48)") == "recorded for build 1.0.15.4 (found 48)", "build number kept")
    check("(removed)" not in summarize(SELF_LOG.splitlines(), SELF_PROBE) and "build 1.0.15.4" in summarize(SELF_LOG.splitlines(), SELF_PROBE), "sample has no false removal")
    f = parse_probe(SELF_PROBE + "manager probe (read only; nothing in the game was changed)\nmanager found: NO\n")
    check(f["blocks"] == 2 and f.get("manager_found") == "NO" and "total" not in f, "last block wins")
    check(parse_probe("nothing")["blocks"] == 0, "no block")
    empty = summarize([], None)
    check("no hook line found" in empty and "not provided" in empty, "empty input")
    big = "\n".join("2026-12-12 23:31:05.000  hook: lua chunk #%d name=a%d size=1 kind=text" % (i, i) for i in range(100))
    check("60 more not shown" in summarize(big.splitlines()), "chunk table is capped")
    for m in fails:
        print("FAIL:", m)
    print("run_summary self-test: %d failed" % len(fails))
    return 1 if fails else 0


def main(argv):
    if len(argv) >= 2 and argv[1] == "--self-test":
        return self_test()
    if len(argv) < 2:
        print(__doc__)
        return 2
    with open(argv[1], "r", encoding="utf-8", errors="replace") as fh:
        lines = fh.readlines()
    probe = None
    if len(argv) > 2:
        with open(argv[2], "r", encoding="utf-8", errors="replace") as fh:
            probe = fh.read()
    sys.stdout.write(summarize(lines, probe))
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
