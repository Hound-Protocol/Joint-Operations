// SPDX-License-Identifier: GPL-3.0-or-later
#include "mgscoop/link_hub.hpp"

#include <algorithm>
#include "mgscoop/link_protocol.hpp"

namespace mgscoop::link {

LinkHub::LinkHub() : slots_(new Slot[kGuests]) {}

void LinkHub::Start(const SessionConfig& base, const SessionIo& io, std::uint64_t now_ms) noexcept {
    base_ = base;
    base_.role = Role::host;
    io_ = io;
    for (unsigned i = 0; i < kGuests; ++i) slots_[i] = Slot{};
    alloc_milli_ = kAllocBurst * 1000;
    alloc_last_ms_ = now_ms;
    dropped_unknown_ = dropped_full_ = dropped_rate_ = 0;
}

int LinkHub::Find(const Endpoint& from) const noexcept {
    for (unsigned i = 0; i < kGuests; ++i)
        if (slots_[i].used && SameEndpoint(slots_[i].peer, from)) return static_cast<int>(i);
    return -1;
}

bool LinkHub::AllocAllowed(std::uint64_t now_ms) noexcept {
    if (now_ms > alloc_last_ms_) {
        const std::uint64_t add = (now_ms - alloc_last_ms_) * kAllocPerSec;   // milli-tokens
        alloc_milli_ = static_cast<std::uint32_t>(std::min<std::uint64_t>(kAllocBurst * 1000ull, alloc_milli_ + add));
        alloc_last_ms_ = now_ms;
    }
    if (alloc_milli_ < 1000) return false;
    alloc_milli_ -= 1000;
    return true;
}

void LinkHub::Begin(unsigned guest, const Endpoint& from, std::uint64_t now_ms) noexcept {
    auto& slot = slots_[guest];
    slot = Slot{};
    slot.used = true;
    slot.peer = from;
    slot.assigned_ms = now_ms;
    SessionConfig config = base_;
    config.role = Role::host;
    config.peer = from;
    config.exact_filter = true;
    slot.session.Start(config, io_, now_ms);
}

int LinkHub::Allocate(const Endpoint& from, std::uint64_t now_ms) noexcept {
    int free_slot = -1, recycle = -1;
    for (unsigned i = 0; i < kGuests; ++i) {
        const auto& s = slots_[i];
        if (!s.used) { free_slot = static_cast<int>(i); break; }
        const auto st = s.session.state();
        const bool dead = st == LinkState::lost || st == LinkState::rejected;
        if (dead && (recycle < 0 || s.assigned_ms < slots_[recycle].assigned_ms)) recycle = static_cast<int>(i);
    }
    const int pick = free_slot >= 0 ? free_slot : recycle;
    if (pick < 0) { ++dropped_full_; return -1; }
    if (!AllocAllowed(now_ms)) { ++dropped_rate_; return -1; }
    Begin(static_cast<unsigned>(pick), from, now_ms);
    return pick;
}

Delivery LinkHub::OnDatagram(const std::uint8_t* data, std::size_t size, const Endpoint& from, std::uint64_t now_ms,
                             int& guest) noexcept {
    guest = Find(from);
    if (guest < 0) {
        Header h{};
        if (DecodeHeader(data, size, h) != DecodeResult::ok || h.type != PacketType::hello) { ++dropped_unknown_; return {}; }
        guest = Allocate(from, now_ms);
        if (guest < 0) return {};
    }
    auto& slot = slots_[guest];
    auto delivery = slot.session.OnDatagram(data, size, from, now_ms);
    if (slot.session.state() == LinkState::connected) { slot.was_connected = true; slot.last_connected_ms = now_ms; }
    return delivery;
}

void LinkHub::OnTimer(std::uint64_t now_ms) noexcept {
    for (unsigned i = 0; i < kGuests; ++i) {
        auto& s = slots_[i];
        if (!s.used) continue;
        s.session.OnTimer(now_ms);
        const auto st = s.session.state();
        if (st == LinkState::connected) { s.was_connected = true; s.last_connected_ms = now_ms; continue; }
        if (!s.was_connected && now_ms - s.assigned_ms > kHandshakeWindowMs) { Release(i); continue; }
        if (s.was_connected && now_ms - s.last_connected_ms > kRejoinHoldMs) Release(i);
    }
}

bool LinkHub::SendData(unsigned guest, const std::uint8_t* body, std::size_t size, std::uint64_t now_ms) noexcept {
    if (guest >= kGuests || !slots_[guest].used) return false;
    return slots_[guest].session.SendData(body, size, now_ms);
}

unsigned LinkHub::SendDataAll(const std::uint8_t* body, std::size_t size, std::uint64_t now_ms) noexcept {
    unsigned sent = 0;
    for (unsigned i = 0; i < kGuests; ++i)
        if (slots_[i].used && slots_[i].session.CanSendData() && slots_[i].session.SendData(body, size, now_ms)) ++sent;
    return sent;
}

void LinkHub::Release(unsigned guest) noexcept { if (guest < kGuests) slots_[guest] = Slot{}; }

LinkState LinkHub::state(unsigned guest) const noexcept {
    return guest < kGuests && slots_[guest].used ? slots_[guest].session.state() : LinkState::off;
}
Endpoint LinkHub::peer(unsigned guest) const noexcept { return guest < kGuests ? slots_[guest].peer : Endpoint{}; }
unsigned LinkHub::connected_count() const noexcept {
    unsigned n = 0; for (unsigned i = 0; i < kGuests; ++i) if (slots_[i].used && slots_[i].session.state() == LinkState::connected) ++n; return n;
}
unsigned LinkHub::used_count() const noexcept { unsigned n = 0; for (unsigned i = 0; i < kGuests; ++i) n += slots_[i].used ? 1u : 0u; return n; }
bool LinkHub::PopEvent(unsigned guest, Event& out) noexcept {
    return guest < kGuests && slots_[guest].used && slots_[guest].session.PopEvent(out);
}

}  // namespace mgscoop::link
