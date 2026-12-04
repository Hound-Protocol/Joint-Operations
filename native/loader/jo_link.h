// Joint Operations link test (Probe 5): two testers exchange small test messages through Steam.
// Shared by the loader (in the game, F9) and jo-linktest.exe (the Workbench's connection test, before the game).
// Steam IDs are written masked; IP addresses are never written (Steam's own failure text is scrubbed of them).
// Declarations from Valve's open-source GameNetworkingSockets (BSD-3, third_party/gns). Written from scratch (HP-POL-003).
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
#include <ctime>
static_assert(sizeof(SteamNetworkingIdentity) == 136, "identity layout");

typedef void (*JoLogFn)(const char *fmt, ...);

enum JoLinkState { JL_IDLE, JL_RELAY, JL_SEARCHING, JL_CONNECTED, JL_FAILED, JL_DONE_OK, JL_DONE_FAIL };
static const char *joLinkStateName(int s) {
    static const char *n[] = { "idle", "relay", "searching", "connected", "failed", "done-ok", "done-fail" };
    return s >= 0 && s <= 6 ? n[s] : "idle";
}
static void joMaskId(uint64 id, char *out, size_t n) { if (id) snprintf(out, n, "7656...%04llu", (unsigned long long)(id % 10000)); else snprintf(out, n, "unknown"); }
static double joNowUs() { static LARGE_INTEGER f = {}; if (!f.QuadPart) QueryPerformanceFrequency(&f); LARGE_INTEGER c; QueryPerformanceCounter(&c); return c.QuadPart * 1e6 / f.QuadPart; }
static void joUtc(char *out, size_t n) { SYSTEMTIME t; GetSystemTime(&t); snprintf(out, n, "%04u-%02u-%02uT%02u:%02u:%02uZ", t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute, t.wSecond); }

