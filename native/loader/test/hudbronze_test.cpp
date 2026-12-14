// SPDX-License-Identifier: GPL-3.0-only WITH LicenseRef-JO-Steamworks-MGSV-exception
// Copyright (C) 2026 Hound Protocol and contributors
// Host test for the Bronze HUD content (S6): every state maps to the right panels, texts and rows. Written from scratch (HP-POL-003).
#include "../jo_hudbronze.h"
static int fails = 0;
#define CHECK(c, m) do { if (c) printf("ok:   %s\n", m); else { printf("FAIL: %s\n", m); fails++; } } while (0)
static BzSnap base() { BzSnap s; s.linking = true; s.partnerSet = true; snprintf(s.partner, sizeof s.partner, "SHAKNOVA"); s.sess = 2; s.slot = 1; s.host = true; s.rtt = 86; s.loss = .4f; s.jitter = 3; s.snapshots = 15204; s.fps = 28; s.players = 2; s.sessSec = 521; return s; }
static const char *val(const BzView &v, const char *k) { for (int i = 0; i < v.sync.nrows; i++) if (!strcmp(v.sync.rows[i].k, k)) return v.sync.rows[i].v; return ""; }
int main() {
    BzView v; BzSnap s;
    s = BzSnap(); s.partnerSet = true; snprintf(s.partner, sizeof s.partner, "SHAKNOVA"); bzBuild(s, false, v);
    CHECK(v.hintOn && !v.sessionOn && !v.syncOn && !v.controlsOn && !v.errsOn, "not linked: only the hint");
    CHECK(!strcmp(v.hint.key, "F9") && !strcmp(v.hint.name, "SHAKNOVA"), "not linked: F9 and the partner's name");
    s = BzSnap(); bzBuild(s, false, v); CHECK(v.hintOn && !v.hint.key[0] && strstr(v.hint.what, "NO PARTNER SET"), "no partner set: says so, no key");
    CHECK(strstr(v.hint.what, "WORKBENCH") != nullptr, "no partner set: the text is not cut off (it fits its 40-byte field)");
    s = BzSnap(); bzBuild(s, true, v); CHECK(!v.hintOn, "hidden: no hint");
    s = base(); s.sess = 1; s.health = 0; bzBuild(s, false, v); CHECK(v.sessionOn && v.syncOn && v.controlsOn && !strcmp(v.prompt.head, "WAITING FOR PARTNER") && !strcmp(val(v, "LINK"), "SEARCHING"), "pairing: waiting, SYNC and CONTROLS on");
    CHECK(!strcmp(val(v, "PING"), "--") && !strcmp(val(v, "PLAYERS"), "1 OF 2"), "pairing: no live numbers, one of two");
    s = base(); bzBuild(s, false, v); CHECK(!strcmp(v.prompt.head, "TWO PLAYERS") && !strcmp(val(v, "LINK"), "JOINED") && !strcmp(val(v, "PING"), "86 ms") && !strcmp(val(v, "DESYNC"), "0 \xC2\xB7 OK") && !v.errsOn, "linked: two players, live numbers, no errors");
    CHECK(!strcmp(v.prompt.timer, "08:41") && !strcmp(v.prompt.right, "SHAKNOVA"), "linked: session time and the partner by name");
    s = base(); s.sess = 3; snprintf(s.refuse, sizeof s.refuse, "Host has Packline 2, you 1"); bzBuild(s, false, v);
    CHECK(!strncmp(v.prompt.head, "REFUSED", 7) && v.errsOn && !strcmp(v.errs.e[0].code, "PL-REFUSED") && !strcmp(val(v, "LINK"), "REFUSED"), "refused: headline, error strip with its code");
    s = base(); s.mismatches = 1; s.firstBadSec = 492; s.firstBadTick = 31244; s.checksOk = 15203; bzBuild(s, false, v);
    CHECK(!strcmp(v.prompt.head, "DESYNC") && v.errsOn && !strcmp(v.errs.e[0].code, "PL-DESYNC") && strstr(v.errs.e[0].detail, "31244") && !strcmp(v.errs.e[0].at, "t+00:08:12"), "desync: tick and session second in the strip");
    s = base(); s.health = 1; s.silentSec = 7; bzBuild(s, false, v); CHECK(!strcmp(v.prompt.head, "LINK TROUBLE") && !strcmp(v.errs.e[0].code, "PL-LOSS") && !strcmp(val(v, "LINK"), "TROUBLE") && !strcmp(val(v, "PING"), "86 ms"), "trouble: amber headline and strip");
    s = base(); s.health = 2; s.silentSec = 16; bzBuild(s, false, v); CHECK(!strcmp(v.prompt.head, "LINK LOST") && !strcmp(v.errs.e[0].code, "PL-LINK") && !strcmp(val(v, "PING"), "--"), "lost: red headline, numbers dashed");
    s = base(); s.health = 2; s.silentSec = 16; s.mismatches = 2; s.firstBadSec = 10; bzBuild(s, false, v); CHECK(v.errs.n == 2, "two faults: two errors at most");
    s = base(); s.mismatches = 1; s.health = 1; s.silentSec = 7; s.sess = 3; bzBuild(s, false, v); CHECK(v.errs.n <= 2, "never more than two errors");
    s = base(); bzBuild(s, true, v); CHECK(!v.sessionOn && !v.syncOn && !v.errsOn && v.controlsOn && v.controls.compact && v.controls.bronze, "hidden while linked: only the compact controls line");
    s = base(); snprintf(s.partner, sizeof s.partner, "AVERYLONGSTEAMNAMETHATGOESONANDON1234567"); bzBuild(s, false, v); CHECK(strlen(v.prompt.right) <= 24, "a long name is cut to fit");
    // everything drawn: no state may draw nothing or crash
    FILE *f = fopen("../assets/SairaSemiCondensed-Medium.ttf", "rb"), *g = fopen("../assets/JetBrainsMono-Regular.ttf", "rb"); CHECK(f && g, "fonts present");
    std::vector<unsigned char> hd, mn; auto rd = [](FILE *x, std::vector<unsigned char> &o) { fseek(x, 0, SEEK_END); o.resize(ftell(x)); fseek(x, 0, SEEK_SET); fread(o.data(), 1, o.size(), x); fclose(x); }; rd(f, hd); rd(g, mn);
    OvFont H, M; ovFontInit(H, hd.data()); ovFontInit(M, mn.data()); HudStyle st; st.s = 1; st.clock = 3; HudLogo logo; int drawn = 0, total = 0;
    for (int sess = 0; sess < 4; sess++) for (int hl = 0; hl < 3; hl++) for (int ds = 0; ds < 2; ds++) for (int lk = 0; lk < 2; lk++) {
        s = base(); s.linking = lk; s.sess = sess; s.health = hl; s.mismatches = ds; s.silentSec = hl * 8; bzBuild(s, false, v); total++;
        OvCanvas a, b, c, d, e; bool ok = true;
        if (v.hintOn) ok &= hudDrawHint(a, v.hint, H, M, st);
        if (v.sessionOn) ok &= hudDrawPrompt(b, v.prompt, H, M, logo, st);
        if (v.syncOn) ok &= hudDrawLeft(c, v.sync, H, M, st);
        if (v.controlsOn) ok &= hudDrawRight(d, v.controls, H, M, st);
        if (v.errsOn) ok &= hudDrawErrors(e, v.errs, H, M, st);
        drawn += ok; if (v.errsOn) ok &= e.h > 0 && e.h < 400;
    }
    char m[80]; snprintf(m, sizeof m, "%d of %d state combinations draw", drawn, total); CHECK(drawn == total, m);
    if (fails) { printf("FAILED: %d failed\n", fails); return 1; } printf("all ok\n"); return 0;
}
