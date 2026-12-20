// CrowdRuntime: the thread-safe facade used by the live runtime. Part 1: 16 players (host + 15 guests)
// through the facade, deterministic, 15% loss; the HOST sees the guests too. Part 2: real threads
// (transport thread + game thread) on a host and 3 guests, built to be run under ThreadSanitizer.
#include "mgscoop/crowd_runtime.hpp"

#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <mutex>
#include <thread>
#include <vector>

using namespace mgscoop;
using mgscoop::link::Endpoint;

namespace {
unsigned checks = 0;
std::atomic<unsigned> thread_checks{0};
#define CHECK(c) do { ++checks; if (!(c)) { std::fprintf(stderr, "failed check %u (line %d): %s\n", checks, __LINE__, #c); std::exit(1); } } while (0)

struct Datagram { Endpoint from, to; std::vector<std::uint8_t> bytes; };
struct Bus {
    std::mutex m; std::vector<Datagram> wire; std::uint64_t rng = 99; unsigned loss_pct = 0;
    bool Drop() { rng = rng * 6364136223846793005ull + 1442695040888963407ull; return (rng >> 33) % 100 < loss_pct; }
    void Push(Datagram d) { std::lock_guard<std::mutex> l(m); wire.push_back(std::move(d)); }
    std::vector<Datagram> Take() { std::lock_guard<std::mutex> l(m); std::vector<Datagram> out; out.swap(wire); return out; }
};
struct Port { Endpoint self{}; Bus* bus = nullptr; std::uint64_t rng = 0; };
bool PortSend(void* ctx, const Endpoint& to, const std::uint8_t* d, std::size_t n) noexcept {
    auto* p = static_cast<Port*>(ctx); p->bus->Push({p->self, to, std::vector<std::uint8_t>(d, d + n)}); return true; }
bool PortRandom(void* ctx, std::uint8_t* out, std::size_t n) noexcept {
    auto* p = static_cast<Port*>(ctx);
    for (std::size_t i = 0; i < n; ++i) { p->rng = p->rng * 6364136223846793005ull + 1442695040888963407ull; out[i] = std::uint8_t(p->rng >> 56); }
    return true; }

const Endpoint kHostEp{0x0A000001u, 47830};
const char kSecret[] = "7K3QZ9M2XWD4HT8RVN6B";
const std::uint64_t kSession = 0x5EC0DE5EC0DE0001ull;
const BuildIdentity kBuild{"fixture-executable", "fixture-content", 1};
Endpoint GuestEp(unsigned i) { return Endpoint{0x0A000100u + i, 50000}; }
link::SessionConfig LinkConfig(Endpoint peer) {
    link::SessionConfig c{}; c.play = false; c.exact_filter = true; c.peer = peer; std::memcpy(c.build, "0.12.0", 6);
    char s[link::kSecretChars]; std::memcpy(s, kSecret, link::kSecretChars); link::DerivePsk(s, c.psk); return c; }

float TruthX(unsigned slot, std::uint64_t t) { return 20.0f * float(slot) + float(t) / 4000.0f; }
float TruthZ(unsigned slot, std::uint64_t t) { return std::sin(float(t) / 1500.0f + float(slot)) * 6.0f; }
typed::PlayerState StateOf(unsigned slot, std::uint64_t t) {
    typed::PlayerState s; s.position = {TruthX(slot, t), 1.0f, TruthZ(slot, t)}; s.stance = 0; s.flags = typed::state_moving; return s; }

struct Node { Port port; crowd::CrowdRuntime rt; Endpoint ep; };

roster::Settings Cap(std::uint8_t cap) { roster::Settings s; s.body_cap = cap; s.min_dwell_ticks = 20; return s; }


void part1() {
    Bus bus; bus.loss_pct = 15;
    Node host; host.port = {kHostEp, &bus, 5}; host.ep = kHostEp;
    host.rt.StartHost(LinkConfig(Endpoint{}), link::SessionIo{&host.port, &PortSend, &PortRandom}, kBuild, kSession, 1000);
    std::vector<std::unique_ptr<Node>> guests;
    for (unsigned i = 0; i < 15; ++i) {
        auto g = std::make_unique<Node>(); g->port = {GuestEp(i), &bus, 100 + i}; g->ep = GuestEp(i);
        g->rt.StartGuest(LinkConfig(kHostEp), link::SessionIo{&g->port, &PortSend, &PortRandom}, kSession, 1000);
        guests.push_back(std::move(g));
    }
    std::uint64_t now = 1000;
    bool closed = false;
    // Per node: which instances are currently shown and for which slot.
    struct View { bool vis[16]{}; unsigned slot[16]{}; float x[16]{}, z[16]{}; unsigned shows = 0; };
    std::vector<View> views(16);
    auto pump = [&]() {
        for (int round = 0; round < 6; ++round) {
            auto wire = bus.Take(); if (wire.empty()) break;
            for (auto& d : wire) {
                if (bus.Drop()) continue;
                if (SameEndpoint(d.to, kHostEp)) host.rt.OnDatagram(d.bytes.data(), d.bytes.size(), d.from, now);
                else for (auto& g : guests) if (SameEndpoint(d.to, g->ep)) g->rt.OnDatagram(d.bytes.data(), d.bytes.size(), d.from, now);
            }
        }
    };
    auto frame = [&](crowd::CrowdRuntime& rt, unsigned slot, View& v) {
        const float lp[3] = {TruthX(slot, now), 1.0f, TruthZ(slot, now)};
        sync::PuppetCommand cmd[roster::kSlots];
        const auto n = rt.Frame(now, 0.05f, lp, Cap(16), cmd);
        for (std::size_t k = 0; k < n; ++k) {
            const auto& c = cmd[k]; CHECK(c.instance >= 1 && c.instance < 16 && c.slot != slot);
            if (c.op == sync::PuppetOp::hide) { v.vis[c.instance] = false; continue; }
            if (c.op == sync::PuppetOp::show) ++v.shows;
            v.vis[c.instance] = true; v.slot[c.instance] = c.slot; v.x[c.instance] = c.position[0]; v.z[c.instance] = c.position[2];
        }
    };
    for (unsigned step = 0; step < 700; ++step) {                    // 35 s
        now += 50;
        const bool play = closed;
        host.rt.PostLocal(StateOf(0, now)); host.rt.OnTimer(now);
        for (auto& g : guests) { const auto st = g->rt.status(); if (st.token) g->rt.PostLocal(StateOf(st.token->slot, now)); g->rt.OnTimer(now); }
        pump();
        if (!closed && now > 16000) {                                 // lobby window over: everyone connected by now
            CHECK(host.rt.status().guests_connected == 15 && host.rt.status().players == 16);
            CHECK(host.rt.HostCloseLobby(10010, 1));
            closed = true;
        }
        if (play) {
            frame(host.rt, 0, views[0]);
            for (unsigned i = 0; i < 15; ++i) { const auto st = guests[i]->rt.status(); CHECK(st.token.has_value()); frame(guests[i]->rt, st.token->slot, views[i + 1]); }
        }
    }
    // Everyone (host included) shows the 15 others, near the truth, each exactly once, without flicker.
    for (unsigned n = 0; n < 16; ++n) {
        const unsigned me = n == 0 ? 0 : guests[n - 1]->rt.status().token->slot;
        unsigned vis = 0; unsigned mask = 0;
        for (unsigned inst = 1; inst < 16; ++inst) if (views[n].vis[inst]) {
            ++vis; const unsigned s = views[n].slot[inst]; CHECK(s != me && !(mask & (1u << s))); mask |= 1u << s;
            const float dx = views[n].x[inst] - TruthX(s, now), dz = views[n].z[inst] - TruthZ(s, now);
            CHECK(std::sqrt(dx * dx + dz * dz) < 3.0f);
        }
        CHECK(vis == 15);
        CHECK(views[n].shows == 15);
    }
    const auto hs = host.rt.status();
    CHECK(hs.role == crowd::Role::host && hs.bodies_realized == 15 && hs.states_in > 15 * 200 && hs.rosters_out > 200);
    const auto gs = guests[4]->rt.status();
    CHECK(gs.role == crowd::Role::guest && gs.connected && gs.bodies_realized == 15 && gs.rosters_in > 200 && gs.states_out > 200);
    // Stop makes everything inert and safe.
    host.rt.Stop(); CHECK(host.rt.role() == crowd::Role::off);
    host.rt.OnDatagram(nullptr, 0, kHostEp, now); host.rt.OnTimer(now);
    sync::PuppetCommand cmd[roster::kSlots]; const float lp[3] = {0, 0, 0};
    CHECK(host.rt.Frame(now, 0.05f, lp, Cap(16), cmd) == 0);
    CHECK(!host.rt.HostCloseLobby(1, 1));
}

void part2_threads() {
    Bus bus;
    Node host; host.port = {kHostEp, &bus, 5}; host.ep = kHostEp;
    host.rt.StartHost(LinkConfig(Endpoint{}), link::SessionIo{&host.port, &PortSend, &PortRandom}, kBuild, kSession, 0);
    std::vector<std::unique_ptr<Node>> guests;
    for (unsigned i = 0; i < 3; ++i) {
        auto g = std::make_unique<Node>(); g->port = {GuestEp(i), &bus, 100 + i}; g->ep = GuestEp(i);
        g->rt.StartGuest(LinkConfig(kHostEp), link::SessionIo{&g->port, &PortSend, &PortRandom}, kSession, 0);
        guests.push_back(std::move(g));
    }
    std::atomic<bool> stop{false};
    const auto t0 = std::chrono::steady_clock::now();
    auto now_ms = [&]() { return std::uint64_t(std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - t0).count()); };
    // Transport thread: moves datagrams and runs timers for everyone.
    std::thread transport([&]() {
        while (!stop) {
            const auto now = now_ms();
            host.rt.OnTimer(now); for (auto& g : guests) g->rt.OnTimer(now);
            for (auto& d : bus.Take()) {
                if (SameEndpoint(d.to, kHostEp)) host.rt.OnDatagram(d.bytes.data(), d.bytes.size(), d.from, now);
                else for (auto& g : guests) if (SameEndpoint(d.to, g->ep)) g->rt.OnDatagram(d.bytes.data(), d.bytes.size(), d.from, now);
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(2));
        }
    });
    // Game threads: one per node posting state and pulling frames.
    std::vector<std::thread> game;
    auto game_loop = [&](crowd::CrowdRuntime* rt, unsigned slot_hint) {
        while (!stop) {
            const auto now = now_ms();
            const auto st = rt->status();
            const unsigned slot = st.token ? st.token->slot : slot_hint;
            rt->PostLocal(StateOf(slot, now));
            const float lp[3] = {TruthX(slot, now), 1.0f, TruthZ(slot, now)};
            sync::PuppetCommand cmd[roster::kSlots];
            thread_checks += unsigned(rt->Frame(now, 0.016f, lp, Cap(16), cmd) < 16);
            std::this_thread::sleep_for(std::chrono::milliseconds(5));
        }
    };
    game.emplace_back(game_loop, &host.rt, 0u);
    for (unsigned i = 0; i < 3; ++i) game.emplace_back(game_loop, &guests[i]->rt, i + 1);
    std::this_thread::sleep_for(std::chrono::milliseconds(4500));
    CHECK(host.rt.status().guests_connected == 3);                    // handshakes finish in real time under threads
    CHECK(host.rt.HostCloseLobby(10010, 1));                           // a game-thread call racing the transport thread
    std::this_thread::sleep_for(std::chrono::milliseconds(1500));
    stop = true; transport.join(); for (auto& t : game) t.join();
    CHECK(host.rt.status().states_in > 50 && guests[1]->rt.status().rosters_in > 50 && thread_checks.load() > 100);
}

