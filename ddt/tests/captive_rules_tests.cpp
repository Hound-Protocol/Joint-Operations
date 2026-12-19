// SPDX-License-Identifier: GPL-3.0-only WITH LicenseRef-JO-Steamworks-MGSV-exception
// Copyright (C) 2026 Hound Protocol and contributors
// Animals and prisoners (issue #409, docs/captive-sync-design.md): the forward-only state
// ledger. Pure rules, no Win32, no game.
#include "../native/captive_rules.hpp"
#include <cstdio>
#include <cstdlib>
namespace {
namespace cap = mgscoop::captive;
unsigned checks = 0;
void Check(bool value, const char* what) {
    ++checks;
    if (!value) { std::fprintf(stderr, "failed check %u: %s\n", checks, what); std::exit(1); }
}
constexpr std::uint32_t kEnt = 0xA1B2C3D4u, kEnt2 = 0x01020304u;

void Vocabulary() {
    Check(cap::kPrisoner == 1 && cap::kAnimal == 2, "kinds 1 prisoner, 2 animal");
    Check(cap::kPresent == 0 && cap::kFultoned == 1 && cap::kDead == 2 && cap::kGone == 3, "states 0..3");
    Check(cap::ValidKind(1) && cap::ValidKind(2) && !cap::ValidKind(0) && !cap::ValidKind(3), "valid kinds");
    Check(cap::ValidState(0) && cap::ValidState(3) && !cap::ValidState(4), "valid states");
    Check(!cap::Terminal(cap::kPresent) && cap::Terminal(cap::kFultoned) && cap::Terminal(cap::kDead) && cap::Terminal(cap::kGone),
          "terminal states");
}
void HostRaise() {
    cap::Ledger host;
    Check(host.Raise(cap::kPrisoner, kEnt, cap::kFultoned) == 1, "the first change is version 1");
    Check(host.Raise(cap::kPrisoner, kEnt, cap::kFultoned) == 0, "the same state again sends nothing");
    Check(host.Raise(cap::kPrisoner, kEnt, cap::kDead) == 0, "a terminal state never changes to another (no revive, no re-kill)");
    Check(host.Raise(cap::kAnimal, kEnt2, cap::kDead) == 1, "another captive has its own version");
    Check(host.Raise(cap::kAnimal, kEnt2, cap::kPresent) == 0, "going back to present is refused");
    Check(host.Raise(cap::kAnimal, 0, cap::kDead) == 0, "ent 0 is refused");
    Check(host.Raise(0, kEnt, cap::kDead) == 0 && host.Raise(cap::kAnimal, kEnt, 9) == 0, "bad kind or state refused");
    Check(host.Count() == 2, "two captives known");
    Check(host.State(kEnt) == cap::kFultoned && host.Version(kEnt) == 1 && host.State(kEnt2) == cap::kDead, "state and version readable");
    Check(host.State(0xDEADBEEFu) == cap::kPresent && host.Version(0xDEADBEEFu) == 0, "an unknown captive reads as present, version 0");
}
void GuestApply() {
    cap::Ledger guest;
    Check(guest.Apply(cap::kPrisoner, kEnt, cap::kFultoned, 1, false) == cap::Result::applied, "a newer terminal state applies");
    Check(guest.Apply(cap::kPrisoner, kEnt, cap::kFultoned, 1, false) == cap::Result::duplicate, "the same message again is a duplicate");
    Check(guest.Apply(cap::kPrisoner, kEnt, cap::kFultoned, 1, true) == cap::Result::applied, "a resync replay of the same state applies again");
    Check(guest.Apply(cap::kPrisoner, kEnt, cap::kDead, 2, false) == cap::Result::no_revive,
          "a different terminal state after a terminal one is refused");
    Check(guest.State(kEnt) == cap::kFultoned, "and the state stays");
    Check(guest.Apply(cap::kPrisoner, kEnt, cap::kPresent, 3, false) == cap::Result::no_revive, "present after terminal is refused");
    Check(guest.Apply(cap::kAnimal, kEnt2, cap::kGone, 5, false) == cap::Result::applied, "a first message with a high version applies");
    Check(guest.Apply(cap::kAnimal, kEnt2, cap::kGone, 4, false) == cap::Result::duplicate, "an older version of the same state is a duplicate");
    Check(guest.Version(kEnt2) == 5, "and the version stays");
    Check(guest.Apply(cap::kAnimal, 0, cap::kGone, 1, false) == cap::Result::bad_args &&
              guest.Apply(0, kEnt2, cap::kGone, 1, false) == cap::Result::bad_args &&
              guest.Apply(cap::kAnimal, kEnt2, 7, 1, false) == cap::Result::bad_args &&
              guest.Apply(cap::kAnimal, kEnt2, cap::kGone, 0, false) == cap::Result::bad_args,
          "bad ent, kind, state, version 0");
    cap::Ledger g2;
    Check(g2.Apply(cap::kAnimal, kEnt, cap::kPresent, 1, false) == cap::Result::duplicate,
          "present on an unknown captive changes nothing (a duplicate)");
    Check(g2.Count() == 0, "and it is not stored");
}
void Capacity() {
    cap::Ledger l;
    for (std::uint32_t i = 1; i <= cap::kCapacity; ++i) Check(l.Raise(cap::kAnimal, i, cap::kDead) == 1, "fills to capacity");
    Check(l.Raise(cap::kAnimal, cap::kCapacity + 1, cap::kDead) == 0, "a full ledger refuses a new captive");
    Check(l.Apply(cap::kAnimal, cap::kCapacity + 1, cap::kDead, 1, false) == cap::Result::full, "and Apply says full");
    Check(l.Count() == cap::kCapacity, "count stays at capacity");
    l.Clear();
    Check(l.Count() == 0 && l.State(1) == cap::kPresent, "Clear forgets everything (a new mission or pairing)");
}
void Convergence() {
    // The host raises, sends; the guest applies, in order and with a replay: both ledgers end alike.
    cap::Ledger host, guest;
    struct Msg { std::uint8_t kind; std::uint32_t ent; std::uint8_t state; std::uint16_t ver; };
    Msg out[8]; unsigned n = 0;
    auto send = [&](std::uint8_t kind, std::uint32_t ent, std::uint8_t state) {
        const std::uint16_t v = host.Raise(kind, ent, state);
        if (v) out[n++] = {kind, ent, state, v};
    };
    send(cap::kPrisoner, 10, cap::kFultoned);
    send(cap::kAnimal, 11, cap::kDead);
    send(cap::kPrisoner, 10, cap::kDead);   // refused
    send(cap::kPrisoner, 12, cap::kGone);
    for (unsigned i = 0; i < n; ++i) guest.Apply(out[i].kind, out[i].ent, out[i].state, out[i].ver, false);
    for (unsigned i = n; i-- > 0;) guest.Apply(out[i].kind, out[i].ent, out[i].state, out[i].ver, true);  // a full replay
    Check(n == 3 && guest.Count() == host.Count(), "three messages, both ledgers know three captives");
    Check(guest.State(10) == host.State(10) && guest.State(11) == host.State(11) && guest.State(12) == host.State(12),
          "states equal after the replay");
}
}  // namespace
int main() {
    Vocabulary();
    HostRaise();
    GuestApply();
    Capacity();
    Convergence();
    std::printf("%u checks, 0 failed\n", checks);
    return 0;
}
