#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-only WITH LicenseRef-JO-Steamworks-MGSV-exception
# Copyright (C) 2026 Hound Protocol and contributors
# Packline scenarios over local UDP (harness only). usage: run_scenarios.sh   (about 1 minute)
set -u
HERE="$(cd "$(dirname "$0")" && pwd)"; BIN="${PK_PEER:-/tmp/pk_peer}"
[ -x "$BIN" ] || g++ -std=c++17 -O1 -Wall -Wextra -o "$BIN" "$HERE/pk_peer.cpp" -I "$HERE/../../../native/loader" || exit 2
A=76561198000000001; B=76561198000000002; T=$(mktemp -d); FAILS=0
jget() { python3 -I -c "import json,sys;print(json.load(open('$1'))['$2'])"; }
check() { if [ "$2" = "$3" ]; then echo "  ok   $1"; else echo "  FAIL $1 (got $2, wanted $3)"; FAILS=$((FAILS+1)); fi; }
atleast() { if [ "$2" -ge "$3" ]; then echo "  ok   $1 ($2)"; else echo "  FAIL $1 (got $2, wanted at least $3)"; FAILS=$((FAILS+1)); fi; }

echo "== 1. restart: the client quits at 3 s and a new client starts at 6 s"
"$BIN" --me $A --partner $B --port 47011 --to 47012 --seconds 16 > $T/a1 2>/dev/null &
"$BIN" --me $B --partner $A --port 47012 --to 47011 --seconds 3 > $T/b1 2>/dev/null &
( sleep 6; "$BIN" --me $B --partner $A --port 47012 --to 47011 --seconds 9 > $T/b1b 2>/dev/null ) &
wait
check "host still joined" "$(jget $T/a1 state)" joined
check "host health ok" "$(jget $T/a1 health)" ok
check "roster back to 2" "$(jget $T/a1 roster)" 2
atleast "new client joined and was seen" "$(jget $T/b1b received)" 60
check "new client joined" "$(jget $T/b1b state)" joined

echo "== 2. protocol mismatch: the client says protocol 9"
"$BIN" --me $A --partner $B --port 47021 --to 47022 --seconds 8 > $T/a2 2>$T/a2.err &
"$BIN" --me $B --partner $A --port 47022 --to 47021 --seconds 8 --fake-protocol 9 > $T/b2 2>$T/b2.err &
wait
check "client refused" "$(jget $T/b2 state)" refused
if [ "$(jget $T/b2 sent_moves)" -le 5 ]; then echo "  ok   the client stopped sending movement ($(jget $T/b2 sent_moves) sent before the refusal arrived)"; else echo "  FAIL client kept sending movement"; FAILS=$((FAILS+1)); fi
if grep -qi "refus\|protocol" $T/b2.err; then echo "  ok   the client got a reason: $(grep -i -m1 'refus' $T/b2.err | cut -c1-90)"; else echo "  FAIL no reason shown"; FAILS=$((FAILS+1)); fi

echo "== 3. old partner: the client has no Events lane"
"$BIN" --me $A --partner $B --port 47031 --to 47032 --seconds 8 --lane 0 > $T/a3 2>/dev/null &
"$BIN" --me $B --partner $A --port 47032 --to 47031 --seconds 8 --lane 0 > $T/b3 2>/dev/null &
wait
check "host joined" "$(jget $T/a3 state)" joined
check "client joined" "$(jget $T/b3 state)" joined
atleast "movement both ways" "$(jget $T/b3 received)" 100
check "no desync mismatch" "$(jget $T/a3 desync_bad)$(jget $T/b3 desync_bad)" 00

echo "== 4. blackout: the client goes silent after 3 s (cable pulled)"
"$BIN" --me $A --partner $B --port 47041 --to 47042 --seconds 21 > $T/a4 2>/dev/null &
"$BIN" --me $B --partner $A --port 47042 --to 47041 --seconds 21 --silent-after 3 > $T/b4 2>/dev/null &
wait
check "host health dropped after 15 s of silence" "$(jget $T/a4 health)" dropped
check "host roster back to 1" "$(jget $T/a4 roster)" 1

rm -rf $T
[ $FAILS -eq 0 ] && { echo "ALL SCENARIOS PASS"; exit 0; } || { echo "$FAILS check(s) FAILED"; exit 1; }
