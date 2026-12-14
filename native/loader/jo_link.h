// SPDX-License-Identifier: GPL-3.0-only WITH LicenseRef-JO-Steamworks-MGSV-exception
// Copyright (C) 2026 Hound Protocol and contributors
// Joint Operations link test (Probe 5): two testers' games exchange test messages through Steam.
// Shared by the loader (in the game: automatic, or F9) and jo-linktest.exe (the Workbench's connection test).
// Steam IDs are written masked; IP addresses are never written (Steam's own failure text is scrubbed of them).
// Declarations from Valve's open-source GameNetworkingSockets (BSD-3, third_party/gns). Written from scratch (HP-POL-003).
//
// 0.1.1: a link that is down for 5 s while connected goes back to searching (lost()).
// Probe 5-1A (0.1.0): after the link is up, a quality test sends game-like traffic: small unreliable updates 25 times a
// second for 2 minutes (channel 8), and measures loss, order, duplicates and jitter. Timing is in milliseconds and the
// link is driven by pump(), called every few milliseconds from its own thread, so the 25 Hz is even.
#pragma once
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#define VALVE_CALLBACK_PACK_LARGE
#include "third_party/gns/steam/isteamnetworkingmessages.h"
#include "third_party/gns/steam/isteamnetworkingutils.h"
#include "third_party/gns/steam/isteamnetworkingsockets.h"
#include <cstdio>
#include <cstring>
#include <cctype>
#include <cmath>
static_assert(sizeof(SteamNetworkingIdentity) == 136, "identity layout");

typedef void (*JoLogFn)(const char *fmt, ...);

enum JoLinkState { JL_IDLE, JL_RELAY, JL_SEARCHING, JL_CONNECTED, JL_FAILED, JL_DONE_OK, JL_DONE_FAIL };
static const char *joLinkStateName(int s) {
    static const char *n[] = { "idle", "relay", "searching", "connected", "failed", "done-ok", "done-fail" };
    return s >= 0 && s <= 6 ? n[s] : "idle";
}
static void joMaskId(uint64 id, char *out, size_t n) { if (id) snprintf(out, n, "7656...%04llu", (unsigned long long)(id % 10000)); else snprintf(out, n, "unknown"); }
static double joNowUs() { static LARGE_INTEGER f = {}; if (!f.QuadPart) QueryPerformanceFrequency(&f); LARGE_INTEGER c; QueryPerformanceCounter(&c); return c.QuadPart * 1e6 / f.QuadPart; }
static ULONGLONG joMs() { return GetTickCount64(); }
static void joUtc(char *out, size_t n) { SYSTEMTIME t; GetSystemTime(&t); snprintf(out, n, "%04u-%02u-%02uT%02u:%02u:%02uZ", t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute, t.wSecond); }

// Steam's failure text can carry addresses: replace anything that looks like an IPv4 or IPv6 address
static void joScrubAddr(char *s) {
    char out[256]; size_t o = 0;
    for (size_t i = 0; s[i] && o < sizeof out - 12;) {
        size_t j = i; int dots = 0, digits = 0;
        while (s[j] && (isdigit((unsigned char)s[j]) || (s[j] == '.' && digits))) { if (s[j] == '.') { dots++; digits = 0; } else digits++; j++; }
        if (dots == 3 && digits && (i == 0 || !isalnum((unsigned char)s[i - 1]))) {
            if (s[j] == ':') { j++; while (isdigit((unsigned char)s[j])) j++; }
            memcpy(out + o, "<addr>", 6); o += 6; i = j; continue;
        }
        j = i; int colons = 0;
        while (s[j] && (isxdigit((unsigned char)s[j]) || s[j] == ':')) { if (s[j] == ':') colons++; j++; }
        if (colons >= 2 && j - i >= 6) { memcpy(out + o, "<addr>", 6); o += 6; i = j; continue; }
        out[o++] = s[i++];
    }
    out[o] = 0; strcpy(s, out);
}
static const char *joEndHint(int r) {
    if (r >= 1000 && r < 3000) return "closed by the program";
    switch (r) {
        case 3001: return "this PC's Steam is offline";
        case 3002: return "this PC cannot reach Steam's relays";
        case 3004: return "this PC could not get Steam's network settings";
        case 3005: return "this account may not use Steam networking";
        case 4001: return "the partner did not answer (are they running the test, with your ID?)";
        case 4006: return "the partner runs a different version";
        case 5003: return "no answer yet: is the partner in the game with your ID set?";
        case 5005: return "Steam connection problem";
        case 5006: return "the partner's relay session was not available";
        case 5008: return "the two PCs could not meet through Steam (rendezvous failed)";
        case 5009: return "blocked by a router or firewall";
        case 5010: return "the partner had no record of this session";
    }
    if (r >= 3000 && r < 4000) return "problem on this PC";
    if (r >= 4000 && r < 5000) return "problem on the partner's side";
    return "unknown";
}
// "0.1.0" → 100, "0.0.12" → 12
static int joVer(const char *v) { int a = 0, b = 0, c = 0; sscanf(v, "%d.%d.%d", &a, &b, &c); return a * 10000 + b * 100 + c; }

