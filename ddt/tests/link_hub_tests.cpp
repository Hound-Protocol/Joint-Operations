// Host hub with fifteen guests over the real link::Session handshake (HMAC, replay checks),
// on a simulated lossy network. Pure host test: no sockets, no Steam, no game.
#include "mgscoop/link_hub.hpp"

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
struct Bus { std::vector<Datagram> wire; std::uint64_t rng = 12345; unsigned loss_pct = 0; unsigned lost = 0;
    bool Drop() { rng = rng * 6364136223846793005ull + 1442695040888963407ull; return (rng >> 33) % 100 < loss_pct; } };

struct Node {
    Endpoint self{};
    Bus* bus = nullptr;
    std::uint64_t rng = 0;
    link::Session session;      // guests only
    std::vector<std::vector<std::uint8_t>> received;
};
bool NodeSend(void* ctx, const Endpoint& to, const std::uint8_t* d, std::size_t n) noexcept {
    auto* node = static_cast<Node*>(ctx);
    node->bus->wire.push_back({node->self, to, std::vector<std::uint8_t>(d, d + n)});
    return true;
}
bool NodeRandom(void* ctx, std::uint8_t* out, std::size_t n) noexcept {
    auto* node = static_cast<Node*>(ctx);
    for (std::size_t i = 0; i < n; ++i) { node->rng = node->rng * 6364136223846793005ull + 1442695040888963407ull; out[i] = std::uint8_t(node->rng >> 56); }
    return true;
}

const Endpoint kHostEp{0x0A000001u, 47830};
const char kSecret[] = "7K3QZ9M2XWD4HT8RVN6B";
const char kOther[] = "C00PC00PC00PC00PC00P";
Endpoint GuestEp(unsigned i) { return Endpoint{0x0A000100u + i, 50000}; }

link::HmacKey Psk(const char* secret) {
    char s[link::kSecretChars]; std::memcpy(s, secret, link::kSecretChars);
    link::HmacKey key{}; link::DerivePsk(s, key); return key;
}
void CopyBuild(char (&out)[link::kBuildSize], const char* b) {
    std::memset(out, 0, sizeof(out)); for (std::size_t i = 0; i < link::kBuildSize && b[i]; ++i) out[i] = b[i];
}

struct World {
    Bus bus;
    Node hub_node;
    link::LinkHub hub;
    std::vector<std::unique_ptr<Node>> guests;
    std::uint64_t now = 1000;
    std::vector<std::pair<int, std::vector<std::uint8_t>>> hub_rx;   // (guest slot, body)
    World() { hub_node.self = kHostEp; hub_node.bus = &bus; hub_node.rng = 99;
        link::SessionConfig c{}; c.role = link::Role::host; c.play = false; CopyBuild(c.build, "0.12.0"); c.psk = Psk(kSecret);
        hub.Start(c, link::SessionIo{&hub_node, &NodeSend, &NodeRandom}, now); }
    Node& AddGuest(unsigned i, const char* secret = kSecret) {
        auto n = std::make_unique<Node>(); n->self = GuestEp(i); n->bus = &bus; n->rng = 1000 + i;
        link::SessionConfig c{}; c.role = link::Role::guest; c.play = false; c.exact_filter = true; c.peer = kHostEp;
        CopyBuild(c.build, "0.12.0"); c.psk = Psk(secret);
        n->session.Start(c, link::SessionIo{n.get(), &NodeSend, &NodeRandom}, now);
        guests.push_back(std::move(n)); return *guests.back();
    }
    void Step(std::uint64_t ms = 20) {
        now += ms;
        hub.OnTimer(now);
        for (auto& g : guests) if (g) g->session.OnTimer(now);
        for (int round = 0; round < 6; ++round) {
            std::vector<Datagram> wire; wire.swap(bus.wire);
            if (wire.empty()) break;
            for (auto& d : wire) {
                if (bus.Drop()) { ++bus.lost; continue; }
                if (SameEndpoint(d.to, kHostEp)) {
                    int guest = -1;
                    auto del = hub.OnDatagram(d.bytes.data(), d.bytes.size(), d.from, now, guest);
                    if (del.data) hub_rx.push_back({guest, std::vector<std::uint8_t>(del.body, del.body + del.size)});
                } else for (auto& g : guests) if (g && SameEndpoint(d.to, g->self)) {
                    auto del = g->session.OnDatagram(d.bytes.data(), d.bytes.size(), d.from, now);
                    if (del.data) g->received.push_back(std::vector<std::uint8_t>(del.body, del.body + del.size));
                }
            }
        }
    }
    void Run(std::uint64_t ms) { for (std::uint64_t t = 0; t < ms; t += 20) Step(); }
};

