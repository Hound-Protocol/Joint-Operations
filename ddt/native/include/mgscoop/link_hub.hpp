#pragma once
// SPDX-License-Identifier: GPL-3.0-or-later
//
// Host-side hub for the two-PC link: up to 15 guests, one authenticated link::Session each.
// The guest side is unchanged (one link::Session to the host). The hub only routes datagrams
// by source endpoint and hands out / reclaims slots; every byte is still authenticated and
// replay-checked by the per-guest Session. Pure: injected clock and I/O, no threads, no sockets.
//
// Slot policy
//   * A datagram from a known endpoint goes to its slot.
//   * A datagram from an unknown endpoint is considered only if it decodes as a HELLO and a
//     slot is free (or the oldest lost/rejected slot can be recycled). It then starts a fresh
//     host Session bound to that exact endpoint. The Session's own HMAC handshake decides
//     whether it ever connects.
//   * A slot that has not reached "connected" within kHandshakeWindowMs is freed.
//   * A lost slot is kept for kRejoinHoldMs so the same endpoint reconnects into the same slot.
//   * New-endpoint allocations are rate limited (kAllocPerSec, burst kAllocBurst).
#include <cstddef>
#include <cstdint>
#include <memory>

#include "mgscoop/link_session.hpp"

namespace mgscoop::link {

class LinkHub {
public:
    static constexpr unsigned kGuests = 15;
    static constexpr std::uint64_t kHandshakeWindowMs = 15000;
    static constexpr std::uint64_t kRejoinHoldMs = 60000;
    static constexpr std::uint32_t kAllocPerSec = 8, kAllocBurst = 16;

    LinkHub();
    // base.role must be host; base.peer and base.exact_filter are overridden per slot.
    void Start(const SessionConfig& base, const SessionIo& io, std::uint64_t now_ms) noexcept;
    // guest = slot index 0..kGuests-1, or -1 when the datagram was dropped by the hub.
    Delivery OnDatagram(const std::uint8_t* data, std::size_t size, const Endpoint& from, std::uint64_t now_ms,
                        int& guest) noexcept;
    void OnTimer(std::uint64_t now_ms) noexcept;
    bool SendData(unsigned guest, const std::uint8_t* body, std::size_t size, std::uint64_t now_ms) noexcept;
    // Sends to every connected guest; returns how many accepted the packet.
    unsigned SendDataAll(const std::uint8_t* body, std::size_t size, std::uint64_t now_ms) noexcept;
    void Release(unsigned guest) noexcept;

    bool used(unsigned guest) const noexcept { return guest < kGuests && slots_[guest].used; }
    LinkState state(unsigned guest) const noexcept;
    Endpoint peer(unsigned guest) const noexcept;
    unsigned connected_count() const noexcept;
    unsigned used_count() const noexcept;
    bool PopEvent(unsigned guest, Event& out) noexcept;
    std::uint64_t dropped_unknown() const noexcept { return dropped_unknown_; }
    std::uint64_t dropped_full() const noexcept { return dropped_full_; }
    std::uint64_t dropped_rate() const noexcept { return dropped_rate_; }

private:
    struct Slot {
        Session session;
        Endpoint peer{};
        bool used = false;
        std::uint64_t assigned_ms = 0, last_connected_ms = 0;
        bool was_connected = false;
    };
    int Find(const Endpoint& from) const noexcept;
    int Allocate(const Endpoint& from, std::uint64_t now_ms) noexcept;
    bool AllocAllowed(std::uint64_t now_ms) noexcept;
    void Begin(unsigned guest, const Endpoint& from, std::uint64_t now_ms) noexcept;

    SessionConfig base_{};
    SessionIo io_{};
    std::unique_ptr<Slot[]> slots_;
    std::uint32_t alloc_milli_ = kAllocBurst * 1000;
    std::uint64_t alloc_last_ms_ = 0;
    std::uint64_t dropped_unknown_ = 0, dropped_full_ = 0, dropped_rate_ = 0;
};

}  // namespace mgscoop::link