struct JoLink {
    JoLogFn log = nullptr;
    ISteamNetworkingMessages *m = nullptr; ISteamNetworkingUtils *u = nullptr; ISteamNetworkingSockets *s = nullptr;
    SteamNetworkingIdentity peer; uint64 partner = 0, me = 0;
    const char *source = "game"; const char *version = "0";
    bool quality = true;                 // run the 2-minute quality test once connected (the Workbench's quick test does not)
    // 0.4.0 (Probe 6-1A): partners share their found position 5 times a second while linked ("JO7P", channel 9), so the
    // window can show the distance and both logs can compare the same spot. posFn fills our position; keepMs keeps the
    // link open longer than the quality test (10 minutes) when there is a position to share.
    bool (*posFn)(float out[3]) = nullptr; ULONGLONG keepMs = 0, lastPos = 0, partnerPosAt = 0;
    int gapN = 0, gapSlow = 0; ULONGLONG gapMax = 0, gapSum = 0, gapLogAt = 0;   // 6-2J: how steadily the partner's position arrives (gap between updates)
    float partnerPos[3] = {};
    // 0.7.0 (Probe 6-2B): the message also carries which field the position came from (its place in the exe, 0 for a
    // heap object), 20 bytes. Older loaders read the first 16 and ignore the rest; from older loaders partnerFieldKnown
    // stays false. A distance only means something when both PCs read the same field (test run 16).
    uint32_t posField = 0, partnerField = 0; bool partnerFieldKnown = false;
    // 6-2I: a shared pin ("JO7K", channel 9, 24 bytes: tag, on (4), position (12), field (4)). Y drops a pin at your own
    // spot; it goes to the partner once a second while linked and shows there as a marker. pinFn fills our pin and says
    // whether it is set. Older loaders ignore it (their channel 9 reader checks the tag).
    bool (*pinFn)(float out[3]) = nullptr; ULONGLONG lastPin = 0, partnerPinAt = 0; float partnerPin[3] = {}; bool partnerPinOn = false; uint32_t partnerPinField = 0;
    // 6-2I: "JO7Q" (channel 9, 8 bytes, reliable): the partner pressed Y on our pin: it goes gold for 5 s on both screens
    volatile bool pingOut = false; volatile ULONGLONG pingInAt = 0;
    // 0.8.0 (Probe 6-2C): chat on channel 10, reliable. "JO8C" + sequence (4) + text: a message; "JO8A" + sequence: it
    // arrived; "JO8T": typing; "JO8N" + name: the sender's Steam name. Older loaders never read channel 10.
    void (*chatIn)(char type, uint32 seq, const char *text) = nullptr; char myName[40] = "";
    bool sendChat(char type, uint32 seq, const char *text) {
        if (state != JL_CONNECTED || !m) return false;
        unsigned char b[300]; memcpy(b, "JO8", 3); b[3] = (unsigned char)type; memcpy(b + 4, &seq, 4);
        size_t n = text ? strlen(text) : 0; if (n > 280) n = 280; if (n) memcpy(b + 8, text, n); b[8 + n] = 0;
        return sendTo(b, (uint32)(9 + n), k_nSteamNetworkingSend_Reliable, 10) == k_EResultOK;
    }
    // S4 (Bronze): the Packline movement lane on channel 11, unreliable. pkIn gets each message; pkMake fills one 30 times a
    // second. We send only to a partner whose loader announced a version above pkMinVer (older loaders never read channel 11).
    void (*pkIn)(const unsigned char *, uint32) = nullptr; bool (*pkMake)(unsigned char *out, uint32 *n, bool *reliable) = nullptr;
    void (*pkLogFn)() = nullptr;   // S7: the desync counters, once a minute
    // S4: reliable session messages (HELLO, WELCOME, REFUSE, PING, PONG) on channel 11, taken from pkEvt one at a time, up to 4 per
    // loop. Used only with a partner whose loader is 0.19.0 or newer; older partners never answer, so they get movement only.
    bool (*pkEvt)(unsigned char *out, uint32 *n) = nullptr;
    ULONGLONG lastPk = 0; int pkMinVer = 1702, pkSent = 0, pkGot = 0, pkFail = 0;
    ULONGLONG searchFor = 60000;         // how long to keep looking for the partner (auto link: longer)
    volatile int state = JL_IDLE; ULONGLONG start = 0, stateSince = 0, connectedAt = 0, failedAt = 0, endAt = 0, lastHello = 0, lastConn = 0, lastQ = 0, lastAsk = 0;
    int seq = 0, sent = 0, sendFail = 0, hellosIn = 0, echoesIn = 0, ignored = 0, attempt = 0, lastAvail = 9999, ping = -1, pingSum = 0, pingN = 0;
    bool relayed = false, warnedStranger = false, sessionSeen = false; char pop[8] = "-"; char reason[200] = ""; int endCode = 0;
    char partnerVer[16] = ""; volatile bool partnerOld = false;
    ULONGLONG downSince = 0; volatile int drops = 0;   // 0.1.1: a link that drops while connected goes back to searching
    double rttMin = 1e12, rttMax = 0, rttSum = 0;
    // quality test (channel 8)
    static const int Q_HZ = 25, Q_BYTES = 128; static const ULONGLONG Q_MS = 120000;
    int qSent = 0, qRecv = 0, qMaxSeq = -1, qMinSeq = -1, qOutOfOrder = 0, qDup = 0, qSendFail = 0; double qJitter = 0, qLastTransit = 0; bool qHaveTransit = false;
    unsigned char qSeen[Q_HZ * 130 / 8 + 16] = {};