void connect_fifteen() {
    World w; w.bus.loss_pct = 10;
    for (unsigned i = 0; i < 15; ++i) w.AddGuest(i);
    w.Run(12000);
    CHECK(w.hub.connected_count() == 15 && w.hub.used_count() == 15);
    for (unsigned a = 0; a < 15; ++a) for (unsigned b = a + 1; b < 15; ++b) CHECK(!SameEndpoint(w.hub.peer(a), w.hub.peer(b)));
    for (auto& g : w.guests) CHECK(g->session.state() == link::LinkState::connected);
    // Each guest sends its own marker; the hub must attribute it to the slot bound to that endpoint.
    for (int rep = 0; rep < 20; ++rep) {
        for (unsigned i = 0; i < 15; ++i) { std::uint8_t b[3] = {'g', std::uint8_t(i), std::uint8_t(rep)}; w.guests[i]->session.SendData(b, 3, w.now); }
        w.Run(100);
    }
    unsigned seen_mask = 0;
    for (auto& [slot, body] : w.hub_rx) {
        if (body.empty()) continue;                                          // keepalive
        CHECK(slot >= 0 && body.size() == 3 && body[0] == 'g');
        CHECK(SameEndpoint(w.hub.peer(unsigned(slot)), GuestEp(body[1])));      // slot <-> endpoint <-> sender
        seen_mask |= 1u << body[1];
    }
    CHECK(seen_mask == 0x7fff);
    // Broadcast reaches every guest.
    w.bus.loss_pct = 0;                                                      // exact count needs a clean network
    const std::uint8_t roster[4] = {'R', 1, 2, 3};
    unsigned sent = w.hub.SendDataAll(roster, 4, w.now);
    CHECK(sent == 15);
    w.Run(400);
    unsigned got = 0;
    for (auto& g : w.guests) for (auto& m : g->received) if (!m.empty() && m.size() == 4 && m[0] == 'R') { ++got; break; }
    CHECK(got == 15);
    CHECK(w.bus.lost > 100);
}

void sixteenth_refused() {
    World w;
    for (unsigned i = 0; i < 16; ++i) w.AddGuest(i);
    w.Run(10000);
    CHECK(w.hub.connected_count() == 15 && w.hub.used_count() == 15);
    CHECK(w.hub.dropped_full() > 0);
    unsigned connected_guests = 0; for (auto& g : w.guests) connected_guests += g->session.state() == link::LinkState::connected;
    CHECK(connected_guests == 15);
}

