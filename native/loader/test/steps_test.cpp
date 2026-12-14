// SPDX-License-Identifier: GPL-3.0-only WITH LicenseRef-JO-Steamworks-MGSV-exception
// Copyright (C) 2026 Hound Protocol and contributors
// Host tests for jo_steps.h: no Windows, no game, no files.
#include <stdio.h>
#include <string.h>
#include "../jo_steps.h"
static int fails = 0, total = 0;
#define CHECK(c) do { total++; if (!(c)) { fails++; printf("FAIL line %d: %s\n", __LINE__, #c); } } while (0)
using namespace jostep;
static int ap(Table &t, const char *s) { return applyLine(t, s, strlen(s)); }
int main() {
    Table t; reset(t);
    for (int i = 0; i < kCount; i++) CHECK(!enabled(t, kNames[i]));                  // everything is off by default
    CHECK(!enabled(t, "no_such_step") && !enabled(t, ""));
    CHECK(ap(t, "warp_puppet=1") == 1 && enabled(t, "warp_puppet") && !enabled(t, "copy_parts"));
    CHECK(ap(t, "  warp_puppet = off  ") == 1 && !enabled(t, "warp_puppet"));       // spaces allowed
    CHECK(ap(t, "bit13=on\r") == 1 && enabled(t, "bit13"));                          // CRLF files
    // exact match only: prefixes, suffixes, case and look-alikes are refused
    int rej = t.rejected;
    CHECK(ap(t, "warp=1") == -1); CHECK(ap(t, "warp_puppet2=1") == -1); CHECK(ap(t, "Warp_Puppet=1") == -1); CHECK(ap(t, "=1") == -1); CHECK(ap(t, "warp_puppet") == -1);
    CHECK(t.rejected == rej + 5 && !enabled(t, "warp_puppet") && !enabled(t, "warp"));
    // bad values are refused and change nothing
    CHECK(ap(t, "copy_parts=yes") == -1 && ap(t, "copy_parts=2") == -1 && ap(t, "copy_parts=") == -1 && !enabled(t, "copy_parts"));
    // comments and blanks
    CHECK(ap(t, "") == 0 && ap(t, "   ") == 0 && ap(t, "; note") == 0 && ap(t, "# note") == 0 && ap(t, "[steps]") == 0);
    // once: true one time, then off
    CHECK(ap(t, "copy_parts=once") == 1 && enabled(t, "copy_parts") && consume(t, "copy_parts") && !consume(t, "copy_parts") && !enabled(t, "copy_parts"));
    CHECK(consume(t, "bit13") && consume(t, "bit13"));                               // plain on keeps answering true
    // kill switch: everything false until lifted; "all=once" refused; it never turns steps on
    CHECK(ap(t, "all=off") == 1 && t.killed && !enabled(t, "bit13") && !consume(t, "bit13"));
    CHECK(ap(t, "all=once") == -1 && t.killed);
    CHECK(ap(t, "all=on") == 1 && !t.killed && enabled(t, "bit13") && !enabled(t, "slot_probe"));
    // sections: only [steps] counts in an ini
    Table u; reset(u);
    const char *ini = "[hooks]\nobserve=1\nwarp_puppet=1\n[steps]\nslot_probe=1\n; c\nbogus=1\n[bronze]\ncopy_parts=1\n";
    int r = applyText(u, ini, strlen(ini), true);
    CHECK(r == 1 && enabled(u, "slot_probe") && !enabled(u, "warp_puppet") && !enabled(u, "copy_parts"));   // other sections ignored, one rejected line
    // trigger file: no section header, last line wins, no trailing newline needed
    Table v; reset(v); const char *trig = "bit13=on\nbit13=off\nobs_hash=once";
    CHECK(applyText(v, trig, strlen(trig), false) == 0 && !enabled(v, "bit13") && enabled(v, "obs_hash"));
    // changes counter counts real changes only
    Table w; reset(w); ap(w, "bit13=on"); ap(w, "bit13=on"); ap(w, "bit13=off"); CHECK(w.changes == 2);
    // text outputs
    char o[512]; formatSummary(u, o, sizeof o); CHECK(strstr(o, "slot_probe=on") && strstr(o, "warp_puppet=off") && strstr(o, "rejected=1"));
    formatStatusJson(u, 7, o, sizeof o); CHECK(strstr(o, "\"tick\":7") && strstr(o, "\"slot_probe\":\"on\"") && strstr(o, "\"killed\":false") && o[strlen(o) - 1] == '\n');
    char tiny[24]; formatStatusJson(u, 1, tiny, sizeof tiny); CHECK(strlen(tiny) < sizeof tiny);        // never overruns
    formatSummary(u, tiny, sizeof tiny); CHECK(strlen(tiny) < sizeof tiny);
    // long junk line does not crash
    char big[4000]; memset(big, 'x', sizeof big - 1); big[sizeof big - 1] = 0; CHECK(ap(u, big) == -1);
    printf("steps tests: %d passed, %d failed\n", total - fails, fails);
    return fails ? 1 : 0;
}
