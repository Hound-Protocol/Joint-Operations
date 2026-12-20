#pragma once
// SPDX-License-Identifier: GPL-3.0-or-later
//
// Pure per-instance body lifecycle for crowd mode (instances >= first_instance): when to arm (set the
// realize bits), when the body counts as ready, when to place it, when to park it (clear the realize
// bits) and when to try again after a refusal. No Windows, no game memory: every engine effect goes
// through injected Ops, so the whole machine is host-tested against a fake engine.
//
//   parked --(show/move)--> arming --(realized && parts loaded)--> live --(hide)--> parked (cooldown)
//
// Safety rules enforced here (the Ops layer adds the engine-side guards):
//   - never more than one write sequence per instance per tick;
//   - after a refusal an instance backs off (kBackoffMs) and after kMaxRefusals in a row waits kLongBackoffMs;
//   - a parked instance is not re-armed for kUnparkCooldownMs (a parts reload costs seconds);
//   - arming that never completes is retried (bits re-ORed) every kRearmMs and abandoned after kArmTimeoutMs;
//   - Reset() forgets everything (mission change): nothing is written by Reset itself.
#include <cstddef>
#include <cstdint>

#include "mgscoop/state_sync.hpp"

namespace mgscoop::crowd_bodies {

inline constexpr unsigned kMaxInstances = 16;
inline constexpr std::uint64_t kBackoffMs = 500;
inline constexpr std::uint64_t kLongBackoffMs = 5000;
inline constexpr unsigned kMaxRefusals = 5;
inline constexpr std::uint64_t kUnparkCooldownMs = 3000;
inline constexpr std::uint64_t kRearmMs = 1000;
inline constexpr std::uint64_t kArmTimeoutMs = 30000;

// Each effect returns nullptr on success, otherwise a static reason string.
struct Ops {
    void* ctx = nullptr;
    const char* (*or_bits)(void* ctx, std::uint32_t instance) noexcept = nullptr;
    const char* (*clear_bits)(void* ctx, std::uint32_t instance) noexcept = nullptr;
    const char* (*write_slot)(void* ctx, std::uint32_t instance, const float (&xyzw)[4]) noexcept = nullptr;
    const char* (*apply)(void* ctx, const sync::PuppetCommand& command) noexcept = nullptr;
    bool (*ready)(void* ctx, std::uint32_t instance) noexcept = nullptr;   // realized AND parts loaded
    void (*log)(void* ctx, const char* line) noexcept = nullptr;
};

enum class Phase : std::uint8_t { parked, arming, live, abandoned };

struct InstanceStats {
    Phase phase = Phase::parked;
    std::uint32_t arms = 0, parks = 0, placements = 0, refusals = 0, abandoned = 0;
};

class Armer {
public:
    // Instances below first_instance are not handled here (instance 0 is the local player; instance 1 may
    // belong to the partner driver).
    explicit Armer(std::uint32_t first_instance = 2) noexcept : first_(first_instance) {}
    // One call per game tick with this tick's commands (may be empty).
    void Tick(const Ops& ops, const sync::PuppetCommand* commands, std::size_t count, std::uint64_t now_ms) noexcept;
    // Mission change / teardown: forget all state (writes nothing).
    void Reset() noexcept;
    // Clears the bits of every instance this armer set (call on a clean stop while the player still exists).
    void ParkAll(const Ops& ops) noexcept;
    InstanceStats stats(std::uint32_t instance) const noexcept {
        return instance < kMaxInstances ? inst_[instance].stats : InstanceStats{};
    }
    std::uint32_t first_instance() const noexcept { return first_; }

private:
    struct Inst {
        InstanceStats stats{};
        bool bits_set = false;
        bool want = false;                 // the latest command asked for this body to be shown
        bool first_place = false;          // the next placement is the first since arming
        sync::PuppetCommand last{};
        std::uint64_t phase_ms = 0;        // entered the current phase
        std::uint64_t next_try_ms = 0;     // backoff / cooldown gate
        std::uint64_t last_or_ms = 0;
        unsigned fail_run = 0;
    };
    void Refuse(const Ops& ops, Inst& s, std::uint32_t instance, const char* what, const char* why, std::uint64_t now) noexcept;
    void Log(const Ops& ops, const char* line) const noexcept { if (ops.log) ops.log(ops.ctx, line); }
    std::uint32_t first_;
    Inst inst_[kMaxInstances]{};
};

}  // namespace mgscoop::crowd_bodies