    bool bind(HMODULE steam) {
        typedef void *(*SC)(); typedef int (*GH)(); typedef void *(*GGI)(intptr_t, int, int, const char *);
        SC sc = steam ? (SC)GetProcAddress(steam, "SteamClient") : nullptr; GH gu = steam ? (GH)GetProcAddress(steam, "SteamAPI_GetHSteamUser") : nullptr;
        GH gp = steam ? (GH)GetProcAddress(steam, "SteamAPI_GetHSteamPipe") : nullptr; GGI gi = steam ? (GGI)GetProcAddress(steam, "SteamAPI_ISteamClient_GetISteamGenericInterface") : nullptr;
        if (!sc || !gu || !gp || !gi || !sc() || !gp() || !gu()) return false;
        intptr_t c = (intptr_t)sc();
        if (!m) m = (ISteamNetworkingMessages *)gi(c, gu(), gp(), STEAMNETWORKINGMESSAGES_INTERFACE_VERSION);
        if (!u) u = (ISteamNetworkingUtils *)gi(c, gu(), gp(), STEAMNETWORKINGUTILS_INTERFACE_VERSION);
        if (!s) s = (ISteamNetworkingSockets *)gi(c, gu(), gp(), STEAMNETWORKINGSOCKETS_INTERFACE_VERSION);
        if (s && !me) { SteamNetworkingIdentity id; id.Clear(); if (s->GetIdentity(&id)) me = id.GetSteamID64(); }
        // the player's Steam name for chat (0.8.0): ISteamFriends' first method in every version is GetPersonaName
        if (!myName[0]) {
            static const char *kFriends[] = { "SteamFriends017", "SteamFriends016", "SteamFriends015", "SteamFriends014" };
            for (const char *v : kFriends) {
                void *f = gi(c, gu(), gp(), v); if (!f) continue;
                typedef const char *(*GPN)(void *); GPN gpn = (GPN)(*(void ***)f)[0];
                const char *nm = gpn(f); if (nm && nm[0]) { snprintf(myName, sizeof myName, "%s", nm); break; }
            }
        }
        return m != nullptr;
    }
    // Relay access early, and a 30 s first-connection window (Steam's default is 10 s: in test runs 10 and 11 both
    // sides had to start within seconds of each other)
    void warmRelays() {
        if (!u) return;
        u->InitRelayNetworkAccess();
        int32 t = 30000;
        if (u->SetConfigValue(k_ESteamNetworkingConfig_TimeoutInitial, k_ESteamNetworkingConfig_Global, 0, k_ESteamNetworkingConfig_Int32, &t) && log)
            log("link: first-connection window set to 30 s");
        relayStatus(true);
    }
    int relayStatus(bool logAlways) {
        if (!u) return 0;
        SteamRelayNetworkStatus_t d; memset(&d, 0, sizeof d);
        int a = (int)u->GetRelayNetworkStatus(&d);
        if (a != lastAvail || logAlways) {
            char dbg[256]; snprintf(dbg, sizeof dbg, "%s", d.m_debugMsg); joScrubAddr(dbg);
            if (log) log("link: Steam relay network %s (code %d, network settings %d, any relay %d)%s%s", a == 100 ? "ready" : a < 0 ? "PROBLEM" : "starting",
                         a, (int)d.m_eAvailNetworkConfig, (int)d.m_eAvailAnyRelay, dbg[0] ? ": " : "", dbg);
            lastAvail = a;
        }
        return a;
    }
    void setState(int st) { if (st != state) { state = st; stateSince = joMs(); } }

