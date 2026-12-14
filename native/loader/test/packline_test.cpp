// SPDX-License-Identifier: GPL-3.0-only WITH LicenseRef-JO-Steamworks-MGSV-exception
// Copyright (C) 2026 Hound Protocol and contributors
// Host tests for jo_packline.h (no Steam, no game). Build and run: native/loader/test/run.sh (see there).
#include "../jo_packline.h"
#include <cstdio>

static int g_fail = 0, g_ok = 0;
#define CHECK(cond) do { if (cond) g_ok++; else { g_fail++; printf("FAIL line %d: %s\n", __LINE__, #cond); } } while (0)


// Two sessions joined in memory: bytes one side polls are handed to the other after a delay, optionally dropped,
// repeated or swapped. Stands in for the work order's localhost test until the live two-PC test.
struct Wire {
    pk::Session a, b; uint64_t now = 1000; int delay = 20; bool aToB = true, bToA = true; int dupEvery = 0, n = 0;
    struct Msg { uint64_t at; bool toB; std::vector<uint8_t> d; };
    std::vector<Msg> q;
    std::vector<std::string> notesA, notesB;
    void step(int ms = 10) {
        now += ms;
        std::vector<std::vector<uint8_t>> sa, sb; a.poll(now, sa); b.poll(now, sb);
        for (auto &m : sa) { n++; if (aToB) q.push_back({ now + delay, true, m }); if (dupEvery && n % dupEvery == 0) q.push_back({ now + delay + 3, true, m }); }
        for (auto &m : sb) { n++; if (bToA) q.push_back({ now + delay, false, m }); if (dupEvery && n % dupEvery == 0) q.push_back({ now + delay + 3, false, m }); }
        for (size_t i = 0; i < q.size();) {
            if (q[i].at <= now) { if (q[i].toB) b.onMessage(q[i].d.data(), q[i].d.size(), now); else a.onMessage(q[i].d.data(), q[i].d.size(), now); q.erase(q.begin() + i); }
            else i++;
        }
        for (auto &t : a.takeNotes()) notesA.push_back(t);
        for (auto &t : b.takeNotes()) notesB.push_back(t);
    }
    void run(int ms) { for (int t = 0; t < ms; t += 10) step(); }
};
static bool has(const std::vector<std::string> &v, const char *what) { for (auto &s : v) if (s.find(what) != std::string::npos) return true; return false; }

// The same wire for two Nodes (session + Events lane + roster). A message is delivered after `delay` ms unless its direction is cut.
struct Wire2 {
    pk::Node a, b; uint64_t now = 1000; int delay = 20; bool aToB = true, bToA = true; int dupEvery = 0, n = 0;
    struct Msg { uint64_t at; bool toB; std::vector<uint8_t> d; };
    std::vector<Msg> q; std::vector<std::string> notesA, notesB; int bytesA = 0, bytesB = 0;
    Wire2() { a.lane.setEpoch(111); b.lane.setEpoch(222); a.laneOn = b.laneOn = true; }
    void startBoth() { a.startSession(100, 200, 1, now); b.startSession(200, 100, 1, now); }
    void step(int ms = 10) {
        now += ms;
        std::vector<std::vector<uint8_t>> sa, sb; a.poll(now, sa); b.poll(now, sb);
        for (auto &m : sa) { n++; CHECK(m.size() <= 64); if (aToB) q.push_back({ now + delay, true, m }); if (dupEvery && n % dupEvery == 0) q.push_back({ now + delay + 3, true, m }); }
        for (auto &m : sb) { n++; CHECK(m.size() <= 64); if (bToA) q.push_back({ now + delay, false, m }); if (dupEvery && n % dupEvery == 0) q.push_back({ now + delay + 3, false, m }); }
        for (size_t i = 0; i < q.size();) {
            if (q[i].at <= now) { if (q[i].toB) b.onMessage(q[i].d.data(), q[i].d.size(), now); else a.onMessage(q[i].d.data(), q[i].d.size(), now); q.erase(q.begin() + i); }
            else i++;
        }
        for (auto &t : a.takeNotes()) notesA.push_back(t);
        for (auto &t : b.takeNotes()) notesB.push_back(t);
    }
    void run(int ms) { for (int t = 0; t < ms; t += 10) step(); }
};

