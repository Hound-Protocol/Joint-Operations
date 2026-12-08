// Host tests for jo_packline.h (no Steam, no game). Build and run: native/loader/test/run.sh (see there).
#include "../jo_packline.h"
#include <cstdio>

static int g_fail = 0, g_ok = 0;
#define CHECK(cond) do { if (cond) g_ok++; else { g_fail++; printf("FAIL line %d: %s\n", __LINE__, #cond); } } while (0)

int main() {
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

    printf("packline tests: %d passed, %d failed\n", g_ok, g_fail);
    return g_fail ? 1 : 0;
}
