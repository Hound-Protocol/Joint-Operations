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
static pk::DesyncCheck g_pkDesync;
static ULONGLONG g_pkFirstMs = 0, g_pkLastReport = 0, g_pkLogDesync = 0;
static int g_pkReported = 0;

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
    float p[3]; if (!pvLiveRead(0, p)) return false;
    float deg = 0; bool hf = plFacing(&deg, nullptr);
    uint8_t slot = g_link.me && g_link.partner && g_link.me < g_link.partner ? 1 : 2;   // a stand-in rule until the host assigns slots
    std::vector<uint8_t> b = pk::makePlayerBytes(slot, now, p, deg, hf);
    if (b.size() > 64) return false;
    pk::Player q;
    EnterCriticalSection(&g_pkLock);
    if (pk::decodePlayer(b.data(), b.size(), q)) { if (!g_pkFirstMs) g_pkFirstMs = now; g_pkSent.record(q); }
    LeaveCriticalSection(&g_pkLock);
    memcpy(out, b.data(), b.size()); *n = (uint32)b.size(); *reliable = false; return true;
}
static void pkMessageIn(const unsigned char *p, uint32 n) {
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
    int mv = (int)GetPrivateProfileIntW(L"bronze", L"packline_min_ver", -1, ini);
    if (mv >= 0) g_link.pkMinVer = mv;
    g_link.pkIn = pkMessageIn; g_link.pkMake = pkMakeOut; g_link.pkLogFn = pkDesyncLog;
    logf("packline: on (movement lane, channel 11, 30 a second, sent only to a partner loader above version code %d)", g_link.pkMinVer);
}