    // Begin. searchMs: how long to look for the partner before giving up (F9 90 s; automatic link 5 minutes).
    bool begin(HMODULE steam, uint64 partnerId, ULONGLONG searchMs) {
        if (running()) { if (log) log("link: already running"); return false; }
        if (!partnerId) { if (log) log("link: no partner set (Workbench > Partner Steam ID). Nothing sent"); return false; }
        if (!bind(steam)) { if (log) log("link: Steam is not ready yet; try again in a moment"); return false; }
        partner = partnerId; peer.Clear(); peer.SetSteamID64(partner);
        seq = sent = sendFail = hellosIn = echoesIn = ignored = attempt = 0; rttMin = 1e12; rttMax = rttSum = 0; ping = -1; pingSum = pingN = 0; relayed = false;
        warnedStranger = sessionSeen = false; downSince = 0; drops = 0; reason[0] = 0; endCode = 0; strcpy(pop, "-"); partnerVer[0] = 0; partnerOld = false;
        qSent = qRecv = qOutOfOrder = qDup = qSendFail = 0; qMaxSeq = -1; qMinSeq = -1; qJitter = 0; qHaveTransit = false; memset(qSeen, 0, sizeof qSeen); partnerPosAt = 0; partnerPinAt = 0; partnerPinOn = false;
        start = joMs(); connectedAt = failedAt = endAt = lastAsk = 0; searchFor = searchMs;
        char a[24], b[24], utc[32]; joMaskId(me, a, sizeof a); joMaskId(partner, b, sizeof b); joUtc(utc, sizeof utc);
        if (log) log("link: started %s: you are %s, partner %s (looking for up to %llu s%s)", utc, a, b, (unsigned long long)searchMs / 1000, quality ? ", then a 2-minute quality test" : "");
        if (me && me == partner && log) log("link: WARNING the partner ID is your own ID. Put the other tester's ID in Partner");
        warmRelays();
        setState(JL_RELAY);
        return true;
    }
    void conn(const char *why) {
        SteamNetConnectionInfo_t info; SteamNetConnectionRealTimeStatus_t st; memset(&info, 0, sizeof info); memset(&st, 0, sizeof st);
        ESteamNetworkingConnectionState cs = m->GetSessionConnectionInfo(peer, &info, &st);
        bool up = cs == k_ESteamNetworkingConnectionState_Connected;
        if (up) {                                        // remember the route seen while connected (the RESULT line used to read it after closing)
            ping = st.m_nPing; relayed = (info.m_nFlags & k_nSteamNetworkConnectionInfoFlags_Relayed) != 0;
            if (st.m_nPing > 0) { pingSum += st.m_nPing; pingN++; }
            SteamNetworkingPOPID r = info.m_idPOPRelay;
            if (r) { pop[0] = (char)(r >> 16); pop[1] = (char)(r >> 8); pop[2] = (char)r; pop[3] = (r >> 24) ? (char)(r >> 24) : 0; pop[4] = 0; }
        }
        if ((cs == k_ESteamNetworkingConnectionState_ClosedByPeer || cs == k_ESteamNetworkingConnectionState_ProblemDetectedLocally) && info.m_eEndReason && info.m_eEndReason != endCode) {
            endCode = info.m_eEndReason;
            char dbg[200]; snprintf(dbg, sizeof dbg, "%s", info.m_szEndDebug); joScrubAddr(dbg);
            snprintf(reason, sizeof reason, "%s (code %d)", joEndHint(endCode), endCode);
            if (log) log("link: session ended by %s, reason %d: %s. Steam says: %s", cs == 4 ? "the partner" : "this PC", endCode, joEndHint(endCode), dbg[0] ? dbg : "-");
        }
        if (state == JL_CONNECTED) { if (up) downSince = 0; else if (!downSince) downSince = joMs(); }
        if (why && log) log("link (%s): state %d, ping %d ms, quality local %.2f remote %.2f, %s%s%s", why, (int)cs, st.m_nPing, st.m_flConnectionQualityLocal,
                            st.m_flConnectionQualityRemote, !up ? "not connected" : relayed ? "relayed via Steam (relay " : "direct", up && relayed ? pop : "", up && relayed ? ")" : "");
        if ((cs == k_ESteamNetworkingConnectionState_ClosedByPeer || cs == k_ESteamNetworkingConnectionState_ProblemDetectedLocally) && state == JL_SEARCHING) {
            setState(JL_FAILED); failedAt = joMs();
        }
    }
    EResult sendTo(const void *p, uint32 n, int flags, int ch) { return m->SendMessageToUser(peer, p, n, flags, ch); }
    void send(const char *text) {
        EResult r = sendTo(text, (uint32)strlen(text) + 1, k_nSteamNetworkingSend_Reliable, 7);
        if (r == k_EResultOK) sent++; else if (++sendFail <= 3 && log) log("link: send failed (result %d%s)", (int)r, r == 35 ? ", connect failed" : "");
    }
    void onHelloVersion(const char *v) {
        if (partnerVer[0]) return;
        snprintf(partnerVer, sizeof partnerVer, "%s", v);
        if (joVer(v) != joVer(version)) {
            if (log) log("link: the partner runs loader %s, this PC %s: both should press UPDATE NOW in the Workbench", v, version);
            if (joVer(v) < 100) partnerOld = true;      // before 0.1.0 the other side has no quality test
        }
    }
    void receive() {
        SteamNetworkingMessage_t *in[32];
        for (int ch = 7; ch <= (pkIn ? 11 : chatIn ? 10 : 9); ch++) {
            int got = m->ReceiveMessagesOnChannel(ch, in, 32);
            for (int i = 0; i < got; i++) {
                SteamNetworkingMessage_t *msg = in[i];
                uint64 from = msg->m_identityPeer.GetSteamID64();
                if (from != partner) {
                    ignored++;
                    if (!warnedStranger && log) { char f[24]; joMaskId(from, f, sizeof f); log("link: message from %s, who is not your partner: check the Partner ID on both PCs", f); warnedStranger = true; }
                    msg->Release(); continue;
                }
                if (ch == 8) qualityIn(msg);
                else if (ch == 10) {
                    if (chatIn && msg->m_cbSize >= 9 && !memcmp(msg->m_pData, "JO8", 3)) {
                        const char *d = (const char *)msg->m_pData; char text[300] = ""; uint32 sq; memcpy(&sq, d + 4, 4);
                        size_t n = msg->m_cbSize - 8; if (n > sizeof text - 1) n = sizeof text - 1; memcpy(text, d + 8, n); text[n] = 0;
                        chatIn(d[3], sq, text);
                    }
                }
                else if (ch == 11) { if (pkIn && msg->m_cbSize >= 1 && msg->m_cbSize <= 64) { pkGot++; pkIn((const unsigned char *)msg->m_pData, (uint32)msg->m_cbSize); } }
                else if (ch == 9 && msg->m_cbSize >= 8 && !memcmp(msg->m_pData, "JO7Q", 4)) pingInAt = joMs();
                else if (ch == 9 && msg->m_cbSize >= 24 && !memcmp(msg->m_pData, "JO7K", 4)) {
                    const char *d = (const char *)msg->m_pData; uint32_t on; memcpy(&on, d + 4, 4); partnerPinOn = on != 0; memcpy(partnerPin, d + 8, 12); memcpy(&partnerPinField, d + 20, 4); partnerPinAt = joMs(); }
                else if (ch == 9) { if (msg->m_cbSize >= 16 && !memcmp(msg->m_pData, "JO7P", 4)) { memcpy(partnerPos, (const char *)msg->m_pData + 4, 12);
                    { ULONGLONG nw = joMs(); if (partnerPosAt && nw > partnerPosAt && nw - partnerPosAt < 60000) { ULONGLONG g = nw - partnerPosAt; gapN++; gapSum += g; if (g > gapMax) gapMax = g; if (g > 600) gapSlow++; } partnerPosAt = nw; }
                    partnerFieldKnown = msg->m_cbSize >= 20; if (partnerFieldKnown) memcpy(&partnerField, (const char *)msg->m_pData + 16, 4); } }
                else textIn(msg);
                msg->Release();
            }
        }
    }
    void textIn(SteamNetworkingMessage_t *msg) {
        char text[96] = {0}; memcpy(text, msg->m_pData, msg->m_cbSize < 95 ? msg->m_cbSize : 95);
        int sq = 0; double ts = 0; char ver[16] = "";
        if (sscanf(text, "JO5 HELLO %d %lf %15s", &sq, &ts, ver) >= 2) {
            if (++hellosIn == 1 && log) log("link: first message from the partner: \"%.40s\"", text);
            if (ver[0]) onHelloVersion(ver);
            char buf[96]; snprintf(buf, sizeof buf, "JO5 ECHO %d %.0f", sq, ts); send(buf);
        } else if (sscanf(text, "JO5 ECHO %d %lf", &sq, &ts) == 2) {
            double rtt = (joNowUs() - ts) / 1000.0;
            if (rtt >= 0 && rtt < 60000) { echoesIn++; rttSum += rtt; if (rtt < rttMin) rttMin = rtt; if (rtt > rttMax) rttMax = rtt; }
            if (state == JL_SEARCHING || state == JL_FAILED) {
                connectedAt = joMs(); reason[0] = 0; endCode = 0;
                if (log) log("link: CONNECTED, first round trip %.1f ms (attempt %d)%s", rtt, attempt, quality ? "; quality test starts: 25 updates a second for 2 minutes" : "");
                setState(JL_CONNECTED); lastQ = joMs();
            }
        }
    }
    // Quality update: "JO6Q", sequence (4 bytes), sender time in microseconds (8), padded to 128 bytes like a small
    // player-state update
    void qualityIn(SteamNetworkingMessage_t *msg) {
        if (msg->m_cbSize < 16 || memcmp(msg->m_pData, "JO6Q", 4)) return;
        uint32 sq; double ts; memcpy(&sq, (const char *)msg->m_pData + 4, 4); memcpy(&ts, (const char *)msg->m_pData + 8, 8);
        if (sq >= sizeof qSeen * 8) return;
        if (qSeen[sq >> 3] & (1 << (sq & 7))) { qDup++; return; }
        qSeen[sq >> 3] |= (unsigned char)(1 << (sq & 7)); qRecv++;
        if ((int)sq < qMaxSeq) qOutOfOrder++; else qMaxSeq = (int)sq;
        if (qMinSeq < 0 || (int)sq < qMinSeq) qMinSeq = (int)sq;   // 0.8.0: count from the first update this test saw (test run 17)
        // Jitter without synchronised clocks: the change in (arrival - send) from one update to the next, smoothed
        double transit = joNowUs() / 1000.0 - ts / 1000.0;
        if (qHaveTransit) { double d = fabs(transit - qLastTransit); qJitter += (d - qJitter) / 16.0; }
        qLastTransit = transit; qHaveTransit = true;
    }
    // Drive the test; call every few milliseconds
    void pump() {
        if (!running()) return;
        ULONGLONG now = joMs(), age = now - start;
        if (state == JL_RELAY) {                               // wait up to 15 s for the relays, asking twice a second
            if (now - lastAsk < 500) return;
            lastAsk = now;
            int a = relayStatus(false);
            if (a == 100 || age >= 15000) {
                if (a != 100 && log) log("link: relays still not ready after 15 s; trying anyway");
                attempt = 1; setState(JL_SEARCHING); lastHello = 0; if (log) log("link: attempt 1: saying hello every 2 s");
            } else return;
        }
        if (!sessionSeen && m->AcceptSessionWithUser(peer)) { sessionSeen = true; if (log) log("link: Steam opened a session with the partner (not yet an answer)"); }
        if (state != JL_FAILED && now - lastHello >= 2000) {
            lastHello = now; char buf[96]; snprintf(buf, sizeof buf, "JO5 HELLO %d %.0f %s", ++seq, joNowUs(), version); send(buf);
        }
        receive();
        if (state == JL_CONNECTED && quality && !partnerOld && now - connectedAt < Q_MS) {   // an even 25 Hz
            while (now - lastQ >= 1000 / Q_HZ) {
                lastQ += 1000 / Q_HZ;
                unsigned char p[Q_BYTES]; memset(p, 0, sizeof p); memcpy(p, "JO6Q", 4);
                uint32 sq = (uint32)qSent; double ts = joNowUs(); memcpy(p + 4, &sq, 4); memcpy(p + 8, &ts, 8);
                for (int k = 16; k < Q_BYTES; k++) p[k] = (unsigned char)(k * 7 + sq);   // filler, like positions and flags
                if (sendTo(p, sizeof p, k_nSteamNetworkingSend_UnreliableNoNagle, 8) == k_EResultOK) qSent++; else qSendFail++;
            }
        }
        if (now - lastConn >= 1000) { lastConn = now; conn((now - start) / 1000 % 5 == 0 ? "5 s" : nullptr); }
        if (state == JL_CONNECTED && downSince && now - downSince >= 5000) { lost(now); return; }
        // A failed attempt is closed and tried again after 3 s, for as long as we are looking
        if (state == JL_FAILED && now - failedAt >= 3000 && age < searchFor) {
            m->CloseSessionWithUser(peer); attempt++; sessionSeen = false; endCode = 0;
            if (log) log("link: attempt %d: new session", attempt);
            setState(JL_SEARCHING); lastHello = 0;
        }
        bool searching = state == JL_SEARCHING || state == JL_FAILED;
        if (searching && age >= searchFor + 5000) finish();
        if (state == JL_CONNECTED && now - gapLogAt >= 60000) {
            if (gapLogAt && log) log("link: position updates (60 s): %d received, average gap %llu ms, longest %llu ms, %d gaps over 600 ms", gapN, gapN ? gapSum / gapN : 0ULL, gapMax, gapSlow);
            if (pkMake && log) log("link: packline (cumulative): %d sent, %d received, %d send failures", pkSent, pkGot, pkFail);
            if (pkMake && log && pkLogFn) pkLogFn();
            gapLogAt = now; gapN = gapSlow = 0; gapMax = gapSum = 0;
        }
        if (state == JL_CONNECTED && posFn && now - lastPos >= 200) {
            lastPos = now; float p[3];
            if (posFn(p)) { unsigned char b[20]; memcpy(b, "JO7P", 4); memcpy(b + 4, p, 12); memcpy(b + 16, &posField, 4); sendTo(b, sizeof b, k_nSteamNetworkingSend_UnreliableNoNagle, 9); }
        }
        if (state == JL_CONNECTED && pkEvt && partnerVer[0] && joVer(partnerVer) >= 1900) {
            for (int k = 0; k < 4; k++) {
                unsigned char b[64]; uint32 n = 0;
                if (!pkEvt(b, &n) || !n) break;
                if (n <= sizeof b && sendTo(b, n, k_nSteamNetworkingSend_Reliable, 11) == k_EResultOK) pkSent++; else pkFail++;
            }
        }
        if (state == JL_CONNECTED && pkMake && partnerVer[0] && joVer(partnerVer) > pkMinVer && now - lastPk >= 33) {
            lastPk = now; unsigned char b[64]; uint32 n = 0; bool rel = false;
            if (pkMake(b, &n, &rel) && n && n <= sizeof b) { if (sendTo(b, n, rel ? k_nSteamNetworkingSend_Reliable : k_nSteamNetworkingSend_UnreliableNoNagle, 11) == k_EResultOK) pkSent++; else pkFail++; }
        }
        if (state == JL_CONNECTED && pingOut) { pingOut = false; unsigned char b[8] = {}; memcpy(b, "JO7Q", 4); sendTo(b, sizeof b, k_nSteamNetworkingSend_Reliable, 9); }
        if (state == JL_CONNECTED && pinFn && now - lastPin >= 1000) {
            lastPin = now; float q[3] = {}; uint32_t on = pinFn(q) ? 1 : 0; unsigned char b[24]; memcpy(b, "JO7K", 4); memcpy(b + 4, &on, 4); memcpy(b + 8, q, 12); memcpy(b + 20, &posField, 4);
            sendTo(b, sizeof b, k_nSteamNetworkingSend_UnreliableNoNagle, 9);
        }
        ULONGLONG hold = quality && !partnerOld ? Q_MS + 3000 : 20000;
        if (keepMs > hold) hold = keepMs;
        if (state == JL_CONNECTED && now - connectedAt >= hold) finish();
    }
    // The session was down for 5 s while connected (test run 12: one side left during the quality test and the other
    // kept "testing" an empty line). Go back to searching with a fresh window and fresh counters.
    void lost(ULONGLONG now) {
        drops++;
        if (log) log("link: LOST after %llu s connected (%s); looking for the partner again", (unsigned long long)(now - connectedAt) / 1000, reason[0] ? reason : "no reason given");
        if (!reason[0]) snprintf(reason, sizeof reason, "link lost");
        qSent = qRecv = qOutOfOrder = qDup = qSendFail = 0; qMaxSeq = -1; qMinSeq = -1; qJitter = 0; qHaveTransit = false; memset(qSeen, 0, sizeof qSeen);
        start = now; connectedAt = 0; downSince = 0;
        setState(JL_FAILED); failedAt = now - 3000;      // close the dead session and try again straight away
    }
    int qExpected() const { return qMinSeq < 0 ? 0 : qMaxSeq - qMinSeq + 1; }
    double lossPct() const { int exp = qExpected(); return exp > 0 ? 100.0 * (exp - qRecv) / exp : -1; }
    void finish() {
        conn("end");
        char utc[32]; joUtc(utc, sizeof utc);
        bool ok = echoesIn > 0 && state == JL_CONNECTED;     // a link that dropped and did not come back is not a pass
        if (ok && log) log("link: RESULT %s CONNECTED: sent %d, partner hellos %d, echoes %d, round trip min %.1f / avg %.1f / max %.1f ms, Steam ping avg %d ms, %s%s%s, attempts %d, ignored %d",
                           utc, sent, hellosIn, echoesIn, rttMin, rttSum / echoesIn, rttMax, pingAvg(), relayed ? "relayed (" : "direct", relayed ? pop : "", relayed ? ")" : "", attempt, ignored);
        if (ok && quality && log) {
            if (partnerOld) log("link: QUALITY not measured: the partner's loader %s has no quality test", partnerVer);
            else {
                // 0.8.0: a test stopped or restarted before its 2 minutes says so (test run 17: cut-short tests read as 58-93% lost)
                ULONGLONG ran = connectedAt ? joMs() - connectedAt : 0; bool cut = ran + 3000 < Q_MS;
                char what[48]; if (cut) snprintf(what, sizeof what, "cut short after %d s", (int)(ran / 1000)); else snprintf(what, sizeof what, "%d s", (int)(Q_MS / 1000));
                log("link: QUALITY %s at %d Hz, %d bytes: sent %d, received %d of %d (%.1f%% lost), out of order %d, duplicates %d, jitter %.1f ms, send failures %d",
                    what, Q_HZ, Q_BYTES, qSent, qRecv, qExpected(), lossPct() < 0 ? 0 : lossPct(), qOutOfOrder, qDup, qJitter, qSendFail);
            }
        }
        if (!ok && log) log("link: RESULT %s NOT CONNECTED: sent %d, partner hellos %d, echoes %d, attempts %d, ignored %d, links lost %d, last reason: %s",
                            utc, sent, hellosIn, echoesIn, attempt, ignored, drops, reason[0] ? reason : "none given");
        m->CloseSessionWithUser(peer);
        setState(ok ? JL_DONE_OK : JL_DONE_FAIL); endAt = joMs();
    }
    void stop() { if (running()) finish(); }
    bool running() const { return state == JL_RELAY || state == JL_SEARCHING || state == JL_CONNECTED || state == JL_FAILED; }
    double avg() const { return echoesIn ? rttSum / echoesIn : -1; }
    int pingAvg() const { return pingN ? pingSum / pingN : ping; }
    float progress() const {                              // 0..1 for the window's hairline
        ULONGLONG now = joMs();
        if (state == JL_CONNECTED && quality && !partnerOld) return (float)(now - connectedAt) / (float)Q_MS;
        return (float)(now - start) / (float)(searchFor + 5000);
    }

