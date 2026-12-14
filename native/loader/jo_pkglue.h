// SPDX-License-Identifier: GPL-3.0-only WITH LicenseRef-JO-Steamworks-MGSV-exception
// Copyright (C) 2026 Hound Protocol and contributors
// Packline glue (S4, Bronze): connects jo_packline.h to the link's channel 11 and to the partner marker. Read-only: it reads
// our own position from the player object (as the link already does) and draws the partner's smoothed position on our own
// window. Nothing is written into the game. [bronze] packline=0 switches it off; packline_min_ver=0 allows it between two
// development builds that carry the same version number (normally the partner must run a loader newer than 0.17.1).
#pragma once
#include "jo_packline.h"

static pk::PartnerTrack g_pkTrack;
static CRITICAL_SECTION g_pkLock;
static bool g_pkOn = false;
// S7 desync check: what we sent (to compare with the partner's hash of what arrived) and the running verdict.
static pk::SentLog g_pkSent;
static pk::TickGate g_pkGate;
static pk::DesyncCheck g_pkDesync;
static ULONGLONG g_pkFirstMs = 0, g_pkLastReport = 0;
static int g_pkReported = 0;
// S4 session: handshake, host-assigned slots and keep-alive with a partner on loader 0.19.0 or newer (jo_packline.h, pk::Session).
// Movement does not wait for it: PLAYER flows with the slot the host rule gives, which is the slot the host assigns.
static pk::Node g_pkNode;   // the session, the Events lane (S4, 0.20.0) and the roster
static ULONGLONG g_pkConnSeen = 0;
static std::vector<std::vector<uint8_t>> g_pkQueue;
static const char *pkStateName(pk::SState s) { return s == pk::SState::Joined ? "joined" : s == pk::SState::Handshake ? "handshake" : s == pk::SState::Refused ? "refused" : s == pk::SState::Legacy ? "standard slots (partner did not answer)" : "off"; }
static void pkLogNotes(const std::vector<std::string> &notes) { for (const std::string &n : notes) logf("packline: session: %s", n.c_str()); }
// Called by the link up to 4 times a loop: a new connection starts a new session; then the timers and what waits to be sent.
static bool pkMakeEvent(unsigned char *out, uint32 *n) {
    ULONGLONG now = joMs(); std::vector<std::string> notes; bool have = false;
    EnterCriticalSection(&g_pkLock);
    // The host rule needs both Steam IDs: our own is read lazily by the link, so wait (movement keeps the old slot rule) until it is known.
    if (g_link.connectedAt != g_pkConnSeen && g_link.me && g_link.partner) {   // every new connection (first, after a loss, partner restarted) starts again
        g_pkConnSeen = g_link.connectedAt; g_pkQueue.clear();
        g_pkNode.startSession(g_link.me, g_link.partner, (uint32_t)g_bootBuild, now);
    }
    g_pkNode.laneOn = g_link.partnerVer[0] && joVer(g_link.partnerVer) >= pk::kEventsMinLoader;   // EVENT and ACK only for a partner that knows them
    g_pkNode.poll(now, g_pkQueue);
    notes = g_pkNode.takeNotes();
    if (!g_pkQueue.empty() && g_pkQueue.front().size() <= 64) { memcpy(out, g_pkQueue.front().data(), g_pkQueue.front().size()); *n = (uint32)g_pkQueue.front().size(); have = true; }
    if (!g_pkQueue.empty()) g_pkQueue.erase(g_pkQueue.begin());
    LeaveCriticalSection(&g_pkLock);
    pkLogNotes(notes);
    return have;
}

