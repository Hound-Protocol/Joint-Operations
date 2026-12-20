// SPDX-License-Identifier: GPL-3.0-or-later
#include "mgscoop/crowd_runtime.hpp"

namespace mgscoop::crowd {

void CrowdRuntime::StartHost(const link::SessionConfig& link, const link::SessionIo& io, const BuildIdentity& build,
                             std::uint64_t session_id, std::uint64_t now_ms) {
    std::lock_guard<std::mutex> lock(mutex_);
    guest_.reset();
    host_ = std::make_unique<CrowdHost>(build);
    for (auto& b : seen_) b = false;
    host_->Start(link, io, session_id, now_ms);
    role_ = Role::host;
    local_.reset();
    local_fresh_ = false;
}

void CrowdRuntime::StartGuest(const link::SessionConfig& link, const link::SessionIo& io, std::uint64_t session_id,
                              std::uint64_t now_ms, sync::PuppetConfig puppets) {
    std::lock_guard<std::mutex> lock(mutex_);
    host_.reset();
    guest_ = std::make_unique<CrowdGuest>(puppets);
    guest_->Start(link, io, session_id, now_ms);
    role_ = Role::guest;
    local_.reset();
    local_fresh_ = false;
}

void CrowdRuntime::Stop() {
    std::lock_guard<std::mutex> lock(mutex_);
    host_.reset();
    guest_.reset();
    role_ = Role::off;
    local_.reset();
}

void CrowdRuntime::OnDatagram(const std::uint8_t* data, std::size_t size, const link::Endpoint& from, std::uint64_t now_ms) {
    std::lock_guard<std::mutex> lock(mutex_);
    if (host_) host_->OnDatagram(data, size, from, now_ms);
    else if (guest_) guest_->OnDatagram(data, size, from, now_ms);
}

void CrowdRuntime::OnTimer(std::uint64_t now_ms) {
    std::lock_guard<std::mutex> lock(mutex_);
    const typed::PlayerState* local = local_ ? &*local_ : nullptr;
    if (host_) host_->Tick(now_ms, local);
    else if (guest_) guest_->Tick(now_ms, local);
}

void CrowdRuntime::PostLocal(const typed::PlayerState& state) {
    std::lock_guard<std::mutex> lock(mutex_);
    local_ = state;
    local_fresh_ = true;
}

bool CrowdRuntime::HostCloseLobby(std::uint32_t mission, std::uint64_t checkpoint) {
    std::lock_guard<std::mutex> lock(mutex_);
    if (!host_) return false;
    auto& s = host_->session();
    const PeerId host_peer = s.players()[0].peer;
    if (s.begin_load(host_peer, mission, checkpoint) != Result::ok) return false;
    const auto epoch = s.checkpoint().epoch;
    for (const auto& p : s.players())
        if (p.peer && s.mark_loaded(p.peer, epoch) != Result::ok) return false;
    return s.start_play(host_peer) == Result::ok;
}

std::size_t CrowdRuntime::Frame(std::uint64_t now_ms, float dt_s, const float (&local_pos)[3], const roster::Settings& settings,
                                sync::PuppetCommand* out) {
    std::lock_guard<std::mutex> lock(mutex_);
    if (host_) return host_->Frame(now_ms, dt_s, local_pos, settings, out);
    if (guest_) return guest_->Frame(now_ms, dt_s, local_pos, settings, out);
    return 0;
}

RuntimeStatus CrowdRuntime::status() const {
    std::lock_guard<std::mutex> lock(mutex_);
    RuntimeStatus st;
    st.role = role_;
    if (host_) {
        st.guests_connected = host_->hub().connected_count();
        st.connected = st.guests_connected > 0;
        st.players = static_cast<unsigned>(host_->players());
        unsigned hb = 0;
        for (auto inst : host_->plan().slot_of_instance) hb += inst != roster::kNoInstance ? 1u : 0u;
        st.bodies_realized = hb;
        st.states_in = host_->stats().states_in;
        st.rosters_out = host_->stats().rosters_out;
    } else if (guest_) {
        st.connected = guest_->connected();
        st.token = guest_->token();
        st.rosters_in = guest_->stats().rosters_in;
        st.states_out = guest_->stats().states_out;
        unsigned n = 0;
        for (auto inst : guest_->plan().slot_of_instance) n += inst != roster::kNoInstance ? 1u : 0u;
        st.bodies_realized = n;
    }
    return st;
}

Role CrowdRuntime::role() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return role_;
}

std::size_t CrowdRuntime::PollPeerChanges(PeerChange* out, std::size_t max) {
    std::lock_guard<std::mutex> lock(mutex_);
    std::size_t n = 0;
    if (!host_ || !out) return 0;
    const auto& hub = host_->hub();
    for (unsigned g = 0; g < link::LinkHub::kGuests && n < max; ++g) {
        const bool up = hub.used(g) && hub.state(g) == link::LinkState::connected;
        if (up && (!seen_[g] || !SameEndpoint(seen_peer_[g], hub.peer(g)))) {
            if (seen_[g] && n < max) out[n++] = PeerChange{seen_peer_[g], false};   // slot recycled to another endpoint
            if (n >= max) break;
            seen_[g] = true; seen_peer_[g] = hub.peer(g);
            out[n++] = PeerChange{seen_peer_[g], true};
        } else if (!up && seen_[g]) {
            seen_[g] = false;
            out[n++] = PeerChange{seen_peer_[g], false};
        }
    }
    return n;
}

}  // namespace mgscoop::crowd
