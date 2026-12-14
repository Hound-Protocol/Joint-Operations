// SPDX-License-Identifier: GPL-3.0-only WITH LicenseRef-JO-Steamworks-MGSV-exception
// Copyright (C) 2026 Hound Protocol and contributors
// jo_hudbronze.h: the Bronze HUD's content (S6). One pure function turns what the loader knows (BzSnap) into what the panels show
// (BzView). No Windows, no game: the host test (test/hudbronze_test.cpp) feeds it every state. Layout and drawing stay in jo_hud.h.
// Design: tools/hud-workbench (gallery and simulator). Written from scratch (HP-POL-003).
#pragma once
#include "jo_hud.h"

struct BzSnap {
    bool linking = false;                 // F9 pressed and not cancelled: the link is running
    char partner[40] = "";                // the selected partner's Steam name; "" when none is set
    bool partnerSet = false;
    int sess = 0;                         // 0 none, 1 handshake, 2 joined, 3 refused, 4 legacy partner (no Packline)
    bool host = false; int slot = 0;
    int health = 0;                       // 0 answering, 1 trouble (6 s of silence), 2 dropped (15 s)
    int rtt = -1; float loss = -1; int jitter = -1;   // ms, percent, ms; negative = not known
    int snapshots = 0, mismatches = 0, checksOk = 0, firstBadSec = -1, firstBadTick = -1;
    int fps = 0, players = 1; double sessSec = 0, silentSec = 0;
    char refuse[64] = "";                 // the host's plain reason, when refused
    int protoMine = 1;
    bool relayed = false;
};
struct BzView {
    bool hintOn = false, sessionOn = false, syncOn = false, controlsOn = false, errsOn = false;
    HudHint hint; HudPrompt prompt; HudLeft sync; HudRight controls; HudErrs errs;
};
static void bzMmss(char *o, size_t n, double sec) { int s = sec < 0 ? 0 : (int)sec; snprintf(o, n, "%02d:%02d", s / 60 % 100, s % 60); }
static void bzRow(HudRow &r, const char *k, const char *v, int tone) { r = HudRow(); snprintf(r.k, sizeof r.k, "%s", k); snprintf(r.v, sizeof r.v, "%s", v); r.tone = tone; }
static void bzErr(HudErrs &es, const char *code, const char *what, const char *detail, const char *fix, int tone, const char *at) {
    if (es.n >= 2) return;
    HudErr &e = es.e[es.n++]; snprintf(e.code, sizeof e.code, "%s", code); snprintf(e.what, sizeof e.what, "%s", what); snprintf(e.detail, sizeof e.detail, "%s", detail);
    snprintf(e.fix, sizeof e.fix, "%s", fix); snprintf(e.at, sizeof e.at, "%s", at); e.tone = tone;
}
// Not linked: only the small hint. Linking or linked: session, SYNC and CONTROLS. "hidden" (F7) keeps just the compact controls line.
static void bzBuild(const BzSnap &s, bool hidden, BzView &v) {
    v = BzView(); const char *who = s.partner[0] ? s.partner : "PARTNER";
    if (!s.linking) {
        v.hintOn = !hidden;
        if (s.partnerSet && s.partner[0]) { snprintf(v.hint.key, sizeof v.hint.key, "F9"); snprintf(v.hint.what, sizeof v.hint.what, "TO LINK TO"); snprintf(v.hint.name, sizeof v.hint.name, "%.24s", s.partner); }
        else snprintf(v.hint.what, sizeof v.hint.what, "NO PARTNER SET \xC2\xB7 SET IT IN WORKBENCH");
        return;
    }
    v.sessionOn = v.syncOn = v.errsOn = !hidden; v.controlsOn = true;
    v.controls.bronze = true; v.controls.compact = hidden;
    bool joined = s.sess == 2 || s.sess == 4, refused = s.sess == 3, lost = joined && s.health == 2, trouble = joined && s.health == 1, desync = joined && s.mismatches > 0;
    HudPrompt &p = v.prompt; snprintf(p.tab, sizeof p.tab, "SESSION"); snprintf(p.right, sizeof p.right, "%.24s", s.partner);
    bzMmss(p.timer, sizeof p.timer, s.sessSec); p.nbars = 2; snprintf(p.barLab[0], 8, "SNAP"); snprintf(p.barLab[1], 8, "LINK");
    char at[12]; bzMmss(at, sizeof at, s.sessSec); char atT[20]; snprintf(atT, sizeof atT, "t+00:%s", at);
    if (refused) { snprintf(p.head, sizeof p.head, "REFUSED \xC2\xB7 UPDATE"); p.headTone = HT_RED; snprintf(p.sub, sizeof p.sub, "%s", s.refuse[0] ? s.refuse : "the host refused this loader: update it"); p.barTone[0] = HT_DIM; p.barTone[1] = HT_RED; }
    else if (!joined) { snprintf(p.head, sizeof p.head, "WAITING FOR PARTNER"); p.headTone = HT_AMBER; snprintf(p.sub, sizeof p.sub, s.sessSec < 3 ? "searching for %.24s" : "found %.24s \xC2\xB7 waiting for them to press F9", who);
        p.bar[1] = s.sessSec / 20 > 1 ? 1 : (float)(s.sessSec / 20); p.barTone[0] = HT_DIM; p.barTone[1] = HT_AMBER; }
    else if (lost) { snprintf(p.head, sizeof p.head, "LINK LOST"); p.headTone = HT_RED; snprintf(p.sub, sizeof p.sub, "no movement from %.24s for %d s \xC2\xB7 waiting", who, (int)s.silentSec); p.bar[0] = .2f; p.bar[1] = .1f; p.barTone[0] = HT_RED; p.barTone[1] = HT_RED; }
    else if (desync) { snprintf(p.head, sizeof p.head, "DESYNC"); p.headTone = HT_RED; snprintf(p.sub, sizeof p.sub, "the partner's copy of your movement differs from what you sent"); p.bar[0] = .9f; p.bar[1] = 1; p.barTone[0] = HT_WHITE; p.barTone[1] = HT_GREEN; }
    else if (trouble) { snprintf(p.head, sizeof p.head, "LINK TROUBLE"); p.headTone = HT_AMBER; snprintf(p.sub, sizeof p.sub, "no movement from %.24s for %d s", who, (int)s.silentSec); p.bar[0] = .5f; p.bar[1] = .55f; p.barTone[0] = HT_AMBER; p.barTone[1] = HT_AMBER; }
    else { snprintf(p.head, sizeof p.head, "%s", s.players >= 2 ? "TWO PLAYERS" : "ONE PLAYER"); p.headTone = HT_GREEN;
        snprintf(p.sub, sizeof p.sub, "%s \xC2\xB7 slot %d \xC2\xB7 %s \xC2\xB7 %d mismatches", s.host ? "host" : "client", s.slot, s.relayed ? "relayed" : "direct", s.mismatches); p.bar[0] = .95f; p.bar[1] = 1; p.barTone[0] = HT_WHITE; p.barTone[1] = HT_GREEN; }
    // SYNC
    HudLeft &l = v.sync; snprintf(l.tab, sizeof l.tab, "SYNC"); int n = 0; char b[32]; const char *DOT = "\xC2\xB7";
    bool act = joined; bool fresh = joined && !lost;
    auto dash = [&](const char *k) { bzRow(l.rows[n++], k, "--", HT_DIM); };
    if (act) { snprintf(b, sizeof b, "%d %s %s", s.slot, DOT, s.host ? "HOST" : "CLIENT"); bzRow(l.rows[n++], "SLOT", b, HT_WHITE); } else dash("SLOT");
    if (refused) { snprintf(b, sizeof b, "%d %s HOST HAS 2", s.protoMine, DOT); bzRow(l.rows[n++], "PROTOCOL", b, HT_RED); }
    else if (act) { snprintf(b, sizeof b, "%d %s MATCH", s.protoMine, DOT); bzRow(l.rows[n++], "PROTOCOL", b, HT_WHITE); } else dash("PROTOCOL");
    bzRow(l.rows[n++], "LINK", refused ? "REFUSED" : !joined ? "SEARCHING" : lost ? "LOST" : trouble ? "TROUBLE" : "JOINED", refused || lost ? HT_RED : trouble || !joined ? HT_AMBER : HT_GREEN);
    if (fresh && s.rtt >= 0) { snprintf(b, sizeof b, "%d ms", s.rtt); bzRow(l.rows[n++], "PING", b, HT_WHITE); } else dash("PING");
    if (fresh && s.loss >= 0) { snprintf(b, sizeof b, "%.1f%%", s.loss); bzRow(l.rows[n++], "LOSS", b, s.loss > 5 ? HT_RED : s.loss > 1 ? HT_AMBER : HT_WHITE); } else dash("LOSS");
    if (fresh && s.jitter >= 0) { snprintf(b, sizeof b, "%d ms", s.jitter); bzRow(l.rows[n++], "JITTER", b, s.jitter > 30 ? HT_AMBER : HT_WHITE); } else dash("JITTER");
    snprintf(b, sizeof b, "%d IN", s.snapshots); bzRow(l.rows[n++], "SNAPSHOTS", b, act ? HT_WHITE : HT_DIM);
    if (fresh) { if (s.mismatches) { snprintf(b, sizeof b, "%d MISMATCH", s.mismatches); bzRow(l.rows[n++], "DESYNC", b, HT_RED); } else bzRow(l.rows[n++], "DESYNC", "0 \xC2\xB7 OK", HT_GREEN); } else dash("DESYNC");
    if (s.fps > 0) { snprintf(b, sizeof b, "%d / s", s.fps); bzRow(l.rows[n++], "FRAME", b, HT_WHITE); } else dash("FRAME");
    snprintf(b, sizeof b, "%d OF 2", act ? 2 : 1); bzRow(l.rows[n++], "PLAYERS", b, act ? HT_GREEN : HT_AMBER);
    l.nrows = n;
    // the error strip: newest and worst first, two at most; the strip says it, so the log line does not repeat it
    HudErrs &es = v.errs; char d[160];
    if (refused) { snprintf(d, sizeof d, "HELLO sent, REFUSE from %.24s (host). Loader %s, Packline %d.", who, "here", s.protoMine); bzErr(es, "PL-REFUSED", s.refuse[0] ? s.refuse : "The host refused this loader", d, "update the loader in the Workbench, then press F9", HT_RED, atT); }
    if (lost) { snprintf(d, sizeof d, "No movement from %.24s for %d s. Waiting for them to come back.", who, (int)s.silentSec); bzErr(es, "PL-LINK", "Link lost", d, "ask them to check their game, or press F9 to end the session", HT_RED, atT); }
    if (desync) { int sec = s.firstBadSec >= 0 ? s.firstBadSec : (int)s.sessSec; char w2[100]; snprintf(w2, sizeof w2, "First mismatch at second %d", sec); char at2[12]; snprintf(at2, sizeof at2, "t+00:"); bzMmss(at2 + 5, 7, sec);
        if (s.firstBadTick >= 0) snprintf(d, sizeof d, "Tick %d, slot %d: our hash and %.24s's differ. %d earlier checks matched.", s.firstBadTick, s.slot, who, s.checksOk);
        else snprintf(d, sizeof d, "Our hash and %.24s's differ. %d earlier checks matched.", who, s.checksOk);
        bzErr(es, "PL-DESYNC", w2, d, "press F10 for an analysis marker, then send the report", HT_RED, at2); }
    if (trouble) { snprintf(d, sizeof d, "No movement from %.24s for %d s.", who, (int)s.silentSec); char w2[100]; snprintf(w2, sizeof w2, "No movement for %d s", (int)s.silentSec); bzErr(es, "PL-LOSS", w2, d, "", HT_AMBER, atT); }
    v.errsOn = v.errsOn && es.n > 0;
}
