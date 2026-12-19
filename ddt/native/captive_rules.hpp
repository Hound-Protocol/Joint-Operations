// SPDX-License-Identifier: GPL-3.0-only WITH LicenseRef-JO-Steamworks-MGSV-exception
// Copyright (C) 2026 Hound Protocol and contributors
#pragma once
// Animals and prisoners (issue #409, docs/captive-sync-design.md): the forward-only state ledger.
// Pure rules: no Win32, no game, no allocation. Nothing in the game binds to it yet (stage 2 needs a live game).
// The host Raise()s a captive's state and sends CAPTIVE_STATE (world op 0x5F); the guest Apply()s it.
// Like the soldiers' life ledger, a terminal state never changes to another one (no revive, no re-kill). The states
// only move forward on their own (present to one terminal state), so the version orders replays and nothing more.
#include <cstdint>

namespace mgscoop::captive {
inline constexpr std::uint8_t kPrisoner = 1, kAnimal = 2;
inline constexpr std::uint8_t kPresent = 0, kFultoned = 1, kDead = 2, kGone = 3;
inline constexpr unsigned kCapacity = 256;

inline constexpr bool ValidKind(std::uint8_t kind) noexcept { return kind == kPrisoner || kind == kAnimal; }
inline constexpr bool ValidState(std::uint8_t state) noexcept { return state <= kGone; }
inline constexpr bool Terminal(std::uint8_t state) noexcept { return state >= kFultoned && state <= kGone; }

enum class Result : std::uint8_t { applied, duplicate, no_revive, full, bad_args };

class Ledger {
public:
    void Clear() noexcept { count_ = 0; }
    unsigned Count() const noexcept { return count_; }
    // An unknown captive reads as present, version 0.
    std::uint8_t State(std::uint32_t ent) const noexcept { const Entry* e = Find(ent); return e ? e->state : kPresent; }
    std::uint16_t Version(std::uint32_t ent) const noexcept { const Entry* e = Find(ent); return e ? e->version : 0; }

    // Host: a local change. Returns the new version to send, or 0 when nothing is to be sent (same state, a refused
    // change, bad arguments, a full ledger, or the version counter is spent).
    std::uint16_t Raise(std::uint8_t kind, std::uint32_t ent, std::uint8_t state) noexcept {
        if (ent == 0 || !ValidKind(kind) || !ValidState(state)) return 0;
        Entry* e = FindMutable(ent);
        if (!e) {
            if (state == kPresent) return 0;  // nothing changed for a captive nobody knows
            if (count_ >= kCapacity) return 0;
            e = &items_[count_++];
            *e = Entry{ent, kind, kPresent, 0};
        }
        if (e->state == state) return 0;
        if (Terminal(e->state)) return 0;     // no revive, no second terminal state
        if (e->version == 0xFFFFu) return 0;
        e->state = state;
        return ++e->version;
    }

    // Guest: a host message. `resync` lets the same terminal state be applied again (a replay after a resync).
    Result Apply(std::uint8_t kind, std::uint32_t ent, std::uint8_t state, std::uint16_t version, bool resync) noexcept {
        if (ent == 0 || !ValidKind(kind) || !ValidState(state) || version == 0) return Result::bad_args;
        Entry* e = FindMutable(ent);
        const std::uint8_t have = e ? e->state : kPresent;
        if (Terminal(have) && state != have) return Result::no_revive;
        if (state == have) {
            if (!e) return Result::duplicate;  // present on an unknown captive: nothing to store
            if (resync) { if (version > e->version) e->version = version; return Result::applied; }
            return Result::duplicate;
        }
        if (!e) {
            if (count_ >= kCapacity) return Result::full;
            e = &items_[count_++];
            e->ent = ent;
            e->kind = kind;
        }
        e->state = state;
        e->version = version;
        return Result::applied;
    }

private:
    struct Entry { std::uint32_t ent; std::uint8_t kind, state; std::uint16_t version; };
    const Entry* Find(std::uint32_t ent) const noexcept {
        for (unsigned i = 0; i < count_; ++i) if (items_[i].ent == ent) return &items_[i];
        return nullptr;
    }
    Entry* FindMutable(std::uint32_t ent) noexcept {
        for (unsigned i = 0; i < count_; ++i) if (items_[i].ent == ent) return &items_[i];
        return nullptr;
    }
    Entry items_[kCapacity]{};
    unsigned count_ = 0;
};
}  // namespace mgscoop::captive
