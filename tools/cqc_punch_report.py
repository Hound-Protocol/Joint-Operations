#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Report the CQC punch test (F211, PR 430) from the RECEIVING PC's script-observer.log.

Reads `partner_act;` and `partner_overlay=` lines and answers the four test questions per punch
(remote act 113). Labels follow the project rule: OBSERVED = seen in the log, UNKNOWN = the log cannot show it.

  1. Does act 113 last as long as the map hold (150 ms)?          held_ms of the `edge=miss; remote=113` line.
  2. Does the candidate clip show the punch?                       UNKNOWN from logs. Needs video of the receiving PC.
  3. Is the clip interrupted, in conflict or replaced?             overlay events conflict/abort/lost/replay/released
                                                                   and any other overlay state or act edge in between.
  4. Same result host->guest and guest->host?                      run once per receiving PC and compare.

DirectMotion is NOT clip confirmation. `playing; ...; code_match=1; rec18=stateDirectPlay` only says the body entered
the DirectMotion state (every path entry plays through stateDirectPlay). It does not say the requested .gani was
found or that it is the right animation. This tool never reports a clip as confirmed.

Usage: cqc_punch_report.py <log file or folder> [...]   |   cqc_punch_report.py --selftest
No game files are read. Output carries no IP address, Steam ID or user name (it prints none).
"""
import os
import re
import sys

MAP_HOLD_MS = 150
STATE_DIRECT_PLAY = "0x81582ffa24b9"
BAD_EVENTS = {"conflict", "abort", "lost", "replay", "released", "stop_timeout", "unconsumed", "refused"}
ACT = re.compile(r"^partner_act; t=(\d+); edge=(remote|body|miss); remote=(\d+)\([^)]*\); body=(\d+)\([^)]*\); match_ms=(\S+?)(?:; held_ms=(\d+))?\s*$")
OVL = re.compile(r"^partner_overlay=(\w+); (.*)$")


def fields(text):
    out = {}
    for part in text.split("; "):
        if "=" in part:
            k, v = part.split("=", 1)
            out[k.strip()] = v.strip()
    return out


def parse(lines):
    eps, cur = [], None
    for raw in lines:
        line = raw.rstrip("\r\n")
        m = ACT.match(line)
        if m:
            t, edge, remote = int(m.group(1)), m.group(2), int(m.group(3))
            held = int(m.group(6)) if m.group(6) else None
            if edge == "remote":
                if cur is not None and cur["next_act"] is None:
                    cur["next_act"] = remote
                if remote == 113:
                    cur = {"t": t, "held": None, "next_act": None, "events": [], "other": [], "dm": False, "rec18": None}
                    eps.append(cur)
            elif edge == "miss" and remote == 113 and cur is not None and cur["held"] is None:
                cur["held"] = held
            continue
        m = OVL.match(line)
        if m and cur is not None:
            f = fields(m.group(2))
            state = f.get("state", "?")
            event = m.group(1)
            if state.startswith("snapcqc_"):
                cur["events"].append((event, state, f.get("reason", "-"), f.get("ms", "-")))
                if event == "playing":
                    cur["rec18"] = f.get("rec18")
                    if f.get("code_match") == "1" and f.get("rec18", "").lower() == STATE_DIRECT_PLAY:
                        cur["dm"] = True
            elif event not in ("capped",):
                cur["other"].append((event, state))
    return eps


def verdict(ep):
    held = ep["held"]
    if held is None:
        q1 = "open (no end line)"
    else:
        q1 = ("%d ms >= %d: hold met" if held >= MAP_HOLD_MS else "%d ms < %d: hold NOT met") % (held, MAP_HOLD_MS)
    names = [e[0] for e in ep["events"]]
    bad = [e for e in ep["events"] if e[0] in BAD_EVENTS]
    if not names:
        q3 = "overlay never started (map off, hold not met, or arbiter busy)"
    else:
        q3 = "events: " + ">".join(names)
        if bad:
            q3 += " | INTERRUPTED: " + ",".join("%s(%s)" % (e[0], e[2]) for e in bad)
        if ep["other"]:
            q3 += " | other overlay: " + ",".join("%s:%s" % o for o in ep["other"][:3])
        if ep["next_act"] is not None and "finished" not in names:
            q3 += " | next remote act %d before finished" % ep["next_act"]
    q2 = "DirectMotion OBSERVED (rec18=stateDirectPlay), clip UNKNOWN: needs video" if ep["dm"] else (
        "DirectMotion not seen; clip UNKNOWN: needs video")
    return q1, q2, q3


def report(path, eps):
    role = "host" if "-host-" in path else "join" if "-join-" in path else "?"
    direction = {"host": "guest->host", "join": "host->guest"}.get(role, "?")
    print("## %s (receiver log: %s, punch direction %s)" % (os.path.basename(os.path.dirname(path)) or path, role, direction))
    if not eps:
        print("No remote act 113 in this log.\n")
        return
    print("| # | t_ms | Q1 act 113 held | Q2 display | Q3 interruption |")
    print("|---|---|---|---|---|")
    for i, ep in enumerate(eps, 1):
        q1, q2, q3 = verdict(ep)
        print("| %d | %d | %s | %s | %s |" % (i, ep["t"], q1, q2, q3))
    held = [e["held"] for e in eps if e["held"] is not None]
    met = sum(h >= MAP_HOLD_MS for h in held)
    started = sum(1 for e in eps if e["events"])
    dm = sum(1 for e in eps if e["dm"])
    bad = sum(1 for e in eps if any(x[0] in BAD_EVENTS for x in e["events"]))
    print("\nSummary (%s): %d punches; hold met %d of %d; overlay started %d; DirectMotion observed %d; interrupted %d; "
          "clip confirmed: UNKNOWN (video needed).\n" % (direction, len(eps), met, len(held), started, dm, bad))


def files_in(arg):
    if os.path.isfile(arg):
        yield arg
        return
    for root, _, names in os.walk(arg):
        for n in names:
            if n == "script-observer.log":
                yield os.path.join(root, n)


def selftest():
    sample = [
        "partner_act; t=1000; edge=remote; remote=113(punch?); body=1(stand_idle); match_ms=pending",
        "partner_overlay=queued; state=snapcqc_s_new_com_asr_f1_st; loop=0; ms=0; setting=map",
        "partner_overlay=play; state=snapcqc_s_new_com_asr_f1_st; loop=0; source=map; reason=none; ms=150; gani=25",
        "partner_overlay=playing; state=snapcqc_s_new_com_asr_f1_st; loop=0; ms=16; rec18=0x81582ffa24b9; code_match=1; rec248=0x00",
        "partner_overlay=finished; state=snapcqc_s_new_com_asr_f1_st; loop=0; reason=ended; ms=700",
        "partner_act; t=1900; edge=miss; remote=113(punch?); body=1(stand_idle); match_ms=miss; held_ms=900",
        "partner_act; t=1900; edge=remote; remote=114(punch_combo?); body=1(stand_idle); match_ms=pending",
        "partner_act; t=5000; edge=remote; remote=113(punch?); body=1(stand_idle); match_ms=pending",
        "partner_overlay=conflict; state=snapcqc_s_new_com_asr_f1_st; loop=0; reason=cam_connect; ms=40",
        "partner_act; t=5090; edge=miss; remote=113(punch?); body=1(stand_idle); match_ms=miss; held_ms=90",
        "partner_act; t=7000; edge=remote; remote=113(punch?); body=1(stand_idle); match_ms=pending",
    ]
    eps = parse(sample)
    assert len(eps) == 3, eps
    a, b, c = eps
    assert a["held"] == 900 and a["dm"] and a["next_act"] == 114
    assert [e[0] for e in a["events"]] == ["queued", "play", "playing", "finished"]
    assert b["held"] == 90 and not b["dm"] and b["events"][0][0] == "conflict"
    assert c["held"] is None and not c["events"]
    q1, q2, q3 = verdict(a)
    assert "hold met" in q1 and "clip UNKNOWN" in q2 and "INTERRUPTED" not in q3
    q1, q2, q3 = verdict(b)
    assert "NOT met" in q1 and "DirectMotion not seen" in q2 and "INTERRUPTED: conflict(cam_connect)" in q3
    assert "open" in verdict(c)[0] and "never started" in verdict(c)[2]
    # A clip is never reported as confirmed, even with DirectMotion observed.
    assert all("confirmed" not in verdict(e)[1].replace("DirectMotion OBSERVED", "") for e in eps)
    print("cqc_punch_report selftest: ok")


def main(argv):
    if argv == ["--selftest"]:
        selftest()
        return 0
    if not argv:
        print(__doc__)
        return 2
    found = False
    for arg in argv:
        for p in sorted(files_in(arg)):
            found = True
            with open(p, errors="replace") as f:
                report(p, parse(f))
    if not found:
        print("No script-observer.log found.")
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