void bad_secret_and_garbage() {
    World w;
    for (unsigned i = 0; i < 3; ++i) w.AddGuest(i);
    auto& bad = w.AddGuest(10, kOther);
    w.Run(6000);
    CHECK(w.hub.connected_count() == 3);
    CHECK(bad.session.state() != link::LinkState::connected);
    CHECK(w.hub.used_count() == 4);                                         // the bad guest holds a slot only for the window
    w.Run(link::LinkHub::kHandshakeWindowMs + 2000);
    // Keep retrying: the slot is freed and re-offered, but never connects.
    CHECK(w.hub.connected_count() == 3);
    CHECK(bad.session.state() != link::LinkState::connected);
    // Once the bad guest stops, its half-open slot is reclaimed after the handshake window.
    w.guests[3].reset();
    w.Run(link::LinkHub::kHandshakeWindowMs + 2000);
    CHECK(w.hub.used_count() == 3);
    // A well-formed packet that is not a HELLO (a replayed DATA from guest 0) from a stranger takes no slot.
    w.bus.wire.clear();
    const std::uint8_t body[2] = {1, 2};
    CHECK(w.guests[0]->session.SendData(body, 2, w.now));
    CHECK(!w.bus.wire.empty());
    const auto replay = w.bus.wire.back().bytes; w.bus.wire.clear();
    int rg = 0; w.hub.OnDatagram(replay.data(), replay.size(), Endpoint{0x0C000001u, 9}, w.now, rg);
    CHECK(rg == -1 && w.hub.used_count() == 3);
    // Garbage from an unknown endpoint takes no slot.
    const auto before = w.hub.used_count();
    std::uint8_t junk[64]; std::memset(junk, 0x5a, sizeof(junk));
    int g = 0; w.hub.OnDatagram(junk, sizeof(junk), Endpoint{0x0B000001u, 1}, w.now, g);
    CHECK(g == -1 && w.hub.used_count() == before && w.hub.dropped_unknown() > 0);
}

void rejoin_same_slot() {
    World w;
    for (unsigned i = 0; i < 6; ++i) w.AddGuest(i);
    w.Run(6000);
    CHECK(w.hub.connected_count() == 6);
    int slot5 = -1; for (unsigned s = 0; s < 15; ++s) if (w.hub.used(s) && SameEndpoint(w.hub.peer(s), GuestEp(5))) slot5 = int(s);
    CHECK(slot5 >= 0);
    // Guest 5 vanishes (crash), then restarts from the same endpoint inside the hold time.
    w.guests[5].reset();
    w.Run(8000);
    CHECK(w.hub.connected_count() == 5);
    CHECK(w.hub.used(unsigned(slot5)));                                      // slot is held for the rejoin
    auto n = std::make_unique<Node>(); n->self = GuestEp(5); n->bus = &w.bus; n->rng = 4242;
    link::SessionConfig c{}; c.role = link::Role::guest; c.exact_filter = true; c.peer = kHostEp; CopyBuild(c.build, "0.12.0"); c.psk = Psk(kSecret);
    n->session.Start(c, link::SessionIo{n.get(), &NodeSend, &NodeRandom}, w.now);
    w.guests[5] = std::move(n);
    w.Run(6000);
    CHECK(w.hub.connected_count() == 6);
    CHECK(SameEndpoint(w.hub.peer(unsigned(slot5)), GuestEp(5)) && w.hub.state(unsigned(slot5)) == link::LinkState::connected);
    unsigned n_used = w.hub.used_count(); CHECK(n_used == 6);                // no duplicate slot for the same endpoint
}

void full_but_dead_slot_recycled() {
    World w;
    for (unsigned i = 0; i < 15; ++i) w.AddGuest(i);
    w.Run(8000);
    CHECK(w.hub.connected_count() == 15);
    w.guests[7].reset();                                                     // guest 7 dies
    w.Run(10000);                                                            // link goes lost
    CHECK(w.hub.connected_count() == 14 && w.hub.used_count() == 15);
    w.AddGuest(20);                                                          // a newcomer arrives while the slot is held lost
    w.Run(8000);
    CHECK(w.hub.connected_count() == 15);                                    // recycled the dead slot
    CHECK(w.guests.back()->session.state() == link::LinkState::connected);
}
}  // namespace

int main() {
    connect_fifteen(); sixteenth_refused(); bad_secret_and_garbage(); rejoin_same_slot(); full_but_dead_slot_recycled();
    std::printf("%u link hub checks passed\n", checks);
}
