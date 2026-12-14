// SPDX-License-Identifier: GPL-3.0-only WITH LicenseRef-JO-Steamworks-MGSV-exception
// Copyright (C) 2026 Hound Protocol and contributors
// Packline UDP peer (harness only, never in a release): runs the loader's own Packline code (jo_packline.h) over UDP on
// this machine, with no game and no Steam. Two copies of it talk to each other like two PCs: handshake, host-assigned
// slots, PING/PONG, 30 Hz movement, JOIN/LEAVE events and the desync check. It can drop, delay and jitter its own packets.
// Build: g++ -std=c++17 -O1 -Wall -Wextra -o pk_peer pk_peer.cpp -I ../../../native/loader
#include "jo_packline.h"
#include <arpa/inet.h>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <fcntl.h>
#include <random>
#include <sys/socket.h>
#include <thread>
#include <unistd.h>

static uint64_t nowMs() {
    static const auto t0 = std::chrono::steady_clock::now();
    return 1000 + (uint64_t)std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - t0).count();
}

struct Out { uint64_t at; std::vector<uint8_t> b; };

int main(int argc, char **argv) {
    uint64_t me = 0, partner = 0; int port = 0, to = 0, seconds = 10, leaveAt = -1; double loss = 0; int delay = 0, jitter = 0; uint32_t build = 1234;
    bool lane = true; const char *path = "circle"; int fakeProto = -1, startDelay = 0, silentAfter = -1;
    for (int i = 1; i + 1 < argc; i += 2) {
        std::string k = argv[i]; const char *v = argv[i + 1];
        if (k == "--me") me = strtoull(v, 0, 10); else if (k == "--partner") partner = strtoull(v, 0, 10);
        else if (k == "--port") port = atoi(v); else if (k == "--to") to = atoi(v); else if (k == "--seconds") seconds = atoi(v);
        else if (k == "--leave-at") leaveAt = atoi(v); else if (k == "--loss") loss = atof(v); else if (k == "--delay") delay = atoi(v);
        else if (k == "--jitter") jitter = atoi(v); else if (k == "--build") build = (uint32_t)atoi(v); else if (k == "--lane") lane = atoi(v) != 0;
        else if (k == "--path") path = v; else if (k == "--fake-protocol") fakeProto = atoi(v); else if (k == "--start-delay") startDelay = atoi(v); else if (k == "--silent-after") silentAfter = atoi(v);
        else { fprintf(stderr, "unknown option %s\n", k.c_str()); return 2; }
    }
    if (!me || !partner || !port || !to) { fprintf(stderr, "need --me --partner --port --to\n"); return 2; }
    int s = socket(AF_INET, SOCK_DGRAM, 0); sockaddr_in a{}; a.sin_family = AF_INET; a.sin_port = htons((uint16_t)port); inet_pton(AF_INET, "127.0.0.1", &a.sin_addr);
    if (bind(s, (sockaddr *)&a, sizeof a) != 0) { perror("bind"); return 2; }
    fcntl(s, F_SETFL, O_NONBLOCK);
    sockaddr_in dst{}; dst.sin_family = AF_INET; dst.sin_port = htons((uint16_t)to); inet_pton(AF_INET, "127.0.0.1", &dst.sin_addr);

    if (startDelay > 0) std::this_thread::sleep_for(std::chrono::seconds(startDelay));
    pk::TickGate gate; pk::Node node; pk::PartnerTrack track; pk::SentLog sent; pk::DesyncCheck desync;
    std::mt19937 rng((unsigned)(me * 2654435761u)); std::uniform_real_distribution<double> U(0, 1);
    std::deque<Out> pending; std::vector<std::vector<uint8_t>> q;
    uint64_t start = nowMs(), lastMove = 0, lastReport = 0; int reported = 0, sentMoves = 0, sentTotal = 0, dropped = 0;
    node.laneOn = lane; node.startSession(me, partner, build, start);
    double dmin = 1e9, dmax = 0, dlast = -1; int dcount = 0; bool left = false;
    auto enqueue = [&](const std::vector<uint8_t> &b0, uint64_t now) {
        std::vector<uint8_t> b = b0; if (fakeProto >= 0 && b.size() >= 2 && b[0] == pk::HELLO) b[1] = (uint8_t)fakeProto;
        sentTotal++;
        if (silentAfter >= 0 && now - start >= (uint64_t)silentAfter * 1000) { dropped++; return; }
        if (U(rng) * 100.0 < loss) { dropped++; return; }
        uint64_t d = (uint64_t)(delay + (jitter ? (int)(U(rng) * jitter) : 0));
        pending.push_back({ now + d, b });
    };
    auto position = [&](uint64_t now, float out[3]) {
        double t = (now - start) / 1000.0; bool low = me < partner; float cx = low ? 0.f : 30.f;
        if (!strcmp(path, "still")) { out[0] = cx; out[1] = 10; out[2] = 0; return; }
        if (!strcmp(path, "line")) { out[0] = cx + (float)(1.5 * t); out[1] = 10; out[2] = 0; return; }
        out[0] = cx + (float)(20 * std::cos(0.07 * t)); out[1] = 10; out[2] = (float)(20 * std::sin(0.07 * t));
    };
    while (true) {
        uint64_t now = nowMs();
        if (now - start >= (uint64_t)seconds * 1000) break;
        if (leaveAt >= 0 && now - start >= (uint64_t)leaveAt * 1000) { left = true; break; }
        uint8_t buf[2048];
        for (;;) {
            ssize_t n = recv(s, buf, sizeof buf, 0); if (n <= 0) break;
            const uint8_t *p = buf; size_t len = (size_t)n;
            if (len >= 1 && ((p[0] >= pk::HELLO && p[0] <= pk::PONG) || p[0] == pk::EVENT_MSG || p[0] == pk::ACK_MSG)) { node.onMessage(p, len, now); continue; }
            node.sess.heard(now);
            if (len >= 1 && p[0] == pk::DESYNC) { uint8_t sl = 0; uint16_t tk = 0; uint32_t h = 0; if (pk::decodeDesync(p, len, sl, tk, h)) desync.onReport(sl, tk, h, sent, (int)((now - start) / 1000)); continue; }
            track.onPlayer(p, len, now);
        }
        q.clear(); node.poll(now, q); for (auto &m : q) enqueue(m, now);
        if (now - lastMove >= 33) {
            lastMove = now;
            if (track.received() > 0 && now - lastReport >= 1000) {
                lastReport = now; const pk::Player &pl = track.newest(); enqueue(pk::encodeDesync(pl.slot, pl.tick, pk::hashPlayer(pl)), now); reported++;
            } else if (node.sess.movementAllowed()) {
                float p[3]; position(now, p); int sl = node.sess.started() ? node.sess.slot() : (me < partner ? 1 : 2);
                bool continue_skip = false; std::vector<uint8_t> b = pk::makePlayerBytes((uint8_t)sl, now, p, 0, false); pk::Player pq;
                if (pk::decodePlayer(b.data(), b.size(), pq)) { if (!gate.allow(pq.tick)) continue_skip = true; else sent.record(pq); }
                if (!continue_skip) { enqueue(b, now); sentMoves++; }
                float o[3]; if (track.position(now, o)) { double d = std::sqrt((double)(o[0]-p[0])*(o[0]-p[0]) + (double)(o[2]-p[2])*(o[2]-p[2])); dlast = d; if (d < dmin) dmin = d; if (d > dmax) dmax = d; dcount++; }
            }
        }
        while (!pending.empty() && pending.front().at <= now) { sendto(s, pending.front().b.data(), pending.front().b.size(), 0, (sockaddr *)&dst, sizeof dst); pending.pop_front(); }
        std::this_thread::sleep_for(std::chrono::milliseconds(2));
    }
    uint64_t now = nowMs();
    const char *st = node.sess.state() == pk::SState::Joined ? "joined" : node.sess.state() == pk::SState::Handshake ? "handshake" : node.sess.state() == pk::SState::Refused ? "refused" : node.sess.state() == pk::SState::Legacy ? "legacy" : "off";
    const char *hl = node.sess.health(now) == pk::Health::Ok ? "ok" : node.sess.health(now) == pk::Health::Trouble ? "trouble" : "dropped";
    printf("{\"me\":%llu,\"slot\":%d,\"host\":%d,\"state\":\"%s\",\"rtt\":%d,\"roster\":%d,\"received\":%d,\"sent_moves\":%d,\"packets_sent\":%d,\"packets_dropped\":%d,"
           "\"desync_ok\":%d,\"desync_bad\":%d,\"desync_unknown\":%d,\"dist_min\":%.2f,\"dist_max\":%.2f,\"dist_last\":%.2f,\"health\":\"%s\",\"left_early\":%d,\"lane_sent\":%d,\"lane_applied\":%d}\n",
           (unsigned long long)me, node.sess.slot(), node.sess.isHost() ? 1 : 0, st, node.sess.rtt(), node.roster.count(), track.received(), sentMoves, sentTotal, dropped,
           desync.ok(), desync.mismatches(), desync.unknown(), dcount ? dmin : -1.0, dmax, dlast, hl, left ? 1 : 0, node.lane.stats().sent, node.lane.stats().applied);
    for (auto &n : node.takeNotes()) fprintf(stderr, "note: %s\n", n.c_str());
    (void)reported; close(s); return 0;
}