// Four players (the first live target): the Steam peer set must follow the hub exactly.
void part_peers() {
    Bus bus;
    Node host; host.port = {kHostEp, &bus, 5}; host.ep = kHostEp;
    host.rt.StartHost(LinkConfig(Endpoint{}), link::SessionIo{&host.port, &PortSend, &PortRandom}, kBuild, kSession, 1000);
    std::vector<std::unique_ptr<Node>> guests;
    for (unsigned i = 0; i < 4; ++i) {
        auto g = std::make_unique<Node>(); g->port = {GuestEp(i), &bus, 100 + i}; g->ep = GuestEp(i);
        guests.push_back(std::move(g));
    }
    std::uint64_t now = 1000;
    bool up[4]{};
    std::vector<crowd::CrowdRuntime::PeerChange> log;
    auto step = [&]() {
        now += 50;
        host.rt.OnTimer(now);
        for (unsigned i = 0; i < 4; ++i) if (up[i]) guests[i]->rt.OnTimer(now);
        for (int round = 0; round < 6; ++round) {
            auto wire = bus.Take(); if (wire.empty()) break;
            for (auto& d : wire) {
                if (SameEndpoint(d.to, kHostEp)) host.rt.OnDatagram(d.bytes.data(), d.bytes.size(), d.from, now);
                else for (unsigned i = 0; i < 4; ++i) if (up[i] && SameEndpoint(d.to, guests[i]->ep)) guests[i]->rt.OnDatagram(d.bytes.data(), d.bytes.size(), d.from, now);
            }
        }
        crowd::CrowdRuntime::PeerChange ch[8];
        const auto n = host.rt.PollPeerChanges(ch, 8);
        for (std::size_t k = 0; k < n; ++k) log.push_back(ch[k]);
    };
    auto start = [&](unsigned i) { up[i] = true; guests[i]->rt.StartGuest(LinkConfig(kHostEp), link::SessionIo{&guests[i]->port, &PortSend, &PortRandom}, kSession, now); };
    auto joined = [&](unsigned i) { unsigned c = 0; for (auto& e : log) if (SameEndpoint(e.peer, guests[i]->ep) && e.joined) ++c; return c; };
    auto left = [&](unsigned i) { unsigned c = 0; for (auto& e : log) if (SameEndpoint(e.peer, guests[i]->ep) && !e.joined) ++c; return c; };
    for (unsigned i = 0; i < 3; ++i) start(i);
    for (int k = 0; k < 200; ++k) step();
    CHECK(joined(0) == 1 && joined(1) == 1 && joined(2) == 1 && joined(3) == 0);   // exactly one join each
    CHECK(left(0) == 0 && left(1) == 0 && left(2) == 0);
    CHECK(host.rt.status().guests_connected == 3);
    // Guest 1 vanishes (no traffic): the hub notices, the change is reported once.
    up[1] = false;
    for (int k = 0; k < 800; ++k) step();                     // 40 s of silence
    CHECK(left(1) == 1 && joined(1) == 1);
    CHECK(left(0) == 0 && left(2) == 0);                      // the others are untouched
    // A newcomer takes the freed seat.
    start(3);
    for (int k = 0; k < 300; ++k) step();
    CHECK(joined(3) == 1 && left(3) == 0);
    CHECK(host.rt.status().guests_connected == 3);
    // No spurious changes once stable.
    const auto before = log.size();
    for (int k = 0; k < 100; ++k) step();
    CHECK(log.size() == before);
}
}  // namespace

int main() {
    part_peers();
    part1();
    part2_threads();
    std::printf("%u crowd runtime checks passed\n", checks);
    return 0;
}
