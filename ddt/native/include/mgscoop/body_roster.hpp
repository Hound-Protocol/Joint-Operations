#pragma once
// SPDX-License-Identifier: GPL-3.0-or-later
//
// Body roster: decides which remote players get a real body and which instance
// index each body uses on THIS machine. Pure policy, no engine access.
//
// Why: the engine has a fixed number of realized player instances (a memory
// budget, see the 16-player plan). With up to 16 players some remotes may have
// to be shown as a marker only. This module keeps that choice stable, bounded
// and testable on the host. The driver and the allocation package consume it.
//
// Instance 0 is always the local player. Remote players use instances 1..cap-1.
#include <array>
#include <cstddef>
#include <cstdint>

#include "mgscoop/session.hpp"

namespace mgscoop::roster {

constexpr std::size_t kSlots = max_players;          // session slots 0..kSlots-1
constexpr std::uint8_t kNoInstance = 0xFF;

struct Member {
    bool present = false;       // slot is in the session roster
    bool connected = false;     // link is alive (not in a 15 s silence)
    bool loaded = false;        // finished loading the mission
    float distance_m = 0.0f;    // distance to the local player; <0 or NaN = unknown
};

struct Settings {
    std::uint8_t body_cap = 2;          // realized instances incl. the local one (2..kSlots)
    float swap_ratio = 0.7f;            // a challenger must be this much nearer than the victim
    std::uint32_t min_dwell_ticks = 90; // a body keeps its instance at least this long
};

struct Plan {
    // instance_of_slot[s] = instance index 1..cap-1 for a realized remote, else kNoInstance.
    std::array<std::uint8_t, kSlots> instance_of_slot{};
    // slot_of_instance[i] = remote slot using instance i (i >= 1), else kNoInstance.
    std::array<std::uint8_t, kSlots> slot_of_instance{};
    std::array<std::uint32_t, kSlots> age_ticks{};   // ticks since the slot got its instance
    std::uint16_t realized_mask = 0;                 // bit per slot with a body
    std::uint16_t marker_mask = 0;                   // bit per slot shown as marker only
    Plan() noexcept;
};

struct Delta {
    // Instances that must be released or taken this update, for the driver to act on.
    std::uint8_t release_count = 0;
    std::uint8_t release_slot[kSlots]{};
    std::uint8_t release_instance[kSlots]{};
    std::uint8_t acquire_count = 0;
    std::uint8_t acquire_slot[kSlots]{};
    std::uint8_t acquire_instance[kSlots]{};
};

// One update. `local_slot` is this machine's own session slot (never given a body).
// Returns the new plan; `delta` (optional) lists what changed against `prev`.
Plan Update(const Plan& prev, const std::array<Member, kSlots>& members, std::uint8_t local_slot,
            const Settings& settings, Delta* delta = nullptr) noexcept;

// Validates the settings and clamps them into the supported range.
Settings Clamp(Settings s) noexcept;

// Self-check used by tests and by debug builds: no duplicate instances, caps respected,
// masks consistent with the arrays.
bool Consistent(const Plan& plan, std::uint8_t local_slot, const Settings& settings) noexcept;

}  // namespace mgscoop::roster
