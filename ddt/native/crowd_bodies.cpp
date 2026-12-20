// SPDX-License-Identifier: GPL-3.0-or-later
#include "mgscoop/crowd_bodies.hpp"

#include <cstdio>

namespace mgscoop::crowd_bodies {

void Armer::Reset() noexcept {
    for (auto& s : inst_) s = Inst{};
}

void Armer::Refuse(const Ops& ops, Inst& s, std::uint32_t instance, const char* what, const char* why, std::uint64_t now) noexcept {
    ++s.stats.refusals;
    ++s.fail_run;
    s.next_try_ms = now + (s.fail_run >= kMaxRefusals ? kLongBackoffMs : kBackoffMs);
    if (s.fail_run >= kMaxRefusals) s.fail_run = 0;
    if (s.stats.refusals <= 8) {   // capped: a stuck instance must not flood the log
        char line[160];
        std::snprintf(line, sizeof(line), "crowd_body=refused; instance=%u; op=%s; reason=%s\r\n", instance, what, why ? why : "?");
        Log(ops, line);
    }
}

void Armer::ParkAll(const Ops& ops) noexcept {
    for (std::uint32_t i = first_; i < kMaxInstances; ++i) {
        Inst& s = inst_[i];
        if (!s.bits_set || !ops.clear_bits) continue;
        if (!ops.clear_bits(ops.ctx, i)) { s.bits_set = false; s.stats.phase = Phase::parked; ++s.stats.parks; }
    }
}

void Armer::Tick(const Ops& ops, const sync::PuppetCommand* commands, std::size_t count, std::uint64_t now) noexcept {
    // 1. Latest request per instance.
    for (std::size_t k = 0; k < count; ++k) {
        const auto& c = commands[k];
        if (c.instance < first_ || c.instance >= kMaxInstances) continue;
        Inst& s = inst_[c.instance];
        switch (c.op) {
        case sync::PuppetOp::show:
        case sync::PuppetOp::move:
            s.want = true;
            s.last = c;
            break;
        case sync::PuppetOp::hide: s.want = false; break;
        case sync::PuppetOp::none: break;
        }
    }
    // 2. Advance each instance by at most one effect.
    for (std::uint32_t i = first_; i < kMaxInstances; ++i) {
        Inst& s = inst_[i];
        auto& st = s.stats;
        if (!ops.or_bits || !ops.clear_bits || !ops.write_slot || !ops.apply || !ops.ready) return;   // not wired: do nothing
        if (st.phase == Phase::abandoned) {
            if (!s.want) { st.phase = Phase::parked; s.next_try_ms = now + kUnparkCooldownMs; }   // asked to hide: forgiven
            continue;
        }
        if (!s.want) {
            if (s.bits_set && now >= s.next_try_ms) {
                if (const char* why = ops.clear_bits(ops.ctx, i)) { Refuse(ops, s, i, "clear_bits", why, now); continue; }
                s.bits_set = false;
                ++st.parks;
                s.fail_run = 0;
                s.next_try_ms = now + kUnparkCooldownMs;
                st.phase = Phase::parked;
            } else if (!s.bits_set && st.phase != Phase::parked) {
                st.phase = Phase::parked;
            }
            continue;
        }
        if (now < s.next_try_ms) continue;
        switch (st.phase) {
        case Phase::parked: {
            alignas(16) const float slot[4] = {s.last.position[0], s.last.position[1], s.last.position[2], 0.0f};
            if (const char* why = ops.write_slot(ops.ctx, i, slot)) { Refuse(ops, s, i, "write_slot", why, now); break; }
            if (const char* why = ops.or_bits(ops.ctx, i)) { Refuse(ops, s, i, "or_bits", why, now); break; }
            s.bits_set = true;
            s.first_place = true;                        // the first placement after arming is a teleport
            s.fail_run = 0;
            s.last_or_ms = s.phase_ms = now;
            st.phase = Phase::arming;
            ++st.arms;
            break;
        }
        case Phase::arming: {
            if (ops.ready(ops.ctx, i)) {
                st.phase = Phase::live;
                s.fail_run = 0;
                break;                                  // the first placement happens next tick (one effect per tick)
            }
            if (now - s.phase_ms >= kArmTimeoutMs) {
                if (ops.clear_bits(ops.ctx, i) == nullptr) s.bits_set = false;
                st.phase = Phase::abandoned;
                ++st.abandoned;
                Log(ops, "crowd_body=abandoned; reason=arm_timeout\r\n");
                break;
            }
            if (now - s.last_or_ms >= kRearmMs) {       // keep the bits asserted while the engine catches up
                if (const char* why = ops.or_bits(ops.ctx, i)) Refuse(ops, s, i, "or_bits", why, now);
                else s.last_or_ms = now;
            }
            break;
        }
        case Phase::live: {
            if (!ops.ready(ops.ctx, i)) {               // the engine dropped it: go back to arming (no park, bits stay)
                st.phase = Phase::arming;
                s.phase_ms = s.last_or_ms = now;
                (void)ops.or_bits(ops.ctx, i);
                break;
            }
            sync::PuppetCommand out = s.last;
            if (s.first_place) out.snap = true;
            if (const char* why = ops.apply(ops.ctx, out)) { Refuse(ops, s, i, "apply", why, now); break; }
            ++st.placements;
            s.fail_run = 0;
            s.first_place = false;                      // after that the stream is a plain follow
            break;
        }
        case Phase::abandoned: break;
        }
    }
}

}  // namespace mgscoop::crowd_bodies
