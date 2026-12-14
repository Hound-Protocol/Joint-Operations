// SPDX-License-Identifier: GPL-3.0-only WITH LicenseRef-JO-Steamworks-MGSV-exception
// Copyright (C) 2026 Hound Protocol and contributors
// jo_impair.h: a seedable model of a bad network link, for host tests (method idea from the DDT docs, own code).
// Pure and portable: no sockets, no clock, no Windows calls. The same seed always gives the same run, so a failing run can be replayed.
// Loss is either even (each packet lost with the same chance) or in bursts (Gilbert-Elliott: a good state and a bad state).
#pragma once
#include <stdint.h>

namespace joimp {

// splitmix64: small, fast, good enough for test noise. Not for security.
struct Rng {
    uint64_t s;
    explicit Rng(uint64_t seed = 1) : s(seed) {}
    uint64_t next() { uint64_t z = (s += 0x9E3779B97F4A7C15ull); z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull; z = (z ^ (z >> 27)) * 0x94D049BB133111EBull; return z ^ (z >> 31); }
    // uniform in [0, 1000000)
    uint32_t ppm() { return (uint32_t)(next() % 1000000ull); }
    // uniform integer in [lo, hi]
    int range(int lo, int hi) { return hi <= lo ? lo : lo + (int)(next() % (uint64_t)(hi - lo + 1)); }
};

struct Config {
    // chances in parts per million (1,000,000 = always)
    uint32_t lossGood = 0;        // loss while in the good state (or the even loss when burst is off)
    uint32_t lossBad = 0;         // loss while in the bad state (burst mode only)
    uint32_t goodToBad = 0;       // chance per packet to enter the bad state; 0 = burst mode off
    uint32_t badToGood = 300000;  // chance per packet to leave the bad state
    uint32_t dupPpm = 0;          // chance a packet is delivered twice
    uint32_t reorderPpm = 0;      // chance a packet gets extra delay so later ones can pass it
    int baseDelayMs = 20;         // one-way delay
    int jitterMs = 0;             // plus a random 0..jitterMs
    int reorderExtraMs = 60;      // extra delay for a reordered packet
};

struct Delivery { int copies; int delayMs[2]; };   // copies 0 = lost

struct Link {
    Config cfg; Rng rng; bool bad = false;
    long sent = 0, lost = 0, duplicated = 0, reordered = 0;
    Link(const Config &c, uint64_t seed) : cfg(c), rng(seed) {}
    // one decision for one packet
    Delivery decide() {
        sent++;
        if (cfg.goodToBad) {   // burst mode: move between the two states first
            if (!bad && rng.ppm() < cfg.goodToBad) bad = true; else if (bad && rng.ppm() < cfg.badToGood) bad = false;
        }
        uint32_t loss = bad ? cfg.lossBad : cfg.lossGood;
        Delivery d; d.copies = 1; d.delayMs[0] = d.delayMs[1] = 0;
        if (loss && rng.ppm() < loss) { lost++; d.copies = 0; return d; }
        int base = cfg.baseDelayMs + rng.range(0, cfg.jitterMs);
        if (cfg.reorderPpm && rng.ppm() < cfg.reorderPpm) { base += cfg.reorderExtraMs; reordered++; }
        d.delayMs[0] = base;
        if (cfg.dupPpm && rng.ppm() < cfg.dupPpm) { d.copies = 2; d.delayMs[1] = base + 3 + rng.range(0, cfg.jitterMs); duplicated++; }
        return d;
    }
};

}  // namespace joimp
