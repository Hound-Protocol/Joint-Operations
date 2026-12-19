// SPDX-License-Identifier: GPL-3.0-or-later
#include "mgscoop/crowd.hpp"

#include <utility>

namespace mgscoop::crowd {

namespace {
std::uint64_t PeerOf(const link::Endpoint& e) noexcept { return lab::PackEndpoint(e) + 1; }   // never 0
}

// ------------------------------------------------------------------- host
CrowdHost::CrowdHost(BuildIdentity build, std::uint64_t host_peer, sync::PuppetConfig puppet)
    : session_(host_peer, build), puppets_(puppet), build_(std::move(build)) {}

void CrowdHost::Start(const link::SessionConfig& link, const link::SessionIo& io, std::uint64_t session_id, std::uint64_t now_ms) {
    link::SessionConfig cfg = link;
    cfg.role = link::Role::host;
    hub_.Start(cfg, io, now_ms);
    session_id_ = session_id;
    guests_ = {};
    states_.clear();
    puppets_.reset();
    plan_ = roster::Plan{};
    last_roster_ms_ = now_ms;
}

void CrowdHost::SendAssign(unsigned guest, std::uint64_t now_ms) {
    auto packet = typed::encode_assign(session_id_, kWireEpoch, ++event_seq_, guests_[guest].token);
    if (!packet) return;
    const auto bytes = wire::encode(*packet);
    guests_[guest].last_assign_ms = now_ms;
    if (hub_.SendData(guest, bytes.data(), bytes.size(), now_ms)) ++stats_.assigns_out;
}

void CrowdHost::Drain(std::uint64_t now_ms) {
    for (unsigned g = 0; g < link::LinkHub::kGuests; ++g) {
        link::Event e{};
        while (hub_.PopEvent(g, e)) {
            if (e.kind != link::EventKind::connected && e.kind != link::EventKind::reconnected && e.kind != link::EventKind::rebound) continue;
            auto& guest = guests_[g];
            const std::uint64_t peer = PeerOf(hub_.peer(g));
            if (guest.joined && guest.peer != peer) {         // the hub recycled this slot for a different endpoint
                session_.leave(guest.peer);
                states_.forget(guest.token.slot);
                guest = {};
            }
            if (!guest.joined) {
                const auto admission = session_.join(peer, build_);
                if (admission.result != Result::ok && admission.result != Result::duplicate) {
                    ++stats_.refused_late;
                    hub_.Release(g);                     // lobby closed or full: no body for this guest
                    break;
                }
                guest = {};
                guest.peer = peer; guest.token = *admission.token; guest.joined = true;
            }
            SendAssign(g, now_ms);
        }
    }
}

void CrowdHost::Reap(std::uint64_t) {
    for (unsigned g = 0; g < link::LinkHub::kGuests; ++g) {
        auto& guest = guests_[g];
        if (guest.joined && (!hub_.used(g) || PeerOf(hub_.peer(g)) != guest.peer)) {              // slot reclaimed by the hub: the player is gone
            session_.leave(guest.peer);
            states_.forget(guest.token.slot);
            guest = {};
        }
    }
}

void CrowdHost::OnDatagram(const std::uint8_t* data, std::size_t size, const link::Endpoint& from, std::uint64_t now_ms) {
    int g = -1;
    const auto delivery = hub_.OnDatagram(data, size, from, now_ms, g);
    Drain(now_ms);
    if (g < 0 || !delivery.data || delivery.size == 0) return;
    auto& guest = guests_[static_cast<unsigned>(g)];
    if (!guest.joined) return;
    const auto packet = wire::decode(delivery.body, delivery.size);
    if (!packet || packet->session != session_id_ || packet->epoch != kWireEpoch) { ++stats_.states_rejected; return; }
    auto state = typed::decode_state(*packet);
    // The link authenticated the sender; the claimed token must equal the one this host assigned.
    if (!state || state->token.slot != guest.token.slot || state->token.generation != guest.token.generation ||
        (guest.have_seq && static_cast<std::int32_t>(packet->sequence - guest.last_seq) <= 0)) {
        ++stats_.states_rejected;
        return;
    }
    guest.last_seq = packet->sequence; guest.have_seq = true; guest.confirmed = true;   // the guest knows its token
    if (states_.accept(session_, *state, now_ms)) ++stats_.states_in; else ++stats_.states_rejected;
}

void CrowdHost::Tick(std::uint64_t now_ms, const typed::PlayerState* local) {
    hub_.OnTimer(now_ms);
    Drain(now_ms);
    Reap(now_ms);
    // DATA is unreliable: repeat the assignment until the guest proves it has it (its first state report).
    for (unsigned g = 0; g < link::LinkHub::kGuests; ++g) {
        const auto& guest = guests_[g];
        if (guest.joined && !guest.confirmed && hub_.state(g) == link::LinkState::connected && now_ms - guest.last_assign_ms >= 500)
            SendAssign(g, now_ms);
    }
    if (local) {
        auto s = *local;
        s.token = host_token();
        s.flags = static_cast<std::uint8_t>(s.flags & ~typed::state_stale);
        states_.accept(session_, s, now_ms);
    }
    if (now_ms - last_roster_ms_ < kSendIntervalMs) return;
    last_roster_ms_ = now_ms;
    const auto roster = states_.build(session_, now_ms);
    if (!roster) return;
    puppets_.on_roster(*roster, now_ms);                 // the host sees the same roster it sends
    const auto packet = typed::encode_state_roster(session_id_, kWireEpoch, ++roster_seq_, *roster);
    if (!packet) return;
    const auto bytes = wire::encode(*packet);
    if (hub_.SendDataAll(bytes.data(), bytes.size(), now_ms) > 0) ++stats_.rosters_out;
}

std::size_t CrowdHost::Frame(std::uint64_t now_ms, float dt_s, const float (&local_pos)[3], const roster::Settings& settings,
                             sync::PuppetCommand* out) {
    plan_ = roster::Update(plan_, puppets_.members(0, local_pos), 0, roster::Clamp(settings));
    return puppets_.step(plan_, 0, now_ms, dt_s, out);
}

// ------------------------------------------------------------------ guest
void CrowdGuest::Start(const link::SessionConfig& link, const link::SessionIo& io, std::uint64_t session_id, std::uint64_t now_ms) {
    link::SessionConfig cfg = link;
    cfg.role = link::Role::guest;
    link_.Start(cfg, io, now_ms);
    session_id_ = session_id;
    token_.reset();
    puppets_.reset();
    plan_ = roster::Plan{};
    state_seq_ = 0; last_roster_seq_ = 0; have_roster_seq_ = false; last_send_ms_ = now_ms;
}

void CrowdGuest::OnDatagram(const std::uint8_t* data, std::size_t size, const link::Endpoint& from, std::uint64_t now_ms) {
    const auto delivery = link_.OnDatagram(data, size, from, now_ms);
    if (!delivery.data || delivery.size == 0) return;
    OnBody(delivery.body, delivery.size, now_ms);
}

void CrowdGuest::OnBody(const std::uint8_t* body, std::size_t size, std::uint64_t now_ms) {
    const auto packet = wire::decode(body, size);
    if (!packet || packet->session != session_id_ || packet->epoch != kWireEpoch) { ++stats_.rosters_ignored; return; }
    if (packet->kind == wire::Kind::event) {
        if (const auto token = typed::decode_assign(*packet)) token_ = *token;      // the host is authoritative
        return;
    }
    const auto roster = typed::decode_state_roster(*packet);
    if (!roster || !token_) { ++stats_.rosters_ignored; return; }
    if (have_roster_seq_ && static_cast<std::int32_t>(packet->sequence - last_roster_seq_) <= 0) { ++stats_.rosters_ignored; return; }
    bool self_listed = false;
    for (std::size_t i = 0; i < roster->count; ++i)
        if (roster->players[i].token.slot == token_->slot && roster->players[i].token.generation == token_->generation) self_listed = true;
    if (!self_listed) { ++stats_.rosters_ignored; return; }
    last_roster_seq_ = packet->sequence; have_roster_seq_ = true;
    puppets_.on_roster(*roster, now_ms);
    ++stats_.rosters_in;
}

void CrowdGuest::Tick(std::uint64_t now_ms, const typed::PlayerState* local) {
    link_.OnTimer(now_ms);
    if (!local || !token_ || !connected() || now_ms - last_send_ms_ < kSendIntervalMs) return;
    last_send_ms_ = now_ms;
    auto s = *local;
    s.token = *token_;
    s.flags = static_cast<std::uint8_t>(s.flags & ~typed::state_stale);
    const auto packet = typed::encode_state(session_id_, kWireEpoch, ++state_seq_, s);
    if (!packet) return;
    const auto bytes = wire::encode(*packet);
    if (link_.SendData(bytes.data(), bytes.size(), now_ms)) ++stats_.states_out;
}

std::size_t CrowdGuest::Frame(std::uint64_t now_ms, float dt_s, const float (&local_pos)[3], const roster::Settings& settings,
                              sync::PuppetCommand* out) {
    if (!token_) return 0;
    const auto me = token_->slot;
    plan_ = roster::Update(plan_, puppets_.members(me, local_pos), me, roster::Clamp(settings));
    return puppets_.step(plan_, me, now_ms, dt_s, out);
}

}  // namespace mgscoop::crowd
