// SPDX-License-Identifier: GPL-3.0-or-later
#include "mgscoop/body_roster.hpp"

#include <cstdio>
#include <cstdlib>
#include <limits>

using namespace mgscoop::roster;

static int g_failed = 0;
#define CHECK(cond) do { if (!(cond)) { std::printf("Check failed at line %d: %s\n", __LINE__, #cond); ++g_failed; } } while (0)

namespace {

using Members = std::array<Member, kSlots>;

Member Up(float d) { Member m; m.present = m.connected = m.loaded = true; m.distance_m = d; return m; }

unsigned Count(std::uint16_t mask) { unsigned n = 0; for (; mask; mask >>= 1) n += mask & 1u; return n; }

// Small deterministic generator so failures reproduce.
struct Rng {
    std::uint32_t s;
    std::uint32_t next() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }
    float unit() { return static_cast<float>(next() % 100000u) / 100000.0f; }
};

void empty_and_local_only() {
    Members m{}; m[0] = Up(0);
    Settings st; st.body_cap = 4;
    const Plan p = Update(Plan{}, m, 0, st);
    CHECK(p.realized_mask == 0 && p.marker_mask == 0);
    CHECK(Consistent(p, 0, st));
}

void fills_up_to_the_cap_nearest_first() {
    Members m{};
    for (unsigned s = 0; s < kSlots; ++s) m[s] = Up(100.0f - static_cast<float>(s));   // slot 15 nearest
    Settings st; st.body_cap = 5;                                                       // local + 4 bodies
    Delta d;
    const Plan p = Update(Plan{}, m, 0, st, &d);
    CHECK(Count(p.realized_mask) == 4);
    CHECK(Count(p.marker_mask) == kSlots - 1 - 4);
    for (unsigned s = 12; s < 16; ++s) CHECK(p.realized_mask & (1u << s));              // 12..15 nearest
    CHECK(d.acquire_count == 4 && d.release_count == 0);
    CHECK(Consistent(p, 0, st));
}

void sixteen_bodies_when_cap_is_sixteen() {
    Members m{};
    for (unsigned s = 0; s < kSlots; ++s) m[s] = Up(10.0f * static_cast<float>(s));
    Settings st; st.body_cap = kSlots;
    const Plan p = Update(Plan{}, m, 3, st);
    CHECK(Count(p.realized_mask) == kSlots - 1);
    CHECK(p.marker_mask == 0);
    CHECK(Consistent(p, 3, st));
}

void stable_when_nothing_changes() {
    Members m{};
    for (unsigned s = 0; s < 8; ++s) m[s] = Up(20.0f + static_cast<float>(s));
    Settings st; st.body_cap = 4;
    Plan p = Update(Plan{}, m, 0, st);
    const Plan first = p;
    for (int i = 0; i < 500; ++i) { Delta d; p = Update(p, m, 0, st, &d); CHECK(d.acquire_count == 0 && d.release_count == 0); }
    CHECK(p.instance_of_slot == first.instance_of_slot);
}

void leave_frees_the_instance_and_promotes_a_marker() {
    Members m{};
    for (unsigned s = 0; s < 6; ++s) m[s] = Up(10.0f + static_cast<float>(s));
    Settings st; st.body_cap = 4;                                   // 3 bodies for slots 1..5
    Plan p = Update(Plan{}, m, 0, st);
    CHECK(p.realized_mask == 0b001110u);                            // slots 1,2,3
    m[2].present = false;                                           // slot 2 leaves
    Delta d;
    p = Update(p, m, 0, st, &d);
    CHECK(d.release_count == 1 && d.release_slot[0] == 2);
    CHECK(d.acquire_count == 1 && d.acquire_slot[0] == 4);          // nearest waiting marker
    CHECK(d.acquire_instance[0] == d.release_instance[0]);          // takes the freed instance
    CHECK(Consistent(p, 0, st));
}

void disconnected_or_unloaded_get_no_body() {
    Members m{};
    m[0] = Up(0); m[1] = Up(5); m[2] = Up(6); m[3] = Up(7);
    m[1].connected = false; m[2].loaded = false;
    Settings st; st.body_cap = 8;
    const Plan p = Update(Plan{}, m, 0, st);
    CHECK(p.realized_mask == (1u << 3));
    CHECK(p.marker_mask == ((1u << 1) | (1u << 2)));
}

void swap_needs_dwell_and_a_clear_margin() {
    Members m{};
    m[0] = Up(0); m[1] = Up(50); m[2] = Up(60);
    Settings st; st.body_cap = 2; st.min_dwell_ticks = 10; st.swap_ratio = 0.5f;   // one body only
    Plan p = Update(Plan{}, m, 0, st);
    CHECK(p.realized_mask == (1u << 1));
    m[2].distance_m = 10.0f;                                       // much nearer, but slot 1 is too young
    p = Update(p, m, 0, st);
    CHECK(p.realized_mask == (1u << 1));
    for (int i = 0; i < 12; ++i) p = Update(p, m, 0, st);          // dwell passes
    CHECK(p.realized_mask == (1u << 2));                           // swapped, margin 10 < 50*0.5
    CHECK(Consistent(p, 0, st));
    m[1].distance_m = 9.0f;                                        // slightly nearer than the holder: no flapping
    for (int i = 0; i < 100; ++i) p = Update(p, m, 0, st);
    CHECK(p.realized_mask == (1u << 2));
}

