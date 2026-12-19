// Sixteen players end to end, pure host test: real link handshake (HMAC) per guest, real session
// admission, state reports, host roster broadcast, nearest-first body plan, puppet commands.
// Over a lossy simulated network. No Steam, no sockets, no game.
#include "mgscoop/crowd.hpp"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <vector>

using namespace mgscoop;
using mgscoop::link::Endpoint;

namespace {
unsigned checks = 0;
#define CHECK(c) do { ++checks; if (!(c)) { std::fprintf(stderr, "failed check %u (line %d): %s\n", checks, __LINE__, #c); std::exit(1); } } while (0)

struct Datagram { Endpoint from, to; std::vector<std::uint8_t> bytes; };
struct Bus { std::vector<Datagram> wire; std::uint64_t rng = 777; unsigned loss_pct = 0; unsigned lost = 0;
    bool Drop() { rng = rng * 6364136223846793005ull + 1442695040888963407ull; return (rng >> 33) % 100 < loss_pct; } };
struct Port { Endpoint self{}; Bus* bus = nullptr; std::uint64_t rng = 0; };
bool PortSend(void* ctx, const Endpoint& to, const std::uint8_t* d, std::size_t n) noexcept {
    auto* p = static_cast<Port*>(ctx); p->bus->wire.push_back({p->self, to, std::vector<std::uint8_t>(d, d + n)}); return true; }
bool PortRandom(void* ctx, std::uint8_t* out, std::size_t n) noexcept {
    auto* p = static_cast<Port*>(ctx);
    for (std::size_t i = 0; i < n; ++i) { p->rng = p->rng * 6364136223846793005ull + 1442695040888963407ull; out[i] = std::uint8_t(p->rng >> 56); }
    return true; }

const Endpoint kHostEp{0x0A000001u, 47830};
const char kSecret[] = "7K3QZ9M2XWD4HT8RVN6B";
const std::uint64_t kSession = 0xC20DD0C20DD00001ull;
const BuildIdentity kBuild{"fixture-executable", "fixture-content", 1};
Endpoint GuestEp(unsigned i) { return Endpoint{0x0A000100u + i, 50000}; }
link::HmacKey Psk() { char s[link::kSecretChars]; std::memcpy(s, kSecret, link::kSecretChars); link::HmacKey k{}; link::DerivePsk(s, k); return k; }
link::SessionConfig LinkConfig(Endpoint peer) {
    link::SessionConfig c{}; c.play = false; c.exact_filter = true; c.peer = peer;
    std::memcpy(c.build, "0.12.0", 6); c.psk = Psk(); return c; }

struct Shown { bool visible = false; float pos[3]{}; unsigned slot = 99; };   // one per engine INSTANCE
struct Guest {
    Port port; crowd::CrowdGuest crowd; bool alive = true; bool silent = false; unsigned index = 0;
    Shown shown[16]; std::uint8_t instance_of[16]; unsigned shows = 0, hides = 0;
};

// The body (if any) currently shown for a session slot, found through the instances.
const Shown* BySlot(const Guest& g, unsigned slot) {
    const Shown* found = nullptr;
    for (unsigned i = 1; i < 16; ++i) if (g.shown[i].visible && g.shown[i].slot == slot) { CHECK(!found); found = &g.shown[i]; }   // never two instances for one slot
    return found;
}
float TruthX(unsigned slot, std::uint64_t t_ms) { return 20.0f * float(slot) + 2.0f * float(t_ms) / 1000.0f * float(1 + slot % 3) * 0.1f; }
float TruthZ(unsigned slot, std::uint64_t t_ms) { return std::sin(float(t_ms) / 1500.0f + float(slot)) * 6.0f; }
typed::PlayerState StateOf(unsigned slot, std::uint64_t t_ms) {
    typed::PlayerState s; s.position = {TruthX(slot, t_ms), 1.0f, TruthZ(slot, t_ms)};
    s.yaw_turns = std::uint16_t((t_ms / 20 + slot * 3000) & 0xffff); s.stance = 0; s.flags = typed::state_moving; return s; }

struct World {
    Bus bus; Port host_port; crowd::CrowdHost host{kBuild};
    std::vector<std::unique_ptr<Guest>> guests; std::uint64_t now = 1000; bool host_silent = false;
    World() { host_port.self = kHostEp; host_port.bus = &bus; host_port.rng = 5;
        host.Start(LinkConfig(Endpoint{}), link::SessionIo{&host_port, &PortSend, &PortRandom}, kSession, now); }
    Guest& Add(unsigned i) {
        auto g = std::make_unique<Guest>(); g->port.self = GuestEp(i); g->port.bus = &bus; g->port.rng = 100 + i; g->index = i;
        std::memset(g->instance_of, 0xff, sizeof(g->instance_of));
        g->crowd.Start(LinkConfig(kHostEp), link::SessionIo{&g->port, &PortSend, &PortRandom}, kSession, now);
        guests.push_back(std::move(g)); return *guests.back(); }
    void Deliver() {
        for (int round = 0; round < 6; ++round) {
            std::vector<Datagram> wire; wire.swap(bus.wire); if (wire.empty()) break;
            for (auto& d : wire) {
                if (bus.Drop()) { ++bus.lost; continue; }
                if (SameEndpoint(d.to, kHostEp)) { if (!host_silent) host.OnDatagram(d.bytes.data(), d.bytes.size(), d.from, now); }
                else for (auto& g : guests) if (g->alive && SameEndpoint(d.to, g->port.self)) g->crowd.OnDatagram(d.bytes.data(), d.bytes.size(), d.from, now);
            }
        }
    }
    void Tick(bool report, const roster::Settings& settings) {
        now += 50;
        if (!host_silent) { auto hs = StateOf(0, now); host.Tick(now, report ? &hs : nullptr); }
        for (auto& g : guests) {
            if (!g->alive) continue;
            auto s = StateOf(g->crowd.local_slot(), now);
            g->crowd.Tick(now, (report && !g->silent) ? &s : nullptr);
        }
        Deliver();
        for (auto& g : guests) {
            if (!g->alive || !g->crowd.token()) continue;
            const unsigned me = g->crowd.local_slot();
            const float lp[3] = {TruthX(me, now), 1.0f, TruthZ(me, now)};
            sync::PuppetCommand cmd[roster::kSlots];
            const auto n = g->crowd.Frame(now, 0.05f, lp, settings, cmd);
            for (std::size_t k = 0; k < n; ++k) {
                const auto& c = cmd[k]; CHECK(c.slot != me && c.slot < 16 && c.instance >= 1 && c.instance < 16);
                auto& sh = g->shown[c.instance]; sh.slot = c.slot;
                if (c.op == sync::PuppetOp::hide) { sh.visible = false; ++g->hides; }
                else { if (c.op == sync::PuppetOp::show) ++g->shows; sh.visible = true; for (int a = 0; a < 3; ++a) sh.pos[a] = c.position[a]; }
            }
        }
    }
    void Run(std::uint64_t ms, bool report, const roster::Settings& st) { for (std::uint64_t t = 0; t < ms; t += 50) Tick(report, st); }
};

roster::Settings Cap(std::uint8_t cap) { roster::Settings s; s.body_cap = cap; s.min_dwell_ticks = 20; return s; }
}  // namespace

