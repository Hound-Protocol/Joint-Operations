// SPDX-License-Identifier: GPL-3.0-or-later
#include "mgscoop/puppet_apply.hpp"

#include <cmath>

#include "mgscoop/partner_receipt.hpp"

namespace mgscoop::puppet {

namespace {
constexpr float kTwoPi = 6.28318530717958647692f;
}

const char* Apply(const partner_player::Addresses& addresses, const sync::PuppetCommand& command, bool terminating) noexcept {
    alignas(16) float pos[4] = {command.position[0], command.position[1], command.position[2], 0.0f};
    switch (command.op) {
    case sync::PuppetOp::show:
    case sync::PuppetOp::move: {
        if (command.op == sync::PuppetOp::move && !command.snap)
            return partner_player::ApplyPosition(addresses, command.instance, terminating, pos);
        alignas(16) float quat[4]{};
        partner::YawToQuat(static_cast<float>(command.yaw_turns) / 65536.0f * kTwoPi, quat);
        return partner_player::ApplyTransform(addresses, command.instance, terminating, pos, quat, PartnerReset::none);
    }
    case sync::PuppetOp::hide:
        return "hide_unsupported";
    case sync::PuppetOp::none:
        break;
    }
    return nullptr;
}

bool ReadLocal(const partner_player::Addresses& addresses, const partner_player::State& state, typed::PlayerState& out) noexcept {
    alignas(16) float pos[4]{}, quat[4]{};
    if (!partner_player::ReadBody(addresses, state, 0, pos, quat)) return false;
    float yaw = partner::QuatToYaw(quat);
    yaw -= std::floor(yaw / kTwoPi) * kTwoPi;                       // 0..2pi
    out = {};
    out.position = {pos[0], pos[1], pos[2]};
    out.yaw_turns = static_cast<std::uint16_t>(static_cast<long>(yaw / kTwoPi * 65536.0f + 0.5f) & 0xffff);
    out.stance = typed::stance_unknown;
    out.flags = 0;
    return true;
}

}  // namespace mgscoop::puppet
