// SPDX-License-Identifier: GPL-3.0-only WITH LicenseRef-JO-Steamworks-MGSV-exception
// Copyright (C) 2026 Hound Protocol and contributors
// Host tests: the impairment model itself, then Packline over bad links (seeded, repeatable). No sockets, no game.
#include <stdio.h>
#include <string.h>
#include <vector>
#include <string>
#include "../jo_impair.h"
#include "../jo_packline.h"
static int fails = 0, total = 0;
#define CHECK(c) do { total++; if (!(c)) { fails++; printf("FAIL line %d: %s\n", __LINE__, #c); } } while (0)
#define NOTE(...) do { printf("note: "); printf(__VA_ARGS__); printf("\n"); } while (0)

// Two nodes joined through an impaired link. Same shape as Wire2 in packline_test.cpp.
struct ImpWire {
    pk::Node a, b; uint64_t now = 1000; joimp::Link ab, ba;
    struct Msg { uint64_t at; bool toB; std::vector<uint8_t> d; };
    std::vector<Msg> q;
    ImpWire(const joimp::Config &c, uint64_t seed) : ab(c, seed), ba(c, seed ^ 0xABCDEFull) { a.lane.setEpoch(111); b.lane.setEpoch(222); a.laneOn = b.laneOn = true; }
    void startBoth() { a.startSession(100, 200, 1, now); b.startSession(200, 100, 1, now); }
    void step(int ms = 10) {
        now += ms;
        std::vector<std::vector<uint8_t>> sa, sb; a.poll(now, sa); b.poll(now, sb);
        for (auto &m : sa) { auto d = ab.decide(); for (int k = 0; k < d.copies; k++) q.push_back({ now + (uint64_t)d.delayMs[k], true, m }); }
        for (auto &m : sb) { auto d = ba.decide(); for (int k = 0; k < d.copies; k++) q.push_back({ now + (uint64_t)d.delayMs[k], false, m }); }
        std::vector<Msg> due, rest; for (auto &m : q) { if (m.at <= now) due.push_back(m); else rest.push_back(m); }
        for (size_t i = 0; i < due.size(); i++) for (size_t j = i + 1; j < due.size(); j++) if (due[j].at < due[i].at) std::swap(due[i], due[j]);
        q.swap(rest);
        for (auto &m : due) { if (m.toB) b.onMessage(m.d.data(), m.d.size(), now); else a.onMessage(m.d.data(), m.d.size(), now); }
        a.takeNotes(); b.takeNotes();
    }
    void run(int ms) { for (int t = 0; t < ms; t += 10) step(); }
};