static bool pkMakeOut(unsigned char *out, uint32 *n, bool *reliable) {
    ULONGLONG now = joMs();
    EnterCriticalSection(&g_pkLock);
    // once a second, instead of one snapshot, send our hash of the newest snapshot we received (reliable: it is rare and small)
    if (g_pkTrack.received() > 0 && now - g_pkLastReport >= 1000) {
        g_pkLastReport = now;
        const pk::Player &q = g_pkTrack.newest();
        std::vector<uint8_t> d = pk::encodeDesync(q.slot, q.tick, pk::hashPlayer(q));
        memcpy(out, d.data(), d.size()); *n = (uint32)d.size(); *reliable = true; g_pkReported++;
        LeaveCriticalSection(&g_pkLock); return true;
    }
    LeaveCriticalSection(&g_pkLock);
    EnterCriticalSection(&g_pkLock); bool allowed = !g_pkNode.sess.started() || g_pkNode.sess.movementAllowed(); LeaveCriticalSection(&g_pkLock);
    if (!allowed) return false;                          // the partner refused our Packline version: no movement for it
    float p[3]; if (!pvLiveRead(0, p)) return false;
    float deg = 0; bool hf = plFacing(&deg, nullptr);
    EnterCriticalSection(&g_pkLock); int ss = g_pkNode.sess.started() ? g_pkNode.sess.slot() : 0; LeaveCriticalSection(&g_pkLock);
    uint8_t slot = ss ? (uint8_t)ss : (g_link.me && g_link.partner && g_link.me < g_link.partner ? 1 : 2);   // the host's slot; before the session starts, the same rule (lower Steam ID is slot 1)
    std::vector<uint8_t> b = pk::makePlayerBytes(slot, now, p, deg, hf);
    if (b.size() > 64) return false;
    pk::Player q; bool again = false;
    EnterCriticalSection(&g_pkLock);
    if (pk::decodePlayer(b.data(), b.size(), q)) { if (!g_pkGate.allow(q.tick)) again = true; else { if (!g_pkFirstMs) g_pkFirstMs = now; g_pkSent.record(q); } }
    LeaveCriticalSection(&g_pkLock);
    if (again) return false;                             // same tick as the snapshot just sent: skip it (see TickGate)
    memcpy(out, b.data(), b.size()); *n = (uint32)b.size(); *reliable = false; return true;
}
static void pkMessageIn(const unsigned char *p, uint32 n) {
    if (n >= 1 && ((p[0] >= pk::HELLO && p[0] <= pk::PONG) || p[0] == pk::EVENT_MSG || p[0] == pk::ACK_MSG)) {   // session and Events-lane messages
        std::vector<std::string> notes;
        EnterCriticalSection(&g_pkLock); g_pkNode.onMessage(p, n, joMs()); notes = g_pkNode.takeNotes(); LeaveCriticalSection(&g_pkLock);
        pkLogNotes(notes); return;
    }
    EnterCriticalSection(&g_pkLock); g_pkNode.sess.heard(joMs()); LeaveCriticalSection(&g_pkLock);   // movement and desync reports prove the partner is there
    if (n >= 1 && p[0] == pk::DESYNC) {                  // the partner's hash of a snapshot of ours: compare with what we sent
        uint8_t slot = 0; uint16_t tick = 0; uint32_t hash = 0;
        if (!pk::decodeDesync(p, n, slot, tick, hash)) return;
        ULONGLONG now = joMs();
        EnterCriticalSection(&g_pkLock);
        int sec = g_pkFirstMs ? (int)((now - g_pkFirstMs) / 1000) : 0;
        int before = g_pkDesync.mismatches();
        pk::DesyncResult r = g_pkDesync.onReport(slot, tick, hash, g_pkSent, sec);
        int firstSec = g_pkDesync.firstMismatchSecond(), firstTick = g_pkDesync.firstMismatchTick();
        LeaveCriticalSection(&g_pkLock);
        if (r == pk::DesyncResult::Mismatch && before == 0)    // only the first mismatch is logged in full
            logf("desync: FIRST MISMATCH at session second %d (tick %d, slot %d): the partner's copy of our snapshot differs from what we sent", firstSec, firstTick, (int)slot);
        return;
    }
    EnterCriticalSection(&g_pkLock); g_pkTrack.onPlayer(p, n, joMs()); LeaveCriticalSection(&g_pkLock);
}
// Once a minute: the desync counters (called from the link's 60 s log line).
static void pkDesyncLog() {
    EnterCriticalSection(&g_pkLock);
    int ok = g_pkDesync.ok(), bad = g_pkDesync.mismatches(), unk = g_pkDesync.unknown(), rep = g_pkReported, fs = g_pkDesync.firstMismatchSecond();
    LeaveCriticalSection(&g_pkLock);
    { EnterCriticalSection(&g_pkLock); pk::SState st = g_pkNode.sess.state(); int sl = g_pkNode.sess.slot(), rt = g_pkNode.sess.rtt(); bool host = g_pkNode.sess.isHost(); bool on = g_pkNode.sess.started(); pk::Health h = g_pkNode.sess.health(joMs()); LeaveCriticalSection(&g_pkLock);
      if (on) logf("packline: session: %s, slot %d (%s), round trip %d ms, partner %s", pkStateName(st), sl, host ? "host" : "client", rt, h == pk::Health::Ok ? "answering" : h == pk::Health::Trouble ? "in connection trouble" : "dropped"); }
    { EnterCriticalSection(&g_pkLock); pk::LaneStats ls = g_pkNode.lane.stats(); size_t wt = g_pkNode.lane.waiting(); int present = g_pkNode.roster.count(); bool lon = g_pkNode.laneOn; LeaveCriticalSection(&g_pkLock);
      if (lon) logf("packline: events: %d sent, %d resent, %d acknowledged, %d waiting, %d applied, %d repeats ignored, %d gaps, %d dropped at the cap; %d player%s present", ls.sent, ls.resent, ls.acked, (int)wt, ls.applied, ls.duplicates, ls.gaps, ls.droppedAtCap, present, present == 1 ? "" : "s"); }
    logf("desync (cumulative): %d reports sent, %d checked ok, %d mismatches%s, %d unknown (tick no longer remembered)", rep, ok, bad, bad ? " (first at session second shown above)" : "", unk);
    (void)fs;
}
// Where to draw the partner: the smoothed Packline position while it is fresh, else the link's 5-a-second position.
static bool partnerDrawPos(float out[3]) {
    if (g_pkOn) {
        EnterCriticalSection(&g_pkLock);
        ULONGLONG now = joMs(); bool ok = g_pkTrack.fresh(now) && g_pkTrack.position(now, out);
        LeaveCriticalSection(&g_pkLock);
        if (ok) return true;
    }
    memcpy(out, g_link.partnerPos, 12); return false;
}
static void pkStart(const wchar_t *ini) {
    g_pkOn = GetPrivateProfileIntW(L"bronze", L"packline", 1, ini) != 0;
    if (!g_pkOn) { logf("packline: off ([bronze] packline=0)"); return; }
    InitializeCriticalSection(&g_pkLock);
    g_pkNode.lane.setEpoch((uint16_t)((GetTickCount64() ^ ((ULONGLONG)GetCurrentProcessId() * 2654435761ull)) & 0xffff));   // one per run; a restart gives the partner a new one
    int mv = (int)GetPrivateProfileIntW(L"bronze", L"packline_min_ver", -1, ini);
    if (mv >= 0) g_link.pkMinVer = mv;
    g_link.pkIn = pkMessageIn; g_link.pkMake = pkMakeOut; g_link.pkLogFn = pkDesyncLog; g_link.pkEvt = pkMakeEvent;
    logf("packline: on (movement lane, channel 11, 30 a second, sent only to a partner loader above version code %d; session handshake with partners on 0.19.0 or newer, Events lane with 0.20.0 or newer)", g_link.pkMinVer);
}