int main() {
    World w; w.bus.loss_pct = 15;
    for (unsigned i = 0; i < 15; ++i) w.Add(i);
    w.Run(14000, false, Cap(16));                                           // lobby: connect + admission, no gameplay yet
    CHECK(w.host.hub().connected_count() == 15 && w.host.players() == 16);
    std::uint16_t slots = 0;
    for (auto& g : w.guests) { CHECK(g->crowd.connected() && g->crowd.token().has_value()); slots = static_cast<std::uint16_t>(slots | (1u << g->crowd.local_slot())); }
    CHECK(slots == 0xfffe);                                                  // slots 1..15, each exactly once
    CHECK(w.host.stats().assigns_out >= 15);
    // Start the mission: admission closes.
    CHECK(w.host.session().begin_load(1, 10010, 1) == Result::ok);
    for (const auto& p : w.host.session().players()) if (p.peer) CHECK(w.host.session().mark_loaded(p.peer, w.host.session().checkpoint().epoch) == Result::ok);
    CHECK(w.host.session().start_play(1) == Result::ok);
    // A sixteenth guest arrives after the lobby closed: refused, takes no slot.
    auto& late = w.Add(15);
    w.Run(25000, true, Cap(16));                                             // 25 s of play with 15% loss
    CHECK(w.host.players() == 16);
    CHECK(w.host.hub().dropped_full() > 0 && !late.crowd.token().has_value());   // all 15 guest slots were taken
    // Every guest shows the 14 other guests plus the host, near their true positions.
    for (unsigned gi = 0; gi < 15; ++gi) {
        auto& g = *w.guests[gi];
        unsigned vis = 0;
        for (unsigned s = 0; s < 16; ++s) {
            const Shown* b = BySlot(g, s);
            if (s == g.crowd.local_slot()) { CHECK(!b); continue; }
            CHECK(b); ++vis;
            const float dx = b->pos[0] - TruthX(s, w.now), dz = b->pos[2] - TruthZ(s, w.now);
            CHECK(std::sqrt(dx * dx + dz * dz) < 3.0f);                      // within ~0.4 s of lag at these speeds
        }
        CHECK(vis == 15);
        CHECK(g.shows == 15 && g.hides == 0);                                // each body appeared once, never flickered
    }
    CHECK(w.host.stats().states_in > 15 * 300 && w.bus.lost > 2000);
    // A guest goes silent (crash): the others hide its body once, and the host marks it stale.
    auto& dead = *w.guests[3]; const auto dead_slot = dead.crowd.local_slot();
    dead.alive = false;
    w.Run(8000, true, Cap(16));
    for (unsigned gi = 0; gi < 15; ++gi) if (gi != 3) { CHECK(!BySlot(*w.guests[gi], dead_slot)); CHECK(w.guests[gi]->hides == 1); }
    // A hostile guest authenticates fine but claims another player's slot, then replays an old sequence.
    {
        auto& evil = *w.guests[5]; const auto victim = w.guests[6]->crowd.local_slot();
        w.bus.loss_pct = 0; w.Deliver();
        auto before = w.host.stats().states_rejected;
        typed::PlayerState fake; fake.token = {victim, w.host.session().players()[victim].generation};
        fake.position = {999.0f, 0, 999.0f}; fake.stance = 0;
        const auto bytes = wire::encode(typed::encode_state(kSession, crowd::kWireEpoch, 4000000u, fake).value());
        CHECK(evil.crowd.SendRawForTest(bytes.data(), bytes.size(), w.now));
        w.Deliver();
        CHECK(w.host.stats().states_rejected == before + 1);                                  // wrong token: rejected
        before = w.host.stats().states_rejected;
        auto own = StateOf(evil.crowd.local_slot(), w.now); own.token = evil.crowd.token().value();
        const auto old_bytes = wire::encode(typed::encode_state(kSession, crowd::kWireEpoch, 1u, own).value());
        CHECK(evil.crowd.SendRawForTest(old_bytes.data(), old_bytes.size(), w.now));
        w.Deliver();
        CHECK(w.host.stats().states_rejected == before + 1);                                  // old sequence: rejected
        w.bus.loss_pct = 15;
    }
    // Guest-side rosters: a replayed old roster and a roster that omits this guest are both ignored.
    {
        auto& g = *w.guests[3]; const auto me = g.crowd.token().value();   // the crashed guest: its object still handles bodies
        const auto good_before = g.crowd.stats().rosters_in, ign_before = g.crowd.stats().rosters_ignored;
        typed::StateRoster r; typed::PlayerState a; a.token = {0, w.host.session().players()[0].generation}; a.position = {1, 1, 1}; a.stance = 0; r.players[r.count++] = a;
        auto omits_me = wire::encode(typed::encode_state_roster(kSession, crowd::kWireEpoch, 4000000u, r).value());
        g.crowd.OnBody(omits_me.data(), omits_me.size(), w.now);
        CHECK(g.crowd.stats().rosters_ignored == ign_before + 1 && g.crowd.stats().rosters_in == good_before);
        typed::PlayerState b; b.token = me; b.position = {2, 2, 2}; b.stance = 0; r.players[r.count++] = b;
        r.count = 2; r.players[0] = a; r.players[1] = b;
        if (me.slot < a.token.slot) { r.players[0] = b; r.players[1] = a; }
        auto lists_me = wire::encode(typed::encode_state_roster(kSession, crowd::kWireEpoch, 4000001u, r).value());
        g.crowd.OnBody(lists_me.data(), lists_me.size(), w.now);
        CHECK(g.crowd.stats().rosters_in == good_before + 1);
        g.crowd.OnBody(lists_me.data(), lists_me.size(), w.now);                              // the same sequence again
        CHECK(g.crowd.stats().rosters_in == good_before + 1 && g.crowd.stats().rosters_ignored == ign_before + 2);
    }
    // The lobby is closed: a newcomer who gets the dead guest's recycled slot is refused, and never inherits its token.
    const auto refused_before = w.host.stats().refused_late;
    auto& late2 = w.Add(16);
    w.Run(12000, true, Cap(16));
    CHECK(w.host.stats().refused_late > refused_before);
    CHECK(!late2.crowd.token().has_value());
    CHECK(w.host.players() == 15);                                           // the dead guest's seat was freed, nobody took it
    // Body cap 4: only the three nearest remote bodies are realized, the rest are markers.
    w.Run(6000, true, Cap(4));
    for (unsigned gi = 0; gi < 15; ++gi) if (gi != 3) {
        unsigned vis = 0; for (unsigned i = 1; i < 16; ++i) vis += w.guests[gi]->shown[i].visible ? 1u : 0u;
        CHECK(vis == 3);
    }
    std::printf("%u crowd checks passed (lost %u datagrams)\n", checks, w.bus.lost);
}
