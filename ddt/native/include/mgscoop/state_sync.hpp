#pragma once
// SPDX-License-Identifier: GPL-3.0-or-later
//
// Player state sync for up to 16 players (pure logic, no engine access, no sockets).
//
//  Guest  --player_state (own pos/yaw/stance/flags)-->  Host
//  Host   --player_state_roster (all active slots)-->   every guest
//  Guest  : Puppeteer turns the roster + body_roster plan into per-instance commands
//           (show / move / hide) that a thin engine driver applies to the realized bodies.
//
// The host is the hub: it never invents state, it only relays what each slot reported
// (stale entries are flagged, never extrapolated). Smoothing and hiding are local choices.
#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>

#include "mgscoop/body_roster.hpp"
#include "mgscoop/session.hpp"
#include "mgscoop/typed_payload.hpp"

namespace mgscoop::sync {

// ---------------------------------------------------------------- host side
class StateHub {
public:
    // Record a slot's state (already authenticated by typed::state_from_routed, or the
    // host's own state). Rejects an unknown or reused slot generation.
    bool accept(const Session& session, const typed::PlayerState& state, std::uint64_t now_ms);
    // Roster of every occupied session slot. A slot that never reported, or whose last
    // report is older than stale_ms, is sent with the stale flag (position kept, or 0).
    std::optional<typed::StateRoster> build(const Session& session, std::uint64_t now_ms,
                                            std::uint64_t stale_ms = 1500) const;
    void forget(std::uint8_t slot);   // slot left or was recycled
    void clear();

private:
    struct Entry { typed::PlayerState state{}; std::uint64_t at_ms = 0; bool have = false; };
    std::array<Entry, max_players> entries_{};
};

// -------------------------------------------------------------- guest side
struct PuppetConfig {
    float snap_distance_m = 6.0f;     // farther than this: jump instead of glide
    float follow_rate = 14.0f;        // exponential follow, 1/s
    std::uint64_t hide_after_ms = 4000;  // no fresh roster entry for this long: hide the body
};

enum class PuppetOp : std::uint8_t { none = 0, show = 1, move = 2, hide = 3 };

struct PuppetCommand {
    PuppetOp op = PuppetOp::none;
    std::uint8_t instance = 0;      // engine instance index 1..cap-1
    std::uint8_t slot = 0;          // session slot it represents
    float position[3]{};
    std::uint16_t yaw_turns = 0;
    std::uint8_t stance = typed::stance_unknown;
    std::uint8_t flags = 0;
    bool snap = false;              // teleport, do not blend
};

class Puppeteer {
public:
    explicit Puppeteer(PuppetConfig config = {}) noexcept : config_(config) {}
    // A new roster arrived (already validated by typed::state_roster_from_routed).
    void on_roster(const typed::StateRoster& roster, std::uint64_t now_ms);
    // Distances/presence for body_roster::Update. loaded is passed through.
    std::array<roster::Member, roster::kSlots> members(std::uint8_t local_slot, const float (&local_pos)[3],
                                                       bool loaded = true) const noexcept;
    // Produce commands for this frame. out must hold roster::kSlots entries; returns the count.
    std::size_t step(const roster::Plan& plan, std::uint8_t local_slot, std::uint64_t now_ms, float dt_s,
                     PuppetCommand* out);
    void reset();

private:
    struct Target {
        typed::PlayerState state{};
        std::uint64_t at_ms = 0;
        bool have = false;
    };
    struct Body {
        std::uint8_t slot = roster::kNoInstance;   // slot currently shown on this instance
        bool visible = false;
        float pos[3]{};
        float yaw = 0.0f;   // turns, 0..1
    };
    PuppetConfig config_;
    std::array<Target, max_players> targets_{};
    std::array<Body, max_players> bodies_{};    // index = instance
};

}  // namespace mgscoop::sync
