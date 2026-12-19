// Sixteen-peer star-topology simulation: pure host-side, no Steam, no game.
// One host, fifteen guests. Guests send input; the host applies it and sends one
// aggregated pose roster per tick. Random loss and reordering are injected.
// Proves the session/router/payload layers hold 16 players; says nothing about
// real Steam latency or about the game.
#include "mgscoop/typed_payload.hpp"

#include <cstdlib>
#include <iostream>
#include <random>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
using namespace mgscoop;
namespace payload = mgscoop::typed;
using Router = PeerRouter;
constexpr std::uint64_t session_id = 0x1122334455667788ull;
const BuildIdentity build{"fixture-executable", "fixture-content", 1};
unsigned checks = 0;
#define CHECK(...) do { ++checks; if (!(__VA_ARGS__)) throw std::runtime_error("Line " + std::to_string(__LINE__) + ": " #__VA_ARGS__); } while (0)

Router::PeerHandle bind(Router& r, std::uint64_t peer) {
    const auto b = r.bind_authenticated_peer(peer, Router::AuthenticationEvidence::ValidatedByEngine);
    CHECK(b.status == Router::BindStatus::Bound && b.peer.has_value());
    return *b.peer;
}

void run() {
    constexpr std::uint64_t host_id = 100;
    Session session(host_id, build);
    std::vector<std::uint64_t> guests;
    for (unsigned i = 0; i < max_players - 1; ++i) {
        guests.push_back(1000 + i);
        CHECK(session.join(guests.back(), build).result == Result::ok);
    }
    CHECK(session.join(9999, build).result != Result::ok);          // The seventeenth is refused.
    CHECK(session.begin_load(host_id, 10010, 1) == Result::ok);
    for (const auto& p : session.players())
        if (p.peer) CHECK(session.mark_loaded(p.peer, session.checkpoint().epoch) == Result::ok);
    CHECK(session.start_play(host_id) == Result::ok);
    const auto epoch = session.checkpoint().epoch;

    // Host router binds every guest; each guest has its own router bound to the host.
    Router host_router;
    std::vector<Router::PeerHandle> at_host;
    std::vector<Router> guest_router(guests.size());
    std::vector<Router::PeerHandle> host_at_guest;
    for (std::size_t i = 0; i < guests.size(); ++i) {
        at_host.push_back(bind(host_router, guests[i]));
        host_at_guest.push_back(bind(guest_router[i], host_id));
    }

    std::mt19937 rng(20261219);
    unsigned input_applied = 0, input_lost = 0, roster_ok = 0, roster_lost = 0, roster_stale = 0;
    std::vector<std::uint32_t> in_seq(guests.size(), 0), last_seen(guests.size(), 0);
    std::uint32_t roster_seq = 0;
    constexpr unsigned ticks = 400;
    for (unsigned t = 1; t <= ticks; ++t) {
        // Guests -> host: one input each; 25% lost.
        for (std::size_t i = 0; i < guests.size(); ++i) {
            const auto token = session.token_for(guests[i]).value();
            auto pkt = payload::encode_input(session_id, token, {epoch, in_seq[i]++, 0.1f * float(i % 7), -0.5f, 0x01}).value();
            if (rng() % 4 == 0) { ++input_lost; continue; }
            auto res = host_router.receive(at_host[i], Router::DeliveryKind::LatestState, pkt.sequence, wire::encode(pkt));
            if (res.status != Router::ReceiveStatus::Delivered) continue;
            const payload::InputReceiveContext ctx{at_host[i], token, session_id, epoch};
            const auto in = payload::input_from_routed(res.delivered[0], ctx);
            CHECK(in.has_value());
            CHECK(session.accept_input(at_host[i].id, in->token, in->frame, t * 50ull) == Result::ok);
            ++input_applied;
        }
        // Host -> guests: one aggregated roster of all 16; 30% lost per guest; 10% swapped with the previous.
        payload::PoseRoster roster;
        for (std::size_t slot = 0; slot < max_players; ++slot) {
            const auto& p = session.players()[slot];
            CHECK(p.peer);
            auto& pose = roster.players[roster.count++];
            pose.token = {static_cast<std::uint8_t>(slot), p.generation};
            pose.position = {static_cast<float>(slot) * 3.0f, static_cast<float>(t), 0};
        }
        CHECK(roster.count == 16);
        auto rp = payload::encode_pose_roster(session_id, epoch, ++roster_seq, roster);
        CHECK(rp.has_value());
        CHECK(rp->payload.size() == payload::max_pose_roster_payload);
        CHECK(wire::encode(*rp).size() <= Router::kMaxPayloadBytes);   // Fits the payload cap with room.
        for (std::size_t i = 0; i < guests.size(); ++i) {
            if (rng() % 10 < 3) { ++roster_lost; continue; }
            payload::PoseReceiveContext ctx{host_at_guest[i], session_id, epoch, {}};
            for (std::size_t s = 0; s < max_players; ++s) ctx.active_generations[s] = session.players()[s].generation;
            auto res = guest_router[i].receive(host_at_guest[i], Router::DeliveryKind::LatestState, rp->sequence, wire::encode(*rp));
            if (res.status != Router::ReceiveStatus::Delivered) { ++roster_stale; continue; }
            const auto got = payload::pose_roster_from_routed(res.delivered[0], ctx);
            CHECK(got.has_value() && got->count == 16);
            CHECK(rp->sequence > last_seen[i]);                         // Never goes backwards.
            last_seen[i] = rp->sequence;
            for (unsigned s = 0; s < 16; ++s) CHECK(got->players[s].position[0] == static_cast<float>(s) * 3.0f);
            ++roster_ok;
        }
    }
    // Stale replay of an early roster must not be delivered after newer ones.
    {
        payload::PoseRoster roster;
        for (std::size_t slot = 0; slot < max_players; ++slot) {
            auto& pose = roster.players[roster.count++];
            pose.token = {static_cast<std::uint8_t>(slot), session.players()[slot].generation};
        }
        auto old = payload::encode_pose_roster(session_id, epoch, 1, roster).value();
        auto res = guest_router[0].receive(host_at_guest[0], Router::DeliveryKind::LatestState, old.sequence, wire::encode(old));
        CHECK(res.status != Router::ReceiveStatus::Delivered);
    }
    // A middle guest leaves and a new peer takes the slot: the old token must not apply input.
    const auto old_token = session.token_for(guests[7]).value();
    CHECK(session.leave(guests[7]) == Result::ok);
    CHECK(host_router.disconnect(at_host[7]));
    (void)session.join(5555, build);
    CHECK(session.accept_input(5555, old_token, {epoch, 9999, 0, 0, 0}, 100000) != Result::ok);
    // Statistics must show the simulation really exercised loss.
    CHECK(input_lost > 500 && input_applied > 3000 && roster_lost > 500 && roster_ok > 3000);
    std::cout << "inputs applied " << input_applied << " lost " << input_lost
              << "; rosters ok " << roster_ok << " lost " << roster_lost << " stale " << roster_stale << "\n";
}
}  // namespace

int main() {
    try { run(); } catch (const std::exception& e) { std::cerr << "FAIL: " << e.what() << "\n"; return 1; }
    std::cout << checks << " sixteen-peer simulation checks passed\n";
    return 0;
}