// Steam's failure text can carry addresses: replace anything that looks like an IPv4 or IPv6 address
static void joScrubAddr(char *s) {
    char out[256]; size_t o = 0;
    for (size_t i = 0; s[i] && o < sizeof out - 12;) {
        // IPv4: d.d.d.d (optionally :port)
        size_t j = i; int dots = 0, digits = 0;
        while (s[j] && (isdigit((unsigned char)s[j]) || (s[j] == '.' && digits))) { if (s[j] == '.') { dots++; digits = 0; } else digits++; j++; }
        if (dots == 3 && digits && (i == 0 || !isalnum((unsigned char)s[i - 1]))) {
            if (s[j] == ':') { j++; while (isdigit((unsigned char)s[j])) j++; }
            memcpy(out + o, "<addr>", 6); o += 6; i = j; continue;
        }
        // IPv6: hex groups with at least two colons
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
        case 5003: return "timed out: no route between the two PCs";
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

struct JoLink {
    JoLogFn log = nullptr;
    ISteamNetworkingMessages *m = nullptr; ISteamNetworkingUtils *u = nullptr; ISteamNetworkingSockets *s = nullptr;
    SteamNetworkingIdentity peer; uint64 partner = 0, me = 0;
    int state = JL_IDLE; DWORD start = 0, stateSince = 0, relayWait = 0, failedAt = 0, endAt = 0;
    int seq = 0, sent = 0, sendFail = 0, hellosIn = 0, echoesIn = 0, ignored = 0, attempt = 0, lastAvail = 9999, ping = -1;
    bool relayed = false, accepted = false, warnedStranger = false; char pop[8] = "-"; char reason[200] = ""; int endCode = 0;
    double rttMin = 1e12, rttMax = 0, rttSum = 0;
    const char *source = "game";

    // Interfaces from Steam's client, through the steam_api64.dll that is already loaded (the game's own)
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
        return m != nullptr;
    }
    // Start Steam's relay access early: P2P through Steam needs it, and it takes a few seconds the first time
    void warmRelays() { if (u) { u->InitRelayNetworkAccess(); relayStatus(true); } }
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
    void setState(int st, DWORD tick) { if (st != state) { state = st; stateSince = tick; } }

    // Begin a 60 s test with this partner. Returns false (and logs why) when it cannot start.
    bool begin(HMODULE steam, uint64 partnerId, DWORD tick) {
        if (state == JL_RELAY || state == JL_SEARCHING || state == JL_CONNECTED || state == JL_FAILED) { if (log) log("link: already running"); return false; }
        if (!partnerId) { if (log) log("link: no partner set (Workbench > Partner Steam ID). Nothing sent"); return false; }
        if (!bind(steam)) { if (log) log("link: Steam is not ready yet; try again in a moment"); return false; }
        partner = partnerId; peer.Clear(); peer.SetSteamID64(partner);
        seq = sent = sendFail = hellosIn = echoesIn = ignored = attempt = 0; rttMin = 1e12; rttMax = rttSum = 0; ping = -1; relayed = false;
        accepted = warnedStranger = false; reason[0] = 0; endCode = 0; strcpy(pop, "-"); failedAt = endAt = 0;
        start = tick; relayWait = 0;
        char a[24], b[24], utc[32]; joMaskId(me, a, sizeof a); joMaskId(partner, b, sizeof b); joUtc(utc, sizeof utc);
        if (log) log("link: started %s: you are %s, partner %s (channel 7, reliable, 60 s)", utc, a, b);
        if (me && me == partner && log) log("link: WARNING the partner ID is your own ID. Put the other tester's ID in Partner");
        warmRelays();
        setState(JL_RELAY, tick);
        return true;
    }
    void conn(const char *why, DWORD tick) {
        SteamNetConnectionInfo_t info; SteamNetConnectionRealTimeStatus_t st; memset(&info, 0, sizeof info); memset(&st, 0, sizeof st);
        ESteamNetworkingConnectionState cs = m->GetSessionConnectionInfo(peer, &info, &st);
        ping = st.m_nPing; relayed = (info.m_nFlags & k_nSteamNetworkConnectionInfoFlags_Relayed) != 0;
        SteamNetworkingPOPID r = info.m_idPOPRelay;
        if (r) { pop[0] = (char)(r >> 16); pop[1] = (char)(r >> 8); pop[2] = (char)r; pop[3] = (r >> 24) ? (char)(r >> 24) : 0; pop[4] = 0; } else strcpy(pop, "-");
        if ((cs == k_ESteamNetworkingConnectionState_ClosedByPeer || cs == k_ESteamNetworkingConnectionState_ProblemDetectedLocally) && info.m_eEndReason && info.m_eEndReason != endCode) {
            endCode = info.m_eEndReason;
            char dbg[200]; snprintf(dbg, sizeof dbg, "%s", info.m_szEndDebug); joScrubAddr(dbg);
            snprintf(reason, sizeof reason, "%s (code %d)", joEndHint(endCode), endCode);
            if (log) log("link: session ended by %s, reason %d: %s. Steam says: %s", cs == 4 ? "the partner" : "this PC", endCode, joEndHint(endCode), dbg[0] ? dbg : "-");
        }
        if (why && log) log("link (%s): state %d, ping %d ms, quality local %.2f remote %.2f, %s%s%s", why, (int)cs, st.m_nPing, st.m_flConnectionQualityLocal,
                            st.m_flConnectionQualityRemote, cs != k_ESteamNetworkingConnectionState_Connected ? "not connected" : relayed ? "relayed via Steam (relay " : "direct",
                            cs == k_ESteamNetworkingConnectionState_Connected && relayed ? pop : "", cs == k_ESteamNetworkingConnectionState_Connected && relayed ? ")" : "");
        if ((cs == k_ESteamNetworkingConnectionState_ClosedByPeer || cs == k_ESteamNetworkingConnectionState_ProblemDetectedLocally) && state != JL_CONNECTED && state != JL_FAILED) {
            setState(JL_FAILED, tick); failedAt = tick;
        }
    }
    void send(const char *text) {
        EResult r = m->SendMessageToUser(peer, text, (uint32)strlen(text) + 1, k_nSteamNetworkingSend_Reliable, 7);
        if (r == k_EResultOK) sent++; else if (++sendFail <= 3 && log) log("link: send failed (result %d%s)", (int)r, r == 35 ? ", connect failed" : "");
    }
    // Call every 100 ms
    void tick(DWORD tick, const char *version) {
        if (state == JL_IDLE || state == JL_DONE_OK || state == JL_DONE_FAIL) return;
        DWORD age = tick - start;
        if (state == JL_RELAY) {                               // wait up to 15 s for the relays, then go anyway
            int a = (relayWait % 5 == 0) ? relayStatus(false) : lastAvail;   // ask Steam twice a second, not ten times
            if (a == 100 || ++relayWait >= 150) {
                if (a != 100 && log) log("link: relays still not ready after 15 s; trying anyway");
                attempt = 1; setState(JL_SEARCHING, tick); if (log) log("link: attempt 1: saying hello every 2 s");
            } else return;
        }
        // True once Steam holds a session with the partner (ours or theirs); it does not prove the partner answered
        if (!accepted && m->AcceptSessionWithUser(peer)) { accepted = true; if (log) log("link: Steam opened a session with the partner (not yet an answer)"); }
        char buf[96];
        bool sending = age < 600;
        if (sending && (tick - stateSince) % 20 == 0 && state != JL_FAILED) { snprintf(buf, sizeof buf, "JO5 HELLO %d %.0f %s", ++seq, joNowUs(), version); send(buf); }
        SteamNetworkingMessage_t *in[16];
        int got = m->ReceiveMessagesOnChannel(7, in, 16);
        for (int i = 0; i < got; i++) {
            SteamNetworkingMessage_t *msg = in[i];
            uint64 from = msg->m_identityPeer.GetSteamID64();
            if (from != partner) {
                ignored++;
                if (!warnedStranger && log) { char f[24]; joMaskId(from, f, sizeof f); log("link: message from %s, who is not your partner: check the Partner ID on both PCs", f); warnedStranger = true; }
                msg->Release(); continue;
            }
            char text[96] = {0}; memcpy(text, msg->m_pData, msg->m_cbSize < 95 ? msg->m_cbSize : 95);
            int sq = 0; double ts = 0;
            if (sscanf(text, "JO5 HELLO %d %lf", &sq, &ts) == 2) {
                if (++hellosIn == 1 && log) log("link: first message from the partner: \"%.40s\"", text);
                snprintf(buf, sizeof buf, "JO5 ECHO %d %.0f", sq, ts); send(buf);
            } else if (sscanf(text, "JO5 ECHO %d %lf", &sq, &ts) == 2) {
                double rtt = (joNowUs() - ts) / 1000.0;
                if (rtt >= 0 && rtt < 60000) { echoesIn++; rttSum += rtt; if (rtt < rttMin) rttMin = rtt; if (rtt > rttMax) rttMax = rtt; }
                if (echoesIn == 1) { if (log) log("link: CONNECTED, first round trip %.1f ms", rtt); setState(JL_CONNECTED, tick); }
            }
            msg->Release();
        }
        if ((tick - start) % 10 == 0) conn(nullptr, tick);       // every second: ping, relay, failures
        if (age % 50 == 0 && age) conn("5 s", tick);
        // A failed session is closed and tried again after 5 s, up to 3 attempts
        if (state == JL_FAILED && tick - failedAt >= 50 && attempt < 3 && age < 550) {
            m->CloseSessionWithUser(peer); attempt++; accepted = false; endCode = 0;
            if (log) log("link: attempt %d: new session", attempt);
            setState(JL_SEARCHING, tick);
        }
        if (age >= 650) finish(tick);
    }
    void finish(DWORD tick) {
        conn("end", tick);
        char utc[32]; joUtc(utc, sizeof utc);
        if (echoesIn) { if (log) log("link: RESULT %s CONNECTED: sent %d, partner hellos %d, echoes %d, round trip min %.1f / avg %.1f / max %.1f ms, %s, attempts %d, ignored %d",
                                     utc, sent, hellosIn, echoesIn, rttMin, rttSum / echoesIn, rttMax, relayed ? "relayed" : "direct", attempt, ignored); }
        else if (log) log("link: RESULT %s NOT CONNECTED: sent %d, partner hellos %d, echoes 0, attempts %d, ignored %d, last reason: %s",
                          utc, sent, hellosIn, attempt, ignored, reason[0] ? reason : "none given");
        m->CloseSessionWithUser(peer);
        setState(echoesIn ? JL_DONE_OK : JL_DONE_FAIL, tick); endAt = tick;
    }
    void stop(DWORD tick) { if (state == JL_RELAY || state == JL_SEARCHING || state == JL_CONNECTED || state == JL_FAILED) finish(tick); }
    bool running() const { return state == JL_RELAY || state == JL_SEARCHING || state == JL_CONNECTED || state == JL_FAILED; }
    double avg() const { return echoesIn ? rttSum / echoesIn : -1; }

    // A small status file that the Workbench reads to show its light: JointOps\link-status.txt
    void writeStatus(const wchar_t *path) {
        wchar_t tmp[MAX_PATH]; swprintf(tmp, MAX_PATH, L"%ls.tmp", path);
        FILE *f = _wfopen(tmp, L"w"); if (!f) return;
        char a[24], b[24], utc[32]; joMaskId(me, a, sizeof a); joMaskId(partner, b, sizeof b); joUtc(utc, sizeof utc);
        fprintf(f, "source=%s\nstate=%s\nupdated=%s\nme=%s\npartner=%s\nping=%d\nrtt=%.0f\nrelayed=%d\npop=%s\nattempt=%d\nhellos=%d\nechoes=%d\nreason=%s\n",
                source, joLinkStateName(state), utc, a, b, ping, avg(), relayed ? 1 : 0, pop, attempt, hellosIn, echoesIn, reason);
        fclose(f); MoveFileExW(tmp, path, MOVEFILE_REPLACE_EXISTING);
    }
};