void lowering_the_cap_releases_high_instances() {
    Members m{};
    for (unsigned s = 0; s < 8; ++s) m[s] = Up(10.0f + static_cast<float>(s));
    Settings st; st.body_cap = 8;
    Plan p = Update(Plan{}, m, 0, st);
    CHECK(Count(p.realized_mask) == 7);
    st.body_cap = 3;                                               // memory pressure
    Delta d;
    p = Update(p, m, 0, st, &d);
    CHECK(Count(p.realized_mask) == 2);
    CHECK(d.release_count >= 5);
    CHECK(Consistent(p, 0, st));
}

void bad_distances_do_not_break_it() {
    Members m{};
    m[0] = Up(0); m[1] = Up(-3.0f); m[2] = Up(std::numeric_limits<float>::quiet_NaN()); m[3] = Up(4.0f);
    Settings st; st.body_cap = 3; st.swap_ratio = std::numeric_limits<float>::quiet_NaN();
    const Plan p = Update(Plan{}, m, 0, st);
    CHECK(p.realized_mask & (1u << 3));                            // the only valid distance wins first
    CHECK(Count(p.realized_mask) == 2);
    CHECK(Consistent(p, 0, st));
}

void local_slot_never_gets_a_body() {
    Members m{};
    for (unsigned s = 0; s < kSlots; ++s) m[s] = Up(1.0f + static_cast<float>(s));
    Settings st; st.body_cap = kSlots;
    for (std::uint8_t local = 0; local < kSlots; ++local) {
        const Plan p = Update(Plan{}, m, local, st);
        CHECK(!(p.realized_mask & (1u << local)) && !(p.marker_mask & (1u << local)));
        CHECK(Consistent(p, local, st));
    }
}

void randomized_invariants() {
    Rng rng{0x9E3779B9u};
    for (int run = 0; run < 400; ++run) {
        Settings st;
        st.body_cap = static_cast<std::uint8_t>(2 + rng.next() % (kSlots - 1));
        st.min_dwell_ticks = rng.next() % 40;
        st.swap_ratio = 0.3f + rng.unit() * 0.7f;
        const std::uint8_t local = static_cast<std::uint8_t>(rng.next() % kSlots);
        Members m{};
        Plan p;
        for (int step = 0; step < 300; ++step) {
            for (unsigned s = 0; s < kSlots; ++s) {
                if (rng.next() % 40 == 0) m[s].present = !m[s].present;
                if (rng.next() % 60 == 0) m[s].connected = !m[s].connected;
                if (rng.next() % 30 == 0) m[s].loaded = !m[s].loaded;
                if (!m[s].present) { m[s].connected = m[s].loaded = true; }
                m[s].distance_m = rng.next() % 50 == 0 ? -1.0f : rng.unit() * 300.0f;
            }
            if (rng.next() % 200 == 0) st.body_cap = static_cast<std::uint8_t>(2 + rng.next() % (kSlots - 1));
            Delta d;
            const Plan prev = p;
            p = Update(prev, m, local, st, &d);
            CHECK(Consistent(p, local, st));
            CHECK(Count(p.realized_mask) <= static_cast<unsigned>(Clamp(st).body_cap) - 1);
            for (unsigned s = 0; s < kSlots; ++s)   // a body only on an eligible, present, remote slot
                if (p.realized_mask & (1u << s)) CHECK(s != local && m[s].present && m[s].connected && m[s].loaded);
            // Every change is reported: instance maps differ only where the delta says so.
            unsigned changes = 0;
            for (unsigned s = 0; s < kSlots; ++s) if (prev.instance_of_slot[s] != p.instance_of_slot[s]) ++changes;
            CHECK(changes <= static_cast<unsigned>(d.release_count) + d.acquire_count);
            if (g_failed) { std::printf("  (run %d step %d)\n", run, step); return; }
        }
    }
}

}  // namespace

int main() {
    empty_and_local_only();
    fills_up_to_the_cap_nearest_first();
    sixteen_bodies_when_cap_is_sixteen();
    stable_when_nothing_changes();
    leave_frees_the_instance_and_promotes_a_marker();
    disconnected_or_unloaded_get_no_body();
    swap_needs_dwell_and_a_clear_margin();
    lowering_the_cap_releases_high_instances();
    bad_distances_do_not_break_it();
    local_slot_never_gets_a_body();
    randomized_invariants();
    if (g_failed) { std::printf("%d check(s) failed\n", g_failed); return 1; }
    std::printf("body roster: all checks passed\n");
    return 0;
}
