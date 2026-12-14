// SPDX-License-Identifier: GPL-3.0-only WITH LicenseRef-JO-Steamworks-MGSV-exception
// Copyright (C) 2026 Hound Protocol and contributors
// Remote actor bridge prototype (JO-POC-02).
//
// This is an engine-independent adapter seam between Packline's already-smoothed
// remote pose and a future, verified FOX Engine actor implementation. It contains
// no process-memory access, game addresses, hooks, patches, or input injection.
#pragma once

#include <array>
#include <cstddef>
#include <cmath>
#include <cstdint>

namespace jo::actorbridge {

constexpr uint8_t kMinSlot = 1;
constexpr uint8_t kMaxSlot = 16;
constexpr std::size_t kSlotCount = 17; // slot zero is deliberately unused
constexpr uint64_t kPoseFreshMs = 2000; // freshness window used by the current partner marker

struct Pose {
    uint8_t slot = 0;
    float x = 0.0f;          // world metres; already origin-normalized by the caller
    float y = 0.0f;
    float z = 0.0f;
    float facingTurns = 0.0f; // [0, 1), one full turn
    uint16_t aimYaw = 0;      // Packline's 12-bit representation
    uint16_t aimPitch = 0;    // Packline's 12-bit representation
    uint8_t stanceMode = 0;
    uint16_t animation = 0;
    uint8_t flags = 0;
};

// The only contract the native engine adapter will need to implement later.
// A real TppPlayer2 implementation is intentionally NOT provided until its
// creation, activation, update, and teardown APIs are proven on retail 1.0.15.4.
class ActorPort {
public:
    virtual ~ActorPort() = default;
    virtual bool spawn(uint8_t slot, const Pose &initialPose) = 0;
    virtual bool update(uint8_t slot, const Pose &pose) = 0;
    virtual void destroy(uint8_t slot) = 0;
};

struct TickResult {
    uint8_t spawned = 0;
    uint8_t updated = 0;
    uint8_t destroyed = 0;
};

// Input contract:
//  - submitPose() receives a pose sampled from Packline's interpolation track.
//  - tick() receives the authoritative session roster mask (bit 0 = slot 1).
//  - localSlot is excluded so a looped-back/local snapshot can never spawn a clone.
//
// Actor lifecycle is driven by roster membership, not packet arrival. A joined
// participant is not rendered until its first valid pose arrives. A LEAVE / link
// drop removes its roster bit; the actor is then destroyed exactly once.
class RemoteActorBridge {
public:
    bool submitPose(const Pose &pose, uint64_t nowMs) {
        if (!validPose(pose)) return false;
        SlotState &state = slots_[pose.slot];
        state.pose = pose;
        state.lastPoseMs = nowMs;
        state.hasPose = true;
        return true;
    }

    TickResult tick(uint64_t nowMs, uint32_t rosterMask, uint8_t localSlot,
                    ActorPort &port) {
        TickResult result;
        if (localSlot < kMinSlot || localSlot > kMaxSlot) return result;
        for (uint8_t slot = kMinSlot; slot <= kMaxSlot; ++slot) {
            SlotState &state = slots_[slot];
            const bool local = slot == localSlot;
            const bool present = (rosterMask & (uint32_t{1} << (slot - 1))) != 0;

            if (local) {
                if (state.spawned) {
                    port.destroy(slot);
                    ++result.destroyed;
                }
                state = SlotState{};
                continue;
            }

            if (!present) {
                // A snapshot can race ahead of JOIN. Keep it briefly as a pending
                // sample, but clear an actor immediately on a real roster exit.
                if (state.spawned || state.wasPresent) {
                    if (state.spawned) {
                        port.destroy(slot);
                        ++result.destroyed;
                    }
                    state = SlotState{};
                } else if (state.hasPose && nowMs >= state.lastPoseMs &&
                           nowMs - state.lastPoseMs > kPoseFreshMs) {
                    state = SlotState{};
                }
                continue;
            }

            state.wasPresent = true;

            // Roster membership may arrive before the first movement snapshot.
            if (!state.hasPose) continue;

            // A clock reset or stale track must not create/update an actor.
            if (nowMs < state.lastPoseMs) continue;
            if (nowMs - state.lastPoseMs > kPoseFreshMs) {
                state.hasPose = false; // keep an existing actor frozen until fresh data returns
                continue;
            }

            if (!state.spawned) {
                if (port.spawn(slot, state.pose)) {
                    state.spawned = true;
                    ++result.spawned;
                }
                continue;
            }

            if (port.update(slot, state.pose)) {
                ++result.updated;
            } else {
                // The engine-side object disappeared or rejected the update.
                // Tear it down, then allow a clean spawn attempt next tick.
                port.destroy(slot);
                state.spawned = false;
                ++result.destroyed;
            }
        }
        return result;
    }

    void clear(ActorPort &port) {
        for (uint8_t slot = kMinSlot; slot <= kMaxSlot; ++slot) {
            SlotState &state = slots_[slot];
            if (state.spawned) port.destroy(slot);
            state = SlotState{};
        }
    }

    bool isSpawned(uint8_t slot) const {
        return slot >= kMinSlot && slot <= kMaxSlot && slots_[slot].spawned;
    }

    bool hasPose(uint8_t slot) const {
        return slot >= kMinSlot && slot <= kMaxSlot && slots_[slot].hasPose;
    }

    uint8_t activeCount() const {
        uint8_t count = 0;
        for (uint8_t slot = kMinSlot; slot <= kMaxSlot; ++slot)
            if (slots_[slot].spawned) ++count;
        return count;
    }

private:
    struct SlotState {
        Pose pose{};
        uint64_t lastPoseMs = 0;
        bool hasPose = false;
        bool spawned = false;
        bool wasPresent = false;
    };

    static bool validPose(const Pose &pose) {
        if (pose.slot < kMinSlot || pose.slot > kMaxSlot) return false;
        if (!std::isfinite(pose.x) || !std::isfinite(pose.y) ||
            !std::isfinite(pose.z) || !std::isfinite(pose.facingTurns)) return false;
        if (pose.facingTurns < 0.0f || pose.facingTurns >= 1.0f) return false;
        if (pose.aimYaw > 0x0fff || pose.aimPitch > 0x0fff) return false;
        return true;
    }

    std::array<SlotState, kSlotCount> slots_{};
};

inline uint32_t rosterBit(uint8_t slot) {
    return slot >= kMinSlot && slot <= kMaxSlot
        ? (uint32_t{1} << (slot - 1)) : 0;
}

} // namespace jo::actorbridge