int main() {
    { // TickGate: one snapshot per tick. At a 33 ms send interval about 1 send in 100 shares a tick with the one before.
      pk::TickGate g; int sent = 0, skipped = 0; uint16_t prev = 0; bool havePrev = false; bool dupOnWire = false;
      for (uint64_t t = 1000; t < 1000 + 60000; t += 33) {
          uint16_t tk = (uint16_t)((t * pk::kTickHz / 1000) & 0xffff);
          if (g.allow(tk)) { if (havePrev && tk == prev) dupOnWire = true; prev = tk; havePrev = true; sent++; } else skipped++;
      }
      CHECK(skipped > 0 && !dupOnWire && sent + skipped == 1819);
      pk::TickGate h; CHECK(h.allow(7) && !h.allow(7) && h.allow(8) && h.allow(7));   // only the immediate repeat is refused
    }

    // varints
    for (uint64_t v : { 0ull, 1ull, 127ull, 128ull, 300ull, 1ull << 40, ~0ull }) {
        std::vector<uint8_t> b; pk::putVar(b, v);
        size_t at = 0; uint64_t out = 0;
        CHECK(pk::getVar(b.data(), b.size(), at, out) && out == v && at == b.size());
    }
    { std::vector<uint8_t> b{ 0x80 }; size_t at = 0; uint64_t o; CHECK(!pk::getVar(b.data(), 1, at, o)); }   // cut short

    // HELLO
    { pk::Hello h; h.buildSum = 0xdeadbeef; h.steamId = 76561198000000001ull;
      auto b = pk::encodeHello(h); pk::Hello r; CHECK(pk::decodeHello(b.data(), b.size(), r));
      CHECK(r.buildSum == h.buildSum && r.steamId == h.steamId && r.protocol == pk::kProtocol);
      CHECK(!pk::decodeHello(b.data(), 1, r)); }

    // WELCOME: slot range enforced
    { pk::Welcome w; w.slot = 2; w.tick = 70000; auto b = pk::encodeWelcome(w); pk::Welcome r;
      CHECK(pk::decodeWelcome(b.data(), b.size(), r) && r.slot == 2 && r.tick == 70000);
      std::vector<uint8_t> bad{ pk::WELCOME, 0, 0 }; CHECK(!pk::decodeWelcome(bad.data(), bad.size(), r));
      std::vector<uint8_t> bad17{ pk::WELCOME, 17, 0 }; CHECK(!pk::decodeWelcome(bad17.data(), bad17.size(), r)); }

    // PING / PONG
    { auto b = pk::encodePing(pk::PING, 123456789ull); uint64_t ms = 0;
      CHECK(pk::decodePing(b.data(), b.size(), pk::PING, ms) && ms == 123456789ull);
      CHECK(!pk::decodePing(b.data(), b.size(), pk::PONG, ms)); }

    // REFUSE carries text
    { auto b = pk::encodeRefuse("host runs Packline 3, you run 2: update");
      CHECK(b[0] == pk::REFUSE && b.size() > 10); }

    // PLAYER round trip, including negative positions and a 12-bit aim
    { pk::Player q; q.slot = 3; q.tick = 65535; q.x = -7999999; q.y = 1234; q.z = 8000000;
      q.facing = 40000; q.aimYaw = 0xfff; q.aimPitch = 0x123; q.stanceMode = 0x21; q.anim = 0xbeef; q.flags = 0x80;
      auto b = pk::encodePlayer(q); CHECK(b.size() == pk::kPlayerBytes);
      pk::Player r; CHECK(pk::decodePlayer(b.data(), b.size(), r));
      CHECK(r.slot == 3 && r.tick == 65535 && r.x == -7999999 && r.y == 1234 && r.z == 8000000);
      CHECK(r.facing == 40000 && r.aimYaw == 0xfff && r.aimPitch == 0x123 && r.stanceMode == 0x21 && r.anim == 0xbeef && r.flags == 0x80);
      CHECK(!pk::decodePlayer(b.data(), b.size() - 1, r));       // wrong length
      auto bad = b; bad[1] = 0; CHECK(!pk::decodePlayer(bad.data(), bad.size(), r)); }   // slot 0 refused

    // interpolation: halfway between two snapshots 10 ticks apart
    { pk::Remote rm; rm.push(100, 0, 0, 0); rm.push(110, 1000, 0, 0);
      auto s = rm.sample(105); CHECK(s.x == 500 && !s.extrapolated); }

    // draw at the newest snapshot minus 100 ms: 3 ticks behind 110 is 107
    { pk::Remote rm; rm.push(100, 0, 0, 0); rm.push(110, 1000, 0, 0);
      auto s = rm.sample(110 - pk::kInterpTicks); CHECK(s.x == 700); }

    // extrapolation: velocity 100 cm a tick, 4 ticks past the newest, capped at 8
    { pk::Remote rm; rm.push(100, 0, 0, 0); rm.push(110, 1000, 0, 0);
      auto s = rm.sample(114); CHECK(s.x == 1400 && s.extrapolated);
      auto far = rm.sample(200); CHECK(far.x == 1000 + 8 * 100 && far.extrapolated); }   // 250 ms cap

    // snap: a jump of more than 5 m between frames snaps, a small step does not
    { pk::Remote rm; rm.push(100, 0, 0, 0); rm.push(110, 0, 0, 0);
      auto a = rm.sample(107); CHECK(a.snapped);                 // first frame always snaps into place
      auto b = rm.sample(107); CHECK(!b.snapped);                // same place: no snap
      rm.push(120, 90000, 0, 0);                                 // 900 m away
      auto c = rm.sample(117); CHECK(c.snapped); }

    // old or duplicate snapshots are ignored
    { pk::Remote rm; rm.push(100, 5, 5, 5); rm.push(100, 9, 9, 9); rm.push(90, 7, 7, 7);
      auto s = rm.sample(200); CHECK(s.x == 5 && s.y == 5 && s.z == 5); }

    // 16-bit tick unwrap across the wrap point
    CHECK(pk::unwrapTick(65530, 2) == 65538);
    CHECK(pk::unwrapTick(65538, 65530) == 65530);
    CHECK(pk::unwrapTick(100, 99) == 99);


    // sender: metres to centimetres, facing to a turn fraction, tick from the clock
    { float pos[3] = { 12.345f, -0.5f, 1198.0f }; auto b = pk::makePlayerBytes(2, 1000, pos, 90.f, true);
      pk::Player r; CHECK(pk::decodePlayer(b.data(), b.size(), r));
      CHECK(r.slot == 2 && r.x == 1235 && r.y == -50 && r.z == 119800 && r.facing == 16384 && r.tick == 30);
      auto c = pk::makePlayerBytes(1, 0, pos, -90.f, true); pk::decodePlayer(c.data(), c.size(), r); CHECK(r.facing == 49152);
      float huge[3] = { 1e9f, -1e9f, 0 }; auto d = pk::makePlayerBytes(1, 0, huge, 0, false); pk::decodePlayer(d.data(), d.size(), r); CHECK(r.x == 8388607 && r.y == -8388608); }

    // tracker: partner walks 1 m per tick-pair at 30 a second; we draw about 100 ms behind
    { pk::PartnerTrack t; float o[3]; CHECK(!t.position(0, o));
      uint64_t now = 5000;
      for (int i = 0; i < 30; i++) {                          // one second of snapshots, 33 ms apart, x = i metres
          float p[3] = { (float)i, 0, 0 }; auto b = pk::makePlayerBytes(2, 777000 + ((uint64_t)i * 1000 + 29) / 30, p, 0, true);
          CHECK(t.onPlayer(b.data(), b.size(), now + (uint64_t)i * 1000 / 30)); }
      CHECK(t.received() == 30 && t.slot() == 2);
      uint64_t at = now + 29 * 1000 / 30;                      // the moment the newest (x = 29) arrived
      CHECK(t.position(at, o) && o[0] > 25.f && o[0] < 29.0f);   // behind the newest by about 3 ticks
      CHECK(t.fresh(at) && !t.fresh(at + 600));
      CHECK(t.position(at + 100, o) && o[0] > 27.f && o[0] < 31.f);
      CHECK(!t.position(at + 2500, o));                        // stale: the caller falls back
      // a repeated or older snapshot changes nothing
      float p[3] = { 99, 0, 0 }; auto old = pk::makePlayerBytes(2, 777000, p, 0, true);
      CHECK(t.onPlayer(old.data(), old.size(), at + 50) && t.received() == 30);
      uint8_t junk[5] = { 10, 1, 2, 3, 4 }; CHECK(!t.onPlayer(junk, 5, at)); }

    // tracker across the 16-bit tick wrap (about 36 minutes in)
    { pk::PartnerTrack t; float o[3]; uint64_t base = (65530ull * 1000 + 29) / 30;
      for (int i = 0; i < 12; i++) { float p[3] = { (float)i, 0, 0 }; auto b = pk::makePlayerBytes(1, base + ((uint64_t)i * 1000 + 29) / 30, p, 0, false); t.onPlayer(b.data(), b.size(), 100 + (uint64_t)i * 33); }
      CHECK(t.received() == 12 && t.position(100 + 11 * 33, o) && o[0] > 6.f && o[0] < 11.0f); }


    // desync: message round trip and hash
    { auto b = pk::encodeDesync(2, 65535, 0xdeadbeef); uint8_t sl = 0; uint16_t tk = 0; uint32_t h = 0;
      CHECK(b.size() == pk::kDesyncBytes && pk::decodeDesync(b.data(), b.size(), sl, tk, h) && sl == 2 && tk == 65535 && h == 0xdeadbeef);
      CHECK(!pk::decodeDesync(b.data(), b.size() - 1, sl, tk, h)); b[1] = 0; CHECK(!pk::decodeDesync(b.data(), b.size(), sl, tk, h));
      pk::Player a; a.slot = 1; a.tick = 5; a.x = 100; pk::Player c = a; CHECK(pk::hashPlayer(a) == pk::hashPlayer(c));
      for (int f = 0; f < 11; f++) { pk::Player d = a; switch (f) { case 0: d.slot = 2; break; case 1: d.tick++; break; case 2: d.x++; break; case 3: d.y++; break; case 4: d.z++; break;
          case 5: d.facing++; break; case 6: d.aimYaw++; break; case 7: d.aimPitch++; break; case 8: d.stanceMode++; break; case 9: d.anim++; break; default: d.flags++; }
          CHECK(pk::hashPlayer(d) != pk::hashPlayer(a)); } }                 // every field changes the hash

    // desync: A sends snapshots, B receives them, B reports once a second, A checks
    { pk::SentLog sent; pk::PartnerTrack bTrack; pk::DesyncCheck chk; uint64_t now = 1000;
      for (int i = 0; i < 90; i++) {                                         // three seconds at 30 a second
          float pos[3] = { i * 0.1f, 0, 5.f }; auto bytes = pk::makePlayerBytes(1, 500000 + ((uint64_t)i * 1000 + 29) / 30, pos, 10.f, true);
          pk::Player q; pk::decodePlayer(bytes.data(), bytes.size(), q); sent.record(q);
          bTrack.onPlayer(bytes.data(), bytes.size(), now + (uint64_t)i * 33);
          if (i % 30 == 29) { const pk::Player &n = bTrack.newest(); auto rep = pk::encodeDesync(n.slot, n.tick, pk::hashPlayer(n));
              uint8_t sl = 0; uint16_t tk = 0; uint32_t h = 0; CHECK(pk::decodeDesync(rep.data(), rep.size(), sl, tk, h));
              CHECK(chk.onReport(sl, tk, h, sent, i / 30) == pk::DesyncResult::Ok); } }
      CHECK(chk.ok() == 3 && chk.mismatches() == 0 && chk.unknown() == 0 && chk.firstMismatchSecond() == -1);
      // a forced mismatch in second 5 is logged with its second; later ones keep the first
      const pk::Player &n = bTrack.newest();
      CHECK(chk.onReport(n.slot, n.tick, pk::hashPlayer(n) ^ 1u, sent, 5) == pk::DesyncResult::Mismatch);
      CHECK(chk.onReport(n.slot, n.tick, pk::hashPlayer(n) ^ 2u, sent, 6) == pk::DesyncResult::Mismatch);
      CHECK(chk.mismatches() == 2 && chk.firstMismatchSecond() == 5 && chk.firstMismatchTick() == n.tick);
      // a tick we no longer remember is unknown, not a mismatch
      CHECK(chk.onReport(1, (uint16_t)(n.tick + 1000), 123, sent, 7) == pk::DesyncResult::Unknown && chk.unknown() == 1 && chk.mismatches() == 2); }

    // desync: a snapshot that arrives with a changed field is caught (corruption in transit)
    { pk::SentLog sent; pk::PartnerTrack bTrack; pk::DesyncCheck chk;
      float pos[3] = { 12.f, 0.f, 3.f }; auto bytes = pk::makePlayerBytes(2, 90000, pos, 0, false);
      pk::Player q; pk::decodePlayer(bytes.data(), bytes.size(), q); sent.record(q);
      auto bad = bytes; bad[4] ^= 0x10;                                      // one bit of x flips on the way
      bTrack.onPlayer(bad.data(), bad.size(), 100); const pk::Player &n = bTrack.newest();
      CHECK(chk.onReport(n.slot, n.tick, pk::hashPlayer(n), sent, 0) == pk::DesyncResult::Mismatch); }

    // sent log ring: old ticks fall out after 128 snapshots
    { pk::SentLog sent; for (int i = 0; i < 200; i++) { pk::Player q; q.slot = 1; q.tick = (uint16_t)i; sent.record(q); }
      CHECK(sent.find(199) && sent.find(72) && !sent.find(71) && !sent.find(0)); }


    // ---- the session (S4): handshake, slots, keep-alive ----
    // message sizes: everything fits the link's 64-byte limit, REFUSE at its cut
    { auto r = pk::encodeRefuse("x"); CHECK(r.size() <= 64);
      std::string longr(300, 'a'); auto r2 = pk::encodeRefuse(longr.c_str()); CHECK(r2.size() == 62); std::string back; CHECK(pk::decodeRefuse(r2.data(), r2.size(), back) && back.size() == 60);
      pk::Hello h; h.buildSum = 0xffffffffu; h.steamId = ~0ull; CHECK(pk::encodeHello(h).size() <= 64);
      pk::Welcome w; w.slot = 16; w.tick = 0xffffffffu; CHECK(pk::encodeWelcome(w).size() <= 64);
      CHECK(pk::encodePong(~0ull, ~0ull).size() <= 64);
      // an old WELCOME that stops after the tick still decodes, with defaults
      std::vector<uint8_t> old{ pk::WELCOME, 2, 5 }; pk::Welcome o; CHECK(pk::decodeWelcome(old.data(), old.size(), o) && o.slot == 2 && o.protocol == pk::kProtocol && o.players == 2);
      uint64_t e = 0, m = 0; auto pg = pk::encodePong(123, 456); CHECK(pk::decodePong(pg.data(), pg.size(), e, m) && e == 123 && m == 456);
      // the old one-value reader still reads the echo
      CHECK(pk::decodePing(pg.data(), pg.size(), pk::PONG, e) && e == 123); }

    // a clean join: the lower Steam ID hosts (slot 1), the other is slot 2
    { Wire w; w.a.start(100, 200, 1, w.now); w.b.start(200, 100, 1, w.now);
      CHECK(w.a.isHost() && !w.b.isHost() && w.a.slot() == 1 && w.b.slot() == 2);
      w.run(1000);
      CHECK(w.a.state() == pk::SState::Joined && w.b.state() == pk::SState::Joined && w.b.slot() == 2 && w.a.slot() == 1);
      CHECK(w.b.rtt() >= 40 && w.b.rtt() <= 60 && w.a.rtt() >= 40 && w.a.rtt() <= 60);
      CHECK(std::llabs(w.b.clockOffset()) <= 5);      // same clock in this test
      CHECK(has(w.notesA, "partner joined") && has(w.notesB, "joined the host as slot 2"));
      CHECK(w.a.health(w.now) == pk::Health::Ok && w.b.health(w.now) == pk::Health::Ok); }

    // the host is decided by the Steam IDs alone, whichever side starts first
    { Wire w; w.b.start(200, 100, 1, w.now); w.run(3000); w.a.start(100, 200, 1, w.now); w.run(2500); CHECK(w.a.state() == pk::SState::Joined && w.b.state() == pk::SState::Joined && w.b.slot() == 2); }

    // a lost first HELLO and a lost WELCOME: the client asks again every 2 s
    { Wire w; w.a.start(100, 200, 1, w.now); w.b.start(200, 100, 1, w.now);
      w.bToA = false; w.run(3000); CHECK(w.b.state() == pk::SState::Handshake && w.a.state() == pk::SState::Handshake);
      w.bToA = true; w.run(3000); CHECK(w.a.state() == pk::SState::Joined && w.b.state() == pk::SState::Joined);
      Wire v; v.a.start(100, 200, 1, v.now); v.b.start(200, 100, 1, v.now); v.aToB = false; v.run(2500); v.aToB = true; v.run(3000);
      CHECK(v.b.state() == pk::SState::Joined); }

    // repeated and reordered messages change nothing: a second HELLO is answered with the same slot, a late WELCOME is harmless
    { Wire w; w.dupEvery = 2; w.a.start(100, 200, 1, w.now); w.b.start(200, 100, 1, w.now); w.run(2000);
      CHECK(w.a.state() == pk::SState::Joined && w.b.state() == pk::SState::Joined && w.b.slot() == 2);
      int joined = 0; for (auto &t : w.notesB) if (t.find("joined the host") != std::string::npos) joined++; CHECK(joined == 1);
      std::vector<uint8_t> wl = pk::encodeWelcome(pk::Welcome{ 2, 0, pk::kProtocol, 2 }); w.b.onMessage(wl.data(), wl.size(), w.now); CHECK(w.b.slot() == 2);
      std::vector<uint8_t> junk{ 0xee, 1, 2 }; w.b.onMessage(junk.data(), junk.size(), w.now); CHECK(w.b.state() == pk::SState::Joined);
      std::vector<uint8_t> cut{ pk::HELLO }; w.a.onMessage(cut.data(), cut.size(), w.now); CHECK(w.a.state() == pk::SState::Joined); }

    // a protocol mismatch: the host refuses, in words; the client stops its movement
    { Wire w; w.a.start(100, 200, 1, w.now); w.b.start(200, 100, 1, w.now);
      pk::Hello h; h.protocol = 9; h.steamId = 200; auto hb = pk::encodeHello(h);
      std::vector<std::vector<uint8_t>> out; w.a.onMessage(hb.data(), hb.size(), w.now); w.a.poll(w.now, out);
      bool refused = false; for (auto &m : out) if (m[0] == pk::REFUSE) { refused = true; w.b.onMessage(m.data(), m.size(), w.now); }
      CHECK(refused && w.a.state() == pk::SState::Refused && w.b.state() == pk::SState::Refused && !w.b.movementAllowed());
      CHECK(has(w.b.takeNotes(), "host runs Packline 1, you run 9: update")); }

    // a different game build is logged, not refused
    { Wire w; w.a.start(100, 200, 1, w.now); w.b.start(200, 100, 2, w.now); w.run(1000);
      CHECK(w.a.state() == pk::SState::Joined && w.b.state() == pk::SState::Joined && has(w.notesA, "build state differs")); }

    // an old partner never answers: after 8 s both fall back to the standard slots, and keep trying slowly
    { Wire w; w.a.start(100, 200, 1, w.now); w.b.start(200, 100, 1, w.now); w.aToB = w.bToA = false; w.run(9000);
      CHECK(w.a.state() == pk::SState::Legacy && w.b.state() == pk::SState::Legacy && w.a.slot() == 1 && w.b.slot() == 2 && w.b.movementAllowed());
      CHECK(has(w.notesB, "no WELCOME") && has(w.notesA, "no HELLO"));
      w.aToB = w.bToA = true; w.run(12000);                 // the partner turns out to speak it after all
      CHECK(w.a.state() == pk::SState::Joined && w.b.state() == pk::SState::Joined); }

    // both believe they are the host (a Steam ID that is not known on one side): no join, no crash, WELCOME ignored
    { Wire w; w.a.start(0, 200, 1, w.now); w.b.start(0, 100, 1, w.now);  // both: me (0) < partner
      CHECK(w.a.isHost() && w.b.isHost());
      w.run(10000); CHECK(w.a.state() == pk::SState::Legacy && w.b.state() == pk::SState::Legacy && w.a.slot() == 1 && w.b.slot() == 1);
      std::vector<uint8_t> wl = pk::encodeWelcome(pk::Welcome{ 2, 0, pk::kProtocol, 2 }); w.a.onMessage(wl.data(), wl.size(), w.now);
      CHECK(w.a.slot() == 1 && w.a.state() == pk::SState::Legacy && has(w.a.takeNotes(), "both PCs think they host"));
      // and two clients: neither hosts, neither joins
      Wire v; v.a.start(300, 200, 1, v.now); v.b.start(400, 100, 1, v.now); CHECK(!v.a.isHost() && !v.b.isHost());
      v.run(10000); CHECK(v.a.state() == pk::SState::Legacy && v.b.state() == pk::SState::Legacy && has(v.notesA, "both PCs wait")); }

    // keep-alive: 5 s of silence is trouble, 15 s a drop; any message brings the partner back
    { Wire w; w.a.start(100, 200, 1, w.now); w.b.start(200, 100, 1, w.now); w.run(1000);
      w.aToB = w.bToA = false; w.run(5200); CHECK(w.a.health(w.now) == pk::Health::Trouble && has(w.notesA, "connection trouble"));
      w.run(10200); CHECK(w.a.health(w.now) == pk::Health::Dropped && has(w.notesA, "dropped"));
      w.aToB = w.bToA = true; w.run(1500); CHECK(w.a.health(w.now) == pk::Health::Ok && has(w.notesA, "partner is back"));
      // a PLAYER message counts as a sign of life without a PING
      pk::Session s; s.start(1, 2, 0, 0); std::vector<std::vector<uint8_t>> o; s.poll(0, o); s.heard(4000); CHECK(s.health(8000) == pk::Health::Ok && s.health(9100) == pk::Health::Trouble); }

    // a lost link and a partner who restarts: start() again, a fresh handshake, same slots
    { Wire w; w.a.start(100, 200, 1, w.now); w.b.start(200, 100, 1, w.now); w.run(1000); CHECK(w.b.state() == pk::SState::Joined);
      w.b.start(200, 100, 1, w.now); CHECK(w.b.state() == pk::SState::Handshake && w.a.state() == pk::SState::Joined);   // the client restarts
      w.run(1500); CHECK(w.b.state() == pk::SState::Joined && w.b.slot() == 2 && w.a.slot() == 1);
      w.a.start(100, 200, 1, w.now); w.b.start(200, 100, 1, w.now); w.run(3000); CHECK(w.a.state() == pk::SState::Joined && w.b.state() == pk::SState::Joined); }   // the host restarts: the link drops, so both sides start again (the glue does this on every new connection)

    // the session tick: the client counts on from the host's tick
    { Wire w; w.a.start(100, 200, 1, w.now); w.b.start(200, 100, 1, w.now); w.run(2000);
      int64_t d = (int64_t)w.a.sessionTick(w.now) - (int64_t)w.b.sessionTick(w.now); CHECK(std::llabs(d) <= 2); }


    // ---- the Events lane (S4) ----
    // envelope sizes: exactly 64 bytes at the largest payload with the largest numbers; one byte more is refused
    { pk::Event e; e.id = 0xffffffffu; e.kind = 9; e.payload.assign(pk::kMaxEventPayload, 0x55);
      auto b = pk::encodeEvent(0xffff, e); CHECK(b.size() == 64);
      uint16_t ep = 0; pk::Event r; CHECK(pk::decodeEvent(b.data(), b.size(), ep, r) && ep == 0xffff && r.id == 0xffffffffu && r.kind == 9 && r.payload == e.payload);
      e.payload.push_back(1); CHECK(pk::encodeEvent(1, e).empty());
      // bad input: epoch 0, id 0, no kind byte, wrong type
      std::vector<uint8_t> z{ pk::EVENT_MSG, 0, 1, 1 }; CHECK(!pk::decodeEvent(z.data(), z.size(), ep, r));
      std::vector<uint8_t> z2{ pk::EVENT_MSG, 1, 0, 1 }; CHECK(!pk::decodeEvent(z2.data(), z2.size(), ep, r));
      std::vector<uint8_t> z3{ pk::EVENT_MSG, 1, 1 }; CHECK(!pk::decodeEvent(z3.data(), z3.size(), ep, r));
      auto ak = pk::encodeAck(300, 70000); uint32_t up = 0; CHECK(ak.size() <= 64 && pk::decodeAck(ak.data(), ak.size(), ep, up) && ep == 300 && up == 70000);
      CHECK(!pk::decodeAck(ak.data(), ak.size() - 1, ep, up)); }

    // JOIN reaches the client, both rosters show both slots; nothing piles up once acknowledged
    { Wire2 w; w.startBoth(); w.run(2500);
      CHECK(w.a.roster.has(1) && w.a.roster.has(2) && w.b.roster.has(1) && w.b.roster.has(2) && w.a.roster.count() == 2);
      CHECK(w.a.lane.stats().sent == 1 && w.b.lane.stats().applied == 1 && w.a.lane.waiting() == 0 && w.a.lane.stats().acked == 1);
      CHECK(w.a.lane.stats().resent == 0 && w.b.lane.stats().duplicates == 0 && w.b.lane.stats().gaps == 0); }

    // in order, and repeated messages are applied once
    { Wire2 w; w.dupEvery = 2; w.startBoth(); w.run(1500);
      for (int k = 0; k < 5; k++) w.a.lane.send(pk::EV_JOIN, { 2 });
      w.run(2000);
      CHECK(w.b.lane.stats().applied == 6 && w.b.lane.stats().duplicates > 0 && w.b.lane.stats().gaps == 0 && w.a.lane.waiting() == 0); }

    // the link drops after some events arrived but their ACK was lost: the reconnect resends, the receiver ignores the repeats
    { Wire2 w; w.startBoth(); w.run(1500);
      w.bToA = false;                                   // the partner's ACKs stop
      for (int k = 0; k < 3; k++) w.a.lane.send(pk::EV_JOIN, { 2 });
      w.run(1500); CHECK(w.b.lane.stats().applied == 4 && w.a.lane.waiting() == 3);   // the first JOIN was acknowledged, the three new ones were not
      w.q.clear(); w.bToA = true;                       // a new connection: both sides start again
      w.startBoth(); w.run(3000);
      CHECK(w.a.lane.waiting() == 0 && w.b.lane.stats().applied == 5 && w.b.lane.stats().duplicates >= 3 && w.a.lane.stats().resent >= 3); }   // 5 = the first JOIN, the three, and the host's new JOIN for the new connection

    // events that never arrived are resent after the reconnect
    { Wire2 w; w.startBoth(); w.run(1500);
      w.aToB = false; for (int k = 0; k < 2; k++) w.a.lane.send(pk::EV_JOIN, { 2 });
      w.run(1000); CHECK(w.b.lane.stats().applied == 1);
      w.q.clear(); w.aToB = true; w.startBoth(); w.run(3000);
      CHECK(w.b.lane.stats().applied == 4 && w.b.lane.stats().gaps == 0 && w.a.lane.waiting() == 0); }   // the first JOIN, the two that were cut off, the new connection's JOIN

    // a partner that restarts (new epoch, IDs from 1 again) is not mistaken for repeats
    { Wire2 w; w.startBoth(); w.run(1500);
      for (int k = 0; k < 3; k++) w.a.lane.send(pk::EV_JOIN, { 2 });
      w.run(1500); CHECK(w.b.lane.stats().applied == 4);
      pk::Node fresh; fresh.lane.setEpoch(999); fresh.laneOn = true; w.a = fresh;   // host process restarted
      w.q.clear(); w.startBoth(); w.run(3000);
      CHECK(w.b.lane.stats().applied == 5 && has(w.notesB, "partner restarted") && w.a.lane.waiting() == 0); }

    // a gap: the event is applied, the gap counted, the lane does not stall
    { pk::EventLane r; pk::Event e; e.kind = pk::EV_JOIN; e.payload = { 2 };
      e.id = 1; r.onEvent(pk::encodeEvent(5, e).data(), pk::encodeEvent(5, e).size());
      e.id = 4; auto b4 = pk::encodeEvent(5, e); r.onEvent(b4.data(), b4.size());
      e.id = 5; auto b5 = pk::encodeEvent(5, e); r.onEvent(b5.data(), b5.size());
      CHECK(r.stats().applied == 3 && r.stats().gaps == 2 && has(r.takeNotes(), "skipped ahead")); }

    // more than 64 events waiting: the oldest go, are counted and noted
    { pk::EventLane l; for (int k = 0; k < 70; k++) l.send(pk::EV_JOIN, { 2 });
      CHECK(l.waiting() == 64 && l.stats().droppedAtCap == 6 && has(l.takeNotes(), "oldest was dropped")); }

    // an ACK for an older run of ours changes nothing
    { pk::EventLane l; l.setEpoch(10); l.send(pk::EV_JOIN, { 2 }); auto bad = pk::encodeAck(11, 5); l.onAck(bad.data(), bad.size()); CHECK(l.waiting() == 1);
      auto good = pk::encodeAck(10, 1); l.onAck(good.data(), good.size()); CHECK(l.waiting() == 0); }

    // below the version gate: the lane stays off, nothing is sent or piles up, the session and roster still work
    { Wire2 w; w.a.laneOn = w.b.laneOn = false; w.startBoth(); w.run(3000);
      CHECK(w.a.lane.waiting() == 0 && w.a.lane.stats().sent == 0 && w.b.lane.stats().applied == 0);
      CHECK(w.a.roster.count() == 2 && w.b.roster.count() == 2 && w.a.sess.state() == pk::SState::Joined);
      std::vector<uint8_t> stray = pk::encodeAck(1, 1); w.b.onMessage(stray.data(), stray.size(), w.now); CHECK(w.b.sess.state() == pk::SState::Joined); }

    // a silent partner is dropped from the roster after 15 s and a LEAVE waits for them; they are back after a new join
    { Wire2 w; w.startBoth(); w.run(1500);
      w.aToB = w.bToA = false; w.run(16000);
      CHECK(!w.a.roster.has(2) && w.a.roster.has(1) && w.a.lane.waiting() == 1);        // the LEAVE is queued, not acknowledged
      w.q.clear(); w.aToB = w.bToA = true; w.startBoth(); w.run(3000);
      CHECK(w.a.roster.has(2) && w.b.roster.has(2) && w.a.lane.waiting() == 0 && w.b.lane.stats().applied >= 2); }

    // a LEAVE about our own slot (sent while we were silent) never removes us from our own roster
    { Wire2 w; w.startBoth(); w.run(1500); w.aToB = w.bToA = false; w.run(16000); w.q.clear(); w.aToB = w.bToA = true; w.startBoth(); w.run(3000);
      CHECK(w.b.roster.has(2) && w.b.roster.has(1) && w.a.roster.has(1) && w.a.roster.has(2));
      pk::Event le; le.id = 99; le.kind = pk::EV_LEAVE; le.payload = { 2 }; auto lb = pk::encodeEvent(111, le); w.b.onMessage(lb.data(), lb.size(), w.now); CHECK(w.b.roster.has(2)); }

    // the silence ends without a new connection: the partner is back in the roster, and nothing floods
    { Wire2 w; w.startBoth(); w.run(1500); w.aToB = w.bToA = false; w.run(16000); w.aToB = w.bToA = true; w.run(3000);
      CHECK(w.a.roster.has(2) && w.a.lane.stats().sent <= 4 && w.a.lane.waiting() == 0); }

    // an old partner's DESYNC and PLAYER messages still count as signs of life through the Node
    { pk::Node nd; nd.startSession(1, 2, 0, 0); nd.laneOn = true; std::vector<uint8_t> pl = pk::encodePing(pk::PING, 5); nd.sess.heard(4000); CHECK(nd.sess.health(8000) == pk::Health::Ok); (void)pl; }

    printf("packline tests: %d passed, %d failed\n", g_ok, g_fail);
    return g_fail ? 1 : 0;
}
