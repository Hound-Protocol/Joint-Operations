#pragma once
// SPDX-License-Identifier: GPL-3.0-or-later
//
// Crowd: the whole 16-player presence pipeline as two objects, pure and host-testable.
//   CrowdHost  = LinkHub (15 authenticated guest links) + Session (slot/generation admission)
//                + StateHub (latest state per slot) + roster broadcast.
//   CrowdGuest = one link::Session to the host + Puppeteer (+ body_roster plan).
// No sockets, threads, clock or engine access: the caller injects the datagram sink and
// time, feeds received datagrams, and applies the PuppetCommands to real bodies.
// Admission happens in the lobby (Session::join); late join is refused, as in Session.
#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>

#include "mgscoop/body_roster.hpp"
#include "mgscoop/link_hub.hpp"
#include "mgscoop/link_session.hpp"
#include "mgscoop/state_sync.hpp"

namespace mgscoop::crowd {

constexpr std::uint32_t kWireEpoch = 1;                 // crowd messages use a fixed wire epoch
constexpr std::uint64_t kSendIntervalMs = 50;           // 20 Hz state up and roster down

struct HostStats {
    std::uint64_t states_in = 0, states_rejected = 0, rosters_out = 0, assigns_out = 0, refused_late = 0;
};

class CrowdHost {
public:
    explicit CrowdHost(BuildIdentity build, std::uint64_t host_peer = 1, sync::PuppetConfig puppet = {});
    // link.role is forced to host. session_id is the wire session shared by all crowd messages.
    void Start(const link::SessionConfig& link, const link::SessionIo& io, std::uint64_t session_id, std::uint64_t now_ms);
    void OnDatagram(const std::uint8_t* data, std::size_t size, const link::Endpoint& from, std::uint64_t now_ms);
    // local = the host player's own state (slot 0); pass nullptr when not yet known.
    void Tick(std::uint64_t now_ms, const typed::PlayerState* local);
    // Host-only phase control (lobby -> play); admission closes at begin_load.
    // Per-frame body commands for the HOST player's own view (same machinery as CrowdGuest::Frame).
    std::size_t Frame(std::uint64_t now_ms, float dt_s, const float (&local_pos)[3], const roster::Settings& settings,
                      sync::PuppetCommand* out);
    const roster::Plan& plan() const noexcept { return plan_; }
    Session& session() noexcept { return session_; }
    const Session& session() const noexcept { return session_; }
    const link::LinkHub& hub() const noexcept { return hub_; }
    std::size_t players() const noexcept { return session_.player_count(); }
    const HostStats& stats() const noexcept { return stats_; }
    SlotToken host_token() const noexcept { return {0, session_.players()[0].generation}; }

private:
    struct Guest { std::uint64_t peer = 0; SlotToken token{}; bool joined = false; std::uint32_t last_seq = 0; bool have_seq = false;
                  bool confirmed = false; std::uint64_t last_assign_ms = 0; };
    void Drain(std::uint64_t now_ms);
    void Reap(std::uint64_t now_ms);
    void SendAssign(unsigned guest, std::uint64_t now_ms);

    Session session_;
    link::LinkHub hub_;
    sync::StateHub states_;
    sync::Puppeteer puppets_;
    roster::Plan plan_{};
    std::uint64_t session_id_ = 0;
    std::array<Guest, link::LinkHub::kGuests> guests_{};
    std::uint32_t event_seq_ = 0, roster_seq_ = 0;
    std::uint64_t last_roster_ms_ = 0;
    HostStats stats_{};
    BuildIdentity build_;
};

struct GuestStats { std::uint64_t rosters_in = 0, rosters_ignored = 0, states_out = 0; };

class CrowdGuest {
public:
    explicit CrowdGuest(sync::PuppetConfig puppet = {}) : puppets_(puppet) {}
    void Start(const link::SessionConfig& link, const link::SessionIo& io, std::uint64_t session_id, std::uint64_t now_ms);
    void OnDatagram(const std::uint8_t* data, std::size_t size, const link::Endpoint& from, std::uint64_t now_ms);
    // The authenticated body of one link DATA packet. OnDatagram calls this; tests call it directly.
    void OnBody(const std::uint8_t* body, std::size_t size, std::uint64_t now_ms);
    // local = this player's state to report (nullptr = nothing to say yet).
    void Tick(std::uint64_t now_ms, const typed::PlayerState* local);
    // Per-frame body commands. local_pos is this player's position (for nearest-first bodies).
    std::size_t Frame(std::uint64_t now_ms, float dt_s, const float (&local_pos)[3], const roster::Settings& settings,
                      sync::PuppetCommand* out);
    // Sends an arbitrary body over the authenticated link. For tests of hostile guests only.
    bool SendRawForTest(const std::uint8_t* body, std::size_t size, std::uint64_t now_ms) { return link_.SendData(body, size, now_ms); }
    bool connected() const noexcept { return link_.state() == link::LinkState::connected; }
    std::optional<SlotToken> token() const noexcept { return token_; }
    const roster::Plan& plan() const noexcept { return plan_; }
    const GuestStats& stats() const noexcept { return stats_; }
    const link::Session& link() const noexcept { return link_; }
    std::uint8_t local_slot() const noexcept { return token_ ? token_->slot : 0; }

private:
    link::Session link_;
    sync::Puppeteer puppets_;
    roster::Plan plan_{};
    std::optional<SlotToken> token_;
    std::uint64_t session_id_ = 0, last_send_ms_ = 0;
    std::uint32_t state_seq_ = 0, last_roster_seq_ = 0;
    bool have_roster_seq_ = false;
    GuestStats stats_{};
};

}  // namespace mgscoop::crowd
