// Packline glue (S4, Bronze): connects jo_packline.h to the link's channel 11 and to the partner marker. Read-only: it reads
// our own position from the player object (as the link already does) and draws the partner's smoothed position on our own
// window. Nothing is written into the game. [bronze] packline=0 switches it off; packline_min_ver=0 allows it between two
// development builds that carry the same version number (normally the partner must run a loader newer than 0.17.1).
#pragma once
#include "jo_packline.h"

static pk::PartnerTrack g_pkTrack;
static CRITICAL_SECTION g_pkLock;
static bool g_pkOn = false;

static bool pkMakeOut(unsigned char *out, uint32 *n) {
    float p[3]; if (!pvLiveRead(0, p)) return false;
    float deg = 0; bool hf = plFacing(&deg, nullptr);
    uint8_t slot = g_link.me && g_link.partner && g_link.me < g_link.partner ? 1 : 2;   // a stand-in rule until the host assigns slots
    std::vector<uint8_t> b = pk::makePlayerBytes(slot, joMs(), p, deg, hf);
    if (b.size() > 64) return false;
    memcpy(out, b.data(), b.size()); *n = (uint32)b.size(); return true;
}
static void pkMessageIn(const unsigned char *p, uint32 n) {
    EnterCriticalSection(&g_pkLock); g_pkTrack.onPlayer(p, n, joMs()); LeaveCriticalSection(&g_pkLock);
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
    g_link.pkIn = pkMessageIn; g_link.pkMake = pkMakeOut;
    logf("packline: on (movement lane, channel 11, 30 a second, sent only to a partner loader above version code %d)", g_link.pkMinVer);
}