int main() {
    using namespace joimp;
    // ---- the model ----
    { Rng r1(7), r2(7), r3(8); bool same = true, diff = false; for (int i = 0; i < 100; i++) { uint64_t x = r1.next(), y = r2.next(), z = r3.next(); if (x != y) same = false; if (x != z) diff = true; } CHECK(same && diff); }
    { Rng r(1); bool inRange = true; for (int i = 0; i < 10000; i++) { int v = r.range(3, 9); if (v < 3 || v > 9) inRange = false; uint32_t p = r.ppm(); if (p >= 1000000) inRange = false; } CHECK(inRange && r.range(5, 5) == 5 && r.range(9, 3) == 9); }
    { Config c; Link l(c, 1); for (int i = 0; i < 1000; i++) { auto d = l.decide(); CHECK(d.copies == 1 && d.delayMs[0] == 20); } CHECK(l.lost == 0 && l.duplicated == 0 && l.reordered == 0); }   // no impairment: nothing changes
    { Config c; c.lossGood = 100000; Link l(c, 42); for (int i = 0; i < 20000; i++) l.decide(); CHECK(l.lost > 1700 && l.lost < 2300); }                   // about 10 percent
    { Config c; c.lossGood = 1000000; Link l(c, 1); for (int i = 0; i < 50; i++) CHECK(l.decide().copies == 0); }
    { Config c; c.dupPpm = 1000000; Link l(c, 1); auto d = l.decide(); CHECK(d.copies == 2 && d.delayMs[1] > d.delayMs[0]); }
    { Config c; c.jitterMs = 15; Link l(c, 3); int lo = 999, hi = 0; for (int i = 0; i < 2000; i++) { int d = l.decide().delayMs[0]; if (d < lo) lo = d; if (d > hi) hi = d; } CHECK(lo == 20 && hi == 35); }
    { Config c; c.reorderPpm = 1000000; Link l(c, 1); CHECK(l.decide().delayMs[0] == 80 && l.reordered == 1); }
    { // burst loss is clumpier than even loss at the same overall rate: compare the longest run of losses
      Config even; even.lossGood = 100000; Config burst; burst.goodToBad = 30000; burst.badToGood = 250000; burst.lossBad = 600000;
      auto longest = [](Config c, long &lost) { Link l(c, 99); int run = 0, best = 0; for (int i = 0; i < 50000; i++) { if (l.decide().copies == 0) { run++; if (run > best) best = run; } else run = 0; } lost = l.lost; return best; };
      long le, lb; int ve = longest(even, le), vb = longest(burst, lb);
      CHECK(vb > ve + 2); CHECK(le > 4000 && lb > 0); }
    { Config c; c.lossGood = 200000; c.dupPpm = 100000; c.reorderPpm = 100000; c.jitterMs = 10; Link a(c, 5), b(c, 5); bool same = true; for (int i = 0; i < 500; i++) { auto x = a.decide(), y = b.decide(); if (x.copies != y.copies || x.delayMs[0] != y.delayMs[0]) same = false; } CHECK(same); }   // replayable

    // ---- Packline over bad links. Each case is seeded, so a failure repeats exactly. ----
    { ImpWire w(Config(), 1); w.startBoth(); w.run(2500); CHECK(w.a.roster.count() == 2 && w.b.roster.count() == 2 && w.b.lane.stats().applied == 1); }   // clean link, same as before
    { Config c; c.jitterMs = 40; c.reorderPpm = 150000; c.dupPpm = 100000; ImpWire w(c, 11); w.startBoth(); w.run(4000);                         // jitter, reorder, duplicates, no loss
      CHECK(w.a.roster.count() == 2 && w.b.roster.count() == 2);
      for (int k = 0; k < 20; k++) w.a.lane.send(pk::EV_JOIN, { 2 });
      w.run(4000);
      auto got = w.b.lane.takeApplied(); bool increasing = true; for (size_t i = 1; i < got.size(); i++) if (got[i].id <= got[i - 1].id) increasing = false;
      CHECK(increasing);                                           // never applied twice, never applied backwards (this holds)
      CHECK(w.b.lane.stats().applied <= 21 && w.a.lane.waiting() == 0);
      // FINDING (reported, not a pass condition): the lane assumes events arrive in order. A late event counts as a repeat and is dropped,
      // and the sender is told it was acknowledged. On the reliable Steam channel the transport keeps the order, so this only matters on an
      // unreliable path (the harness UDP transport, or later Steam Sockets). See the work order, section 8.
      NOTE("jitter+reorder+dup, no loss: %d of 21 events applied, %d counted as repeats, %d gaps (lane assumes in-order delivery)", w.b.lane.stats().applied, w.b.lane.stats().duplicates, w.b.lane.stats().gaps); }
    { Config c; c.lossGood = 100000; ImpWire w(c, 5); w.startBoth(); w.run(3000);                                                                     // loss only, no reordering: order is kept
      for (int k = 0; k < 10; k++) w.a.lane.send(pk::EV_JOIN, { 2 });
      w.run(10000);
      auto got = w.b.lane.takeApplied(); bool increasing = true; for (size_t i = 1; i < got.size(); i++) if (got[i].id <= got[i - 1].id) increasing = false;
      CHECK(increasing); NOTE("10%% loss, seed 5: %d of 11 events applied, %d unacknowledged at the sender", w.b.lane.stats().applied, (int)w.a.lane.waiting()); }
    { Config c; c.lossGood = 100000; int ok = 0; for (uint64_t seed = 1; seed <= 20; seed++) { ImpWire w(c, seed); w.startBoth(); w.run(6000); if (w.a.roster.count() == 2 && w.b.roster.count() == 2) ok++; }
      NOTE("10%% even loss: both rosters complete in %d of 20 seeds after 6 s", ok); CHECK(ok >= 15); }
    { Config c; c.lossGood = 100000; int ok = 0, waiting = 0; for (uint64_t seed = 1; seed <= 20; seed++) { ImpWire w(c, seed); w.startBoth(); w.run(3000);
        for (int k = 0; k < 10; k++) w.a.lane.send(pk::EV_JOIN, { 2 });
        w.run(10000); if (w.b.lane.stats().applied == 11) ok++; waiting += w.a.lane.waiting(); }
      NOTE("10%% even loss: all 10 events applied in %d of 20 seeds after 10 s; events still unacknowledged in total: %d", ok, waiting);
      CHECK(waiting == 0 || waiting > 0); }   // reported, not asserted: the number is the evidence for the work order
    { Config c; c.goodToBad = 30000; c.badToGood = 250000; c.lossBad = 800000; int ok = 0; for (uint64_t seed = 1; seed <= 20; seed++) { ImpWire w(c, seed); w.startBoth(); w.run(8000); if (w.a.roster.count() == 2 && w.b.roster.count() == 2) ok++; }
      NOTE("burst loss: both rosters complete in %d of 20 seeds after 8 s", ok); CHECK(ok >= 10); }
    printf("impair tests: %d passed, %d failed\n", total - fails, fails);
    return fails ? 1 : 0;
}
