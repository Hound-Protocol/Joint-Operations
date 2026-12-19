#pragma once
// SPDX-License-Identifier: GPL-3.0-or-later
//
// Thin Windows adapter: applies a sync::PuppetCommand to a realized engine body through the
// existing guarded writers (partner_player), and reads the local player's own state for the
// outgoing report. No policy lives here (see state_sync / crowd). UNRUN: compile-checked only.
// Units follow the driver: positions in meters, yaw in radians (partner::YawToQuat).
#include <cstdint>

#include "mgscoop/partner_player.hpp"
#include "mgscoop/state_sync.hpp"

namespace mgscoop::puppet {

// show / snap -> full transform write; move -> position nudge; hide -> not supported here
// (returns "hide_unsupported": the caller decides how to park an unused instance).
const char* Apply(const partner_player::Addresses& addresses, const sync::PuppetCommand& command, bool terminating) noexcept;

// Reads instance 0 (the local player) into a state ready for CrowdGuest::Tick / CrowdHost::Tick.
// Stance and flags are left unknown/zero until the animation readers are wired.
bool ReadLocal(const partner_player::Addresses& addresses, const partner_player::State& state, typed::PlayerState& out) noexcept;

}  // namespace mgscoop::puppet
