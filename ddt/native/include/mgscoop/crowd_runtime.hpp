#pragma once
// SPDX-License-Identifier: GPL-3.0-or-later
//
// Thread-safe facade over CrowdHost / CrowdGuest for the live runtime. Two threads touch it:
//   transport thread : OnDatagram(), OnTimer()        (datagrams in, timers, sends via the injected sink)
//   game thread      : PostLocal(), Frame(), HostCloseLobby(), status()
// One mutex guards everything; no call blocks on I/O (the sink must not block either).
// Portable (std::mutex), so it is host-tested. It knows nothing about Steam or the engine:
// the caller supplies the datagram sink and applies the returned PuppetCommands.
#include <cstddef>
#include <cstdint>
#include <memory>
#include <mutex>
#include <optional>

#include "mgscoop/crowd.hpp"

namespace mgscoop::crowd {

enum class Role : std::uint8_t { off, host, guest };

struct RuntimeStatus {
    Role role = Role::off;
    bool connected = false;          // guest: link up; host: at least one guest connected
    unsigned guests_connected = 0;   // host only
    unsigned players = 0;            // host: seated players (incl. host); guest: 0 until the first roster
    std::optional<SlotToken> token;  // guest: assigned seat
    unsigned bodies_realized = 0;    // guest: bodies in the current plan
    std::uint64_t rosters_in = 0, states_out = 0, states_in = 0, rosters_out = 0;
};

class CrowdRuntime {
public:
    CrowdRuntime() = default;
    void StartHost(const link::SessionConfig& link, const link::SessionIo& io, const BuildIdentity& build,
                   std::uint64_t session_id, std::uint64_t now_ms);
    void StartGuest(const link::SessionConfig& link, const link::SessionIo& io, std::uint64_t session_id, std::uint64_t now_ms,
                    sync::PuppetConfig puppets = {});
    void Stop();

    // ---- transport thread
    void OnDatagram(const std::uint8_t* data, std::size_t size, const link::Endpoint& from, std::uint64_t now_ms);
    void OnTimer(std::uint64_t now_ms);          // runs the link timers and sends the 20 Hz state/roster

    // ---- game thread
    void PostLocal(const typed::PlayerState& state);   // latest state of the local player (token is filled in)
    // Closes the lobby (no more joins) and starts play for everyone seated. Host only.
    bool HostCloseLobby(std::uint32_t mission, std::uint64_t checkpoint);
    std::size_t Frame(std::uint64_t now_ms, float dt_s, const float (&local_pos)[3], const roster::Settings& settings,
                      sync::PuppetCommand* out);   // out holds roster::kSlots entries
    RuntimeStatus status() const;
    Role role() const;

    // Host: the guests that connected or left since the last call (transport thread). Used to keep the
    // Steam accept policy's peer set in step with the hub. Returns the number of changes written.
    struct PeerChange { link::Endpoint peer; bool joined; };
    std::size_t PollPeerChanges(PeerChange* out, std::size_t max);

private:
    mutable std::mutex mutex_;
    Role role_ = Role::off;
    std::unique_ptr<CrowdHost> host_;
    std::unique_ptr<CrowdGuest> guest_;
    std::optional<typed::PlayerState> local_;
    bool local_fresh_ = false;
    bool seen_[link::LinkHub::kGuests]{};
    link::Endpoint seen_peer_[link::LinkHub::kGuests]{};
};

}  // namespace mgscoop::crowd
