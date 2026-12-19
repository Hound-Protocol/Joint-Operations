// SPDX-License-Identifier: GPL-3.0-or-later
#include "mgscoop/body_roster.hpp"

#include <cmath>

namespace mgscoop::roster {

Plan::Plan() noexcept {
    instance_of_slot.fill(kNoInstance);
    slot_of_instance.fill(kNoInstance);
    age_ticks.fill(0);
}

Settings Clamp(Settings s) noexcept {
    if (s.body_cap < 2) s.body_cap = 2;
    if (s.body_cap > kSlots) s.body_cap = static_cast<std::uint8_t>(kSlots);
    if (!(s.swap_ratio > 0.0f) || s.swap_ratio > 1.0f) s.swap_ratio = 0.7f;   // also rejects NaN
    return s;
}

namespace {

bool Eligible(const Member& m) noexcept { return m.present && m.connected && m.loaded; }

// Unknown or invalid distances sort last but are still eligible.
float Key(const Member& m) noexcept {
    return (std::isfinite(m.distance_m) && m.distance_m >= 0.0f) ? m.distance_m : 1.0e30f;
}

void Release(Plan& p, std::uint8_t slot, Delta* d) noexcept {
    const std::uint8_t inst = p.instance_of_slot[slot];
    if (inst == kNoInstance) return;
    if (d && d->release_count < kSlots) {
        d->release_slot[d->release_count] = slot;
        d->release_instance[d->release_count] = inst;
        ++d->release_count;
    }
    p.instance_of_slot[slot] = kNoInstance;
    p.slot_of_instance[inst] = kNoInstance;
    p.age_ticks[slot] = 0;
}

void Acquire(Plan& p, std::uint8_t slot, std::uint8_t inst, Delta* d) noexcept {
    p.instance_of_slot[slot] = inst;
    p.slot_of_instance[inst] = slot;
    p.age_ticks[slot] = 0;
    if (d && d->acquire_count < kSlots) {
        d->acquire_slot[d->acquire_count] = slot;
        d->acquire_instance[d->acquire_count] = inst;
        ++d->acquire_count;
    }
}

}  // namespace

Plan Update(const Plan& prev, const std::array<Member, kSlots>& members, std::uint8_t local_slot,
            const Settings& in_settings, Delta* delta) noexcept {
    const Settings st = Clamp(in_settings);
    if (delta) *delta = Delta{};
    Plan p = prev;

    // 1. Age bodies; release slots that left, dropped, or are the local slot, and any
    //    instance at or above the (possibly lowered) cap.
    for (std::uint8_t s = 0; s < kSlots; ++s) {
        if (p.instance_of_slot[s] == kNoInstance) continue;
        if (p.age_ticks[s] < 0xFFFFFFF0u) ++p.age_ticks[s];
        if (s == local_slot || !Eligible(members[s]) || p.instance_of_slot[s] >= st.body_cap) Release(p, s, delta);
    }

    // 2. Candidates without a body, nearest first (stable by slot number on ties).
    std::array<std::uint8_t, kSlots> cand{};
    std::size_t nc = 0;
    for (std::uint8_t s = 0; s < kSlots; ++s)
        if (s != local_slot && Eligible(members[s]) && p.instance_of_slot[s] == kNoInstance) cand[nc++] = s;
    for (std::size_t i = 1; i < nc; ++i) {   // insertion sort, nc <= 15
        const std::uint8_t v = cand[i];
        std::size_t j = i;
        while (j > 0 && (Key(members[cand[j - 1]]) > Key(members[v]) ||
                         (Key(members[cand[j - 1]]) == Key(members[v]) && cand[j - 1] > v))) {
            cand[j] = cand[j - 1];
            --j;
        }
        cand[j] = v;
    }

    // 3. Fill free instances 1..cap-1 with the nearest candidates.
    std::size_t next = 0;
    for (std::uint8_t inst = 1; inst < st.body_cap && next < nc; ++inst) {
        if (p.slot_of_instance[inst] != kNoInstance) continue;
        Acquire(p, cand[next++], inst, delta);
    }

    // 4. Swaps: a waiting candidate replaces the farthest settled body when it is clearly nearer.
    for (; next < nc; ++next) {
        const std::uint8_t c = cand[next];
        std::uint8_t victim = kNoInstance;
        float worst = -1.0f;
        for (std::uint8_t s = 0; s < kSlots; ++s) {
            if (p.instance_of_slot[s] == kNoInstance || p.age_ticks[s] < st.min_dwell_ticks) continue;
            if (Key(members[s]) > worst) { worst = Key(members[s]); victim = s; }
        }
        if (victim == kNoInstance) break;
        if (!(Key(members[c]) < worst * st.swap_ratio)) break;   // candidates are sorted: no later one is nearer
        const std::uint8_t inst = p.instance_of_slot[victim];
        Release(p, victim, delta);
        Acquire(p, c, inst, delta);
    }

    // 5. Masks.
    p.realized_mask = 0;
    p.marker_mask = 0;
    for (std::uint8_t s = 0; s < kSlots; ++s) {
        if (s == local_slot || !members[s].present) continue;
        if (p.instance_of_slot[s] != kNoInstance) p.realized_mask |= static_cast<std::uint16_t>(1u << s);
        else p.marker_mask |= static_cast<std::uint16_t>(1u << s);
    }
    return p;
}

bool Consistent(const Plan& p, std::uint8_t local_slot, const Settings& in_settings) noexcept {
    const Settings st = Clamp(in_settings);
    std::uint16_t seen_instances = 0;
    for (std::uint8_t s = 0; s < kSlots; ++s) {
        const std::uint8_t inst = p.instance_of_slot[s];
        if (inst == kNoInstance) {
            if (p.realized_mask & (1u << s)) return false;
            continue;
        }
        if (s == local_slot) return false;
        if (inst == 0 || inst >= st.body_cap || inst >= kSlots) return false;
        if (seen_instances & (1u << inst)) return false;
        seen_instances |= static_cast<std::uint16_t>(1u << inst);
        if (p.slot_of_instance[inst] != s) return false;
        if (!(p.realized_mask & (1u << s))) return false;
        if (p.marker_mask & (1u << s)) return false;
    }
    for (std::uint8_t i = 0; i < kSlots; ++i) {
        const std::uint8_t s = p.slot_of_instance[i];
        if (s == kNoInstance) continue;
        if (i == 0 || s >= kSlots || p.instance_of_slot[s] != i) return false;
    }
    return true;
}

}  // namespace mgscoop::roster