    // A small status file that the Workbench reads to show its light: JointOps\link-status.txt
    void writeStatus(const wchar_t *path) {
        wchar_t tmp[MAX_PATH]; swprintf(tmp, MAX_PATH, L"%ls.tmp", path);
        FILE *f = _wfopen(tmp, L"w"); if (!f) return;
        char a[24], b[24], utc[32]; joMaskId(me, a, sizeof a); joMaskId(partner, b, sizeof b); joUtc(utc, sizeof utc);
        fprintf(f, "source=%s\nstate=%s\nupdated=%s\nme=%s\npartner=%s\nping=%d\nrtt=%.0f\nrelayed=%d\npop=%s\nattempt=%d\nhellos=%d\nechoes=%d\nreason=%s\n"
                   "partner_version=%s\nquality_sent=%d\nquality_received=%d\nloss=%.1f\njitter=%.1f\nout_of_order=%d\nlinks_lost=%d\n",
                source, joLinkStateName(state), utc, a, b, pingAvg(), avg(), relayed ? 1 : 0, pop, attempt, hellosIn, echoesIn, (state == JL_DONE_OK || state == JL_CONNECTED) ? "" : reason,
                partnerVer, qSent, qRecv, lossPct(), qJitter, qOutOfOrder, (int)drops);
        fclose(f); MoveFileExW(tmp, path, MOVEFILE_REPLACE_EXISTING);
    }
};
