// SPDX-License-Identifier: GPL-3.0-or-later
#include "mgscoop/state_sync.hpp"

#include <cmath>

namespace mgscoop::sync {

// ---------------------------------------------------------------- host side
bool StateHub::accept(const Session& session, const typed::PlayerState& state, std::uint64_t now_ms) {
    if (state.token.slot >= max_players || state.token.generation == 0) return false;
    const auto& player = session.players()[state.token.slot];
    if (!player.peer || player.generation != state.token.generation) return false;
    if (state.flags & typed::state_stale) return false;   // only the host may mark staleness
    auto& entry = entries_[state.token.slot];
    if (entry.have && entry.state.token.generation != state.token.generation) entry = {};
    entry.state = state;
    entry.at_ms = now_ms;
    entry.have = true;
    return true;
}

std::optional<typed::StateRoster> StateHub::build(const Session& session, std::uint64_t now_ms,
                                                  std::uint64_t stale_ms) const {
    typed::StateRoster roster;
    for (std::size_t slot = 0; slot < max_players; ++slot) {
        const auto& player = session.players()[slot];
        if (!player.peer) continue;
        auto& out = roster.players[roster.count++];
        const auto& entry = entries_[slot];
        if (entry.have && entry.state.token.generation == player.generation) {
            out = entry.state;
            if (now_ms >= entry.at_ms && now_ms - entry.at_ms > stale_ms) out.flags |= typed::state_stale;
        } else {
            out = {};
            out.flags = typed::state_stale;
        }
        out.token = {static_cast<std::uint8_t>(slot), player.generation};
    }
    if (roster.count == 0) return std::nullopt;
    return roster;
}

void StateHub::forget(std::uint8_t slot) { if (slot < max_players) entries_[slot] = {}; }
void StateHub::clear() { entries_ = {}; }

// -------------------------------------------------------------- guest side
void Puppeteer::on_roster(const typed::StateRoster& roster, std::uint64_t now_ms) {
    std::array<bool, max_players> seen{};
    for (std::size_t i = 0; i < roster.count; ++i) {
        const auto& state = roster.players[i];
        if (state.token.slot >= max_players) continue;
        seen[state.token.slot] = true;
        auto& target = targets_[state.token.slot];
        if (target.have && target.state.token.generation != state.token.generation) target = {};
        if (state.flags & typed::state_stale) {
            // Stale: keep the last fresh position, do not refresh the clock.
            if (!target.have) { target.state = state; target.at_ms = 0; }
            else target.state.flags = static_cast<std::uint8_t>(target.state.flags | typed::state_stale);
            target.state.token = state.token;
            continue;
        }
        target.state = state;
        target.at_ms = now_ms;
        target.have = true;
    }
    for (std::size_t s = 0; s < max_players; ++s) if (!seen[s]) targets_[s] = {};   // slot left
}

std::array<roster::Member, roster::kSlots> Puppeteer::members(std::uint8_t local_slot, const float (&local_pos)[3],
                                                              bool loaded) const noexcept {
    std::array<roster::Member, roster::kSlots> out{};
    for (std::size_t s = 0; s < roster::kSlots; ++s) {
        const auto& t = targets_[s];
        auto& m = out[s];
        m.present = t.state.token.generation != 0 && (t.have || t.state.flags & typed::state_stale);
        m.connected = t.have && !(t.state.flags & typed::state_stale);
        m.loaded = loaded;
        m.distance_m = -1.0f;
        if (s != local_slot && t.have) {
            const float dx = t.state.position[0] - local_pos[0];
            const float dy = t.state.position[1] - local_pos[1];
            const float dz = t.state.position[2] - local_pos[2];
            m.distance_m = std::sqrt(dx * dx + dy * dy + dz * dz);
        }
    }
    return out;
}

namespace {
float turns_of(std::uint16_t yaw) { return static_cast<float>(yaw) / 65536.0f; }
std::uint16_t yaw_of(float turns) {
    turns -= std::floor(turns);
    auto v = static_cast<long>(turns * 65536.0f + 0.5f) & 0xffff;
    return static_cast<std::uint16_t>(v);
}
}  // namespace

std::size_t Puppeteer::step(const roster::Plan& plan, std::uint8_t local_slot, std::uint64_t now_ms, float dt_s,
                            PuppetCommand* out) {
    std::size_t n = 0;
    const float alpha = 1.0f - std::exp(-config_.follow_rate * (dt_s > 0.0f ? dt_s : 0.0f));
    for (std::size_t inst = 1; inst < roster::kSlots; ++inst) {
        auto& body = bodies_[inst];
        const std::uint8_t slot = plan.slot_of_instance[inst];
        const bool assigned = slot != roster::kNoInstance && slot != local_slot && slot < max_players;
        const Target* target = assigned ? &targets_[slot] : nullptr;
        const bool fresh = target && target->have && target->at_ms != 0 &&
                           (now_ms < target->at_ms || now_ms - target->at_ms <= config_.hide_after_ms);
        auto emit = [&](PuppetOp op, bool snap) {
            auto& c = out[n++];
            c = {};
            c.op = op; c.instance = static_cast<std::uint8_t>(inst);
            c.slot = body.slot == roster::kNoInstance ? 0 : body.slot;
            for (int a = 0; a < 3; ++a) c.position[a] = body.pos[a];
            c.yaw_turns = yaw_of(body.yaw);
            if (target) { c.stance = target->state.stance; c.flags = target->state.flags; }
            c.snap = snap;
        };
        if (!fresh) {
            if (body.visible) { body.visible = false; emit(PuppetOp::hide, false); }
            body.slot = assigned ? slot : roster::kNoInstance;
            continue;
        }
        const auto& st = target->state;
        const bool new_body = !body.visible || body.slot != slot;
        body.slot = slot;
        if (new_body) {
            for (int a = 0; a < 3; ++a) body.pos[a] = st.position[a];
            body.yaw = turns_of(st.yaw_turns);
            body.visible = true;
            emit(PuppetOp::show, true);
            continue;
        }
        const float dx = st.position[0] - body.pos[0], dy = st.position[1] - body.pos[1], dz = st.position[2] - body.pos[2];
        const float dist = std::sqrt(dx * dx + dy * dy + dz * dz);
        bool snap = dist > config_.snap_distance_m;
        const float a = snap ? 1.0f : alpha;
        body.pos[0] += dx * a; body.pos[1] += dy * a; body.pos[2] += dz * a;
        float dyaw = turns_of(st.yaw_turns) - body.yaw;
        dyaw -= std::floor(dyaw + 0.5f);                  // shortest arc, -0.5..0.5
        body.yaw += dyaw * a;
        body.yaw -= std::floor(body.yaw);
        emit(PuppetOp::move, snap);
    }
    return n;
}

void Puppeteer::reset() { targets_ = {}; bodies_ = {}; }

}  // namespace mgscoop::sync
