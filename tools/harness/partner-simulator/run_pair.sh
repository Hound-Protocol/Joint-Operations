#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-only WITH LicenseRef-JO-Steamworks-MGSV-exception
# Copyright (C) 2026 Hound Protocol and contributors
# Runs two Packline peers against each other on this PC and checks the result. Harness only; no game, no Steam.
# usage: run_pair.sh [seconds] [loss%] [delay ms] [jitter ms]
set -u
HERE="$(cd "$(dirname "$0")" && pwd)"; BIN="${PK_PEER:-/tmp/pk_peer}"
[ -x "$BIN" ] || g++ -std=c++17 -O1 -Wall -Wextra -o "$BIN" "$HERE/pk_peer.cpp" -I "$HERE/../../../native/loader" || exit 2
S="${1:-8}"; L="${2:-0}"; D="${3:-0}"; J="${4:-0}"
A=76561198000000001; B=76561198000000002
"$BIN" --me $A --partner $B --port 47001 --to 47002 --seconds "$S" --loss "$L" --delay "$D" --jitter "$J" > /tmp/pk_a.json 2>/tmp/pk_a.err &
"$BIN" --me $B --partner $A --port 47002 --to 47001 --seconds "$S" --loss "$L" --delay "$D" --jitter "$J" > /tmp/pk_b.json 2>/tmp/pk_b.err &
wait
cat /tmp/pk_a.json /tmp/pk_b.json
python3 -I - <<'PY'
import json
a, b = [json.load(open(f)) for f in ("/tmp/pk_a.json", "/tmp/pk_b.json")]
bad = []
if not (a["host"] == 1 and a["slot"] == 1 and b["host"] == 0 and b["slot"] == 2): bad.append("host/slot rule")
for n, x in (("A", a), ("B", b)):
    if x["state"] != "joined": bad.append(n + " not joined")
    if x["roster"] != 2: bad.append(n + " roster %d" % x["roster"])
    if x["received"] < 30: bad.append(n + " received %d" % x["received"])
    if x["desync_bad"] != 0: bad.append(n + " desync mismatches %d" % x["desync_bad"])
    if x["health"] != "ok": bad.append(n + " health " + x["health"])
print("PASS" if not bad else "FAIL: " + "; ".join(bad))
raise SystemExit(1 if bad else 0)
PY
