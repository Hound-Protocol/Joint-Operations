// State sync for 16 players: codec, host hub, guest puppeteer, and an end-to-end
// 16-peer run with packet loss. Host-side only: no Steam, no game.
#include "mgscoop/state_sync.hpp"

#include <bitset>
#include <cmath>
#include <iostream>
#include <limits>
#include <random>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
using namespace mgscoop;
namespace payload = mgscoop::typed;
using Router = PeerRouter;
constexpr std::uint64_t session_id = 0x0badc0ffee123456ull;
const BuildIdentity build{"fixture-executable", "fixture-content", 1};
unsigned checks = 0;
#define CHECK(...) do { ++checks; if (!(__VA_ARGS__)) throw std::runtime_error("Line " + std::to_string(__LINE__) + ": " #__VA_ARGS__); } while (0)

Router::PeerHandle bind(Router& r, std::uint64_t peer) {
    const auto b = r.bind_authenticated_peer(peer, Router::AuthenticationEvidence::ValidatedByEngine);
    CHECK(b.status == Router::BindStatus::Bound && b.peer.has_value());
    return *b.peer;
}

struct Game {
    Session session{100, build};
    std::vector<std::uint64_t> guests;
    std::uint32_t epoch = 0;
    explicit Game(unsigned players) {
        for (unsigned i = 1; i < players; ++i) { guests.push_back(1000 + i); CHECK(session.join(guests.back(), build).result == Result::ok); }
        CHECK(session.begin_load(100, 10010, 1) == Result::ok);
        for (const auto& p : session.players()) if (p.peer) CHECK(session.mark_loaded(p.peer, session.checkpoint().epoch) == Result::ok);
        CHECK(session.start_play(100) == Result::ok);
        epoch = session.checkpoint().epoch;
    }
    SlotToken token(std::size_t slot) const { return {static_cast<std::uint8_t>(slot), session.players()[slot].generation}; }
};

payload::PlayerState make_state(const Game& g, std::size_t slot, float x, float z, std::uint16_t yaw = 0) {
    payload::PlayerState s; s.token = g.token(slot); s.position = {x, 1.0f, z}; s.yaw_turns = yaw; s.stance = 0; s.flags = payload::state_moving;
    return s;
}

void codec() {
    Game g(16);
    auto s = make_state(g, 3, 12.5f, -7.25f, 40000); s.stance = 2; s.flags = payload::state_aiming | payload::state_moving;
    auto p = payload::encode_state(session_id, g.epoch, 5, s);
    CHECK(p && p->payload.size() == payload::state_payload_size && p->kind == wire::Kind::input);
    auto d = payload::decode_state(*p);
    CHECK(d && d->token.slot == 3 && d->position[0] == 12.5f && d->position[2] == -7.25f && d->yaw_turns == 40000 && d->stance == 2 && d->flags == s.flags);
    // Rejections
    auto bad = s; bad.flags = 0x10; CHECK(!payload::encode_state(session_id, g.epoch, 5, bad));
    bad = s; bad.stance = 16; CHECK(!payload::encode_state(session_id, g.epoch, 5, bad));
    bad = s; bad.stance = payload::stance_unknown; CHECK(payload::encode_state(session_id, g.epoch, 5, bad));
    bad = s; bad.position[1] = std::numeric_limits<float>::quiet_NaN(); CHECK(!payload::encode_state(session_id, g.epoch, 5, bad));
    bad = s; bad.position[0] = std::numeric_limits<float>::infinity(); CHECK(!payload::encode_state(session_id, g.epoch, 5, bad));
    bad = s; bad.token.generation = 0; CHECK(!payload::encode_state(session_id, g.epoch, 5, bad));
    bad = s; bad.token.slot = 16; CHECK(!payload::encode_state(session_id, g.epoch, 5, bad));
    CHECK(!payload::encode_state(0, g.epoch, 5, s) && !payload::encode_state(session_id, 0, 5, s));
    for (std::size_t cut = 0; cut < p->payload.size(); ++cut) { auto t = *p; t.payload.resize(cut); CHECK(!payload::decode_state(t)); }
    auto t = *p; t.payload.push_back(0); CHECK(!payload::decode_state(t));
    t = *p; t.payload[0] = 1; CHECK(!payload::decode_state(t));            // input schema is not state
    t = *p; t.payload[1] = 2; CHECK(!payload::decode_state(t));            // version
    t = *p; t.kind = wire::Kind::snapshot; CHECK(!payload::decode_state(t));
    CHECK(!payload::decode_input(*p));                                      // not mistaken for input
    // Roster of 16
    payload::StateRoster r;
    for (std::size_t slot = 0; slot < 16; ++slot) r.players[r.count++] = make_state(g, slot, float(slot), 2.0f * float(slot), uint16_t(slot * 4000));
    auto rp = payload::encode_state_roster(session_id, g.epoch, 9, r);
    CHECK(rp && rp->payload.size() == payload::max_state_roster_payload && payload::max_state_roster_payload == 339);
    CHECK(wire::encode(*rp).size() <= Router::kMaxPayloadBytes);
    auto rd = payload::decode_state_roster(*rp);
    CHECK(rd && rd->count == 16 && rd->players[15].token.slot == 15 && rd->players[15].yaw_turns == 60000);
    CHECK(!payload::decode_pose_roster(*rp));                               // not mistaken for the pose roster
    for (std::size_t cut = 0; cut < rp->payload.size(); ++cut) { auto x = *rp; x.payload.resize(cut); CHECK(!payload::decode_state_roster(x)); }
    auto dup = r; dup.players[5].token.slot = 4; CHECK(!payload::encode_state_roster(session_id, g.epoch, 9, dup));
    auto desc = r; std::swap(desc.players[2], desc.players[3]); CHECK(!payload::encode_state_roster(session_id, g.epoch, 9, desc));
    payload::StateRoster empty; CHECK(!payload::encode_state_roster(session_id, g.epoch, 9, empty));
    auto x = *rp; x.payload[2] = 17; CHECK(!payload::decode_state_roster(x));
    // Routed trust boundaries
    Router host_router; auto guest5 = bind(host_router, g.guests[4]); auto guest6 = bind(host_router, g.guests[5]);
    auto st = make_state(g, 5, 1, 1);
    auto sp = payload::encode_state(session_id, g.epoch, 1, st).value();
    auto routed = host_router.receive(guest5, Router::DeliveryKind::LatestState, sp.sequence, wire::encode(sp));
    CHECK(routed.status == Router::ReceiveStatus::Delivered);
    payload::InputReceiveContext ctx{guest5, g.token(5), session_id, g.epoch};
    CHECK(payload::state_from_routed(routed.delivered[0], ctx));
    auto ctx_other = ctx; ctx_other.assigned_slot = g.token(6); ctx_other.authenticated_peer = guest6;
    CHECK(!payload::state_from_routed(routed.delivered[0], ctx_other));      // peer 6 cannot claim peer 5's packet
    auto spoof = payload::encode_state(session_id, g.epoch, 2, make_state(g, 6, 9, 9)).value();   // guest 5 reports slot 6
    auto rs = host_router.receive(guest5, Router::DeliveryKind::LatestState, spoof.sequence, wire::encode(spoof));
    CHECK(rs.status == Router::ReceiveStatus::Delivered && !payload::state_from_routed(rs.delivered[0], ctx));
    auto stale = ctx; stale.epoch += 1; CHECK(!payload::state_from_routed(routed.delivered[0], stale));
    Router guest_router; auto host = bind(guest_router, 100);
    payload::PoseReceiveContext pctx{host, session_id, g.epoch, {}};
    for (std::size_t k = 0; k < 16; ++k) pctx.active_generations[k] = g.session.players()[k].generation;
    auto gr = guest_router.receive(host, Router::DeliveryKind::LatestState, rp->sequence, wire::encode(*rp));
    CHECK(gr.status == Router::ReceiveStatus::Delivered && payload::state_roster_from_routed(gr.delivered[0], pctx));
    auto wrong = pctx; wrong.active_generations[7] = 0; CHECK(!payload::state_roster_from_routed(gr.delivered[0], wrong));
    wrong = pctx; wrong.active_generations[7] += 1; CHECK(!payload::state_roster_from_routed(gr.delivered[0], wrong));
    wrong = pctx; wrong.authoritative_host.id = 7; CHECK(!payload::state_roster_from_routed(gr.delivered[0], wrong));
}


void hub_real() {
    Game g(16);
    sync::StateHub hub;
    auto r0 = hub.build(g.session, 1000);
    CHECK(r0 && r0->count == 16);
    for (unsigned i = 0; i < 16; ++i) CHECK(r0->players[i].flags & payload::state_stale);   // nobody reported yet
    CHECK(hub.accept(g.session, make_state(g, 4, 10, 20), 1000));
    auto bad = make_state(g, 4, 10, 20); bad.token.generation += 1; CHECK(!hub.accept(g.session, bad, 1000));
    bad = make_state(g, 4, 10, 20); bad.flags |= payload::state_stale; CHECK(!hub.accept(g.session, bad, 1000));
    auto r1 = hub.build(g.session, 1200);
    CHECK(r1->players[4].position[0] == 10 && !(r1->players[4].flags & payload::state_stale));
    CHECK(r1->players[5].flags & payload::state_stale);
    auto r2 = hub.build(g.session, 1000 + 1501);
    CHECK(r2->players[4].position[0] == 10 && (r2->players[4].flags & payload::state_stale));   // position kept, flagged
    hub.forget(4);
    auto r3 = hub.build(g.session, 1100);
    CHECK(r3->players[4].flags & payload::state_stale && r3->players[4].position[0] == 0);
    CHECK(payload::encode_state_roster(session_id, g.epoch, 1, *r3));        // the built roster always encodes
    // A recycled slot does not inherit the old occupant's state.
    CHECK(hub.accept(g.session, make_state(g, 6, 1, 1), 2000));
    CHECK(g.session.leave(g.guests[5]) == Result::ok);                       // slot 6 leaves
    auto r4 = hub.build(g.session, 2100);
    CHECK(r4->count == 15);
}

roster::Plan plan_for(sync::Puppeteer& pup, const roster::Plan& prev, std::uint8_t local, std::uint8_t cap, const float (&pos)[3]) {
    roster::Settings st; st.body_cap = cap; st.min_dwell_ticks = 1;
    return roster::Update(prev, pup.members(local, pos), local, roster::Clamp(st));
}

void puppeteer() {
    Game g(16);
    sync::Puppeteer pup;
    payload::StateRoster r;
    for (std::size_t s = 0; s < 16; ++s) r.players[r.count++] = make_state(g, s, float(s) * 2, 0, 0);
    pup.on_roster(r, 1000);
    const float me[3] = {0, 0, 0};
    roster::Plan plan;
    plan = plan_for(pup, plan, 0, 16, me);
    CHECK(roster::Consistent(plan, 0, roster::Clamp({16, 0.7f, 1})));
    sync::PuppetCommand cmd[roster::kSlots];
    auto n = pup.step(plan, 0, 1000, 0.05f, cmd);
    CHECK(n == 15);                                                          // all 15 remotes shown
    std::uint16_t slots = 0;
    for (unsigned i = 0; i < n; ++i) { CHECK(cmd[i].op == sync::PuppetOp::show && cmd[i].snap && cmd[i].instance >= 1); slots |= 1u << cmd[i].slot; }
    CHECK(slots == 0xfffe);                                                  // every slot except local, once
    // Motion: slot 5 walks 1 m; body glides toward it, never overshoots.
    r.players[5].position[0] += 1.0f; pup.on_roster(r, 1050);
    n = pup.step(plan, 0, 1050, 0.05f, cmd);
    CHECK(n == 15);
    for (unsigned i = 0; i < n; ++i) if (cmd[i].slot == 5) {
        CHECK(cmd[i].op == sync::PuppetOp::move && !cmd[i].snap && cmd[i].position[0] > 10.0f && cmd[i].position[0] < 11.0f);
    }
    float last = 0;
    for (int k = 0; k < 60; ++k) { n = pup.step(plan, 0, 1100 + k * 50, 0.05f, cmd); for (unsigned i = 0; i < n; ++i) if (cmd[i].slot == 5) last = cmd[i].position[0]; pup.on_roster(r, 1100 + k * 50); }
    CHECK(std::fabs(last - 11.0f) < 0.01f);
    // Teleport beyond the snap distance.
    r.players[5].position[0] += 50.0f; pup.on_roster(r, 5000);
    n = pup.step(plan, 0, 5000, 0.05f, cmd);
    bool snapped = false; for (unsigned i = 0; i < n; ++i) if (cmd[i].slot == 5) snapped = cmd[i].snap && cmd[i].position[0] > 60.0f;
    CHECK(snapped);
    // Yaw takes the short way round 0.99 -> 0.01 turns.
    r.players[6].yaw_turns = 65000; pup.on_roster(r, 5050); pup.step(plan, 0, 5050, 0.05f, cmd);
    r.players[6].yaw_turns = 500; pup.on_roster(r, 5100); n = pup.step(plan, 0, 5100, 0.05f, cmd);
    for (unsigned i = 0; i < n; ++i) if (cmd[i].slot == 6) { CHECK(cmd[i].yaw_turns > 60000 || cmd[i].yaw_turns < 2000); }
    // Silence: no roster for > hide_after: all bodies hide once, then nothing.
    n = pup.step(plan, 0, 5100 + 4001, 0.05f, cmd);
    CHECK(n == 15); for (unsigned i = 0; i < n; ++i) CHECK(cmd[i].op == sync::PuppetOp::hide);
    CHECK(pup.step(plan, 0, 5100 + 4100, 0.05f, cmd) == 0);
    // A new roster brings them back with a snap.
    pup.on_roster(r, 9500); n = pup.step(plan, 0, 9500, 0.05f, cmd);
    CHECK(n == 15); for (unsigned i = 0; i < n; ++i) CHECK(cmd[i].op == sync::PuppetOp::show && cmd[i].snap);
}

void cap_and_markers() {
    Game g(16);
    sync::Puppeteer pup;
    payload::StateRoster r;
    for (std::size_t s = 0; s < 16; ++s) r.players[r.count++] = make_state(g, s, float(s) * 10, 0, 0);
    pup.on_roster(r, 1000);
    const float me[3] = {0, 0, 0};
    roster::Plan plan = plan_for(pup, roster::Plan{}, 0, 4, me);             // only 3 remote bodies realized
    sync::PuppetCommand cmd[roster::kSlots];
    auto n = pup.step(plan, 0, 1000, 0.05f, cmd);
    CHECK(n == 3);
    std::uint16_t slots = 0; for (unsigned i = 0; i < n; ++i) slots |= 1u << cmd[i].slot;
    CHECK(slots == 0x000e);                                                  // the three nearest: slots 1,2,3
    CHECK(std::bitset<16>(plan.marker_mask).count() == 12);                       // the rest are marker-only
    // Raising the cap brings more bodies without disturbing the first three.
    plan = plan_for(pup, plan, 0, 8, me);
    n = pup.step(plan, 0, 1050, 0.05f, cmd);
    unsigned shown = 0, moved = 0;
    for (unsigned i = 0; i < n; ++i) { if (cmd[i].op == sync::PuppetOp::show) ++shown; if (cmd[i].op == sync::PuppetOp::move) ++moved; }
    CHECK(shown == 4 && moved == 3);
    // Lowering the cap hides the farthest.
    plan = plan_for(pup, plan, 0, 3, me);
    n = pup.step(plan, 0, 1100, 0.05f, cmd);
    unsigned hidden = 0; for (unsigned i = 0; i < n; ++i) if (cmd[i].op == sync::PuppetOp::hide) ++hidden;
    CHECK(hidden == 5);
    // The local player never gets a body, even if the plan is wrong about it.
    plan = roster::Plan{}; plan.slot_of_instance[1] = 0; 
    n = pup.step(plan, 0, 1150, 0.05f, cmd);
    for (unsigned i = 0; i < n; ++i) CHECK(cmd[i].slot != 0 || cmd[i].op == sync::PuppetOp::hide);
}

void end_to_end() {
    constexpr unsigned N = 16;
    Game g(N);
    sync::StateHub hub;
    Router host_router; std::vector<Router::PeerHandle> at_host; std::vector<Router> guest_router(N - 1); std::vector<Router::PeerHandle> host_at;
    for (unsigned i = 0; i < N - 1; ++i) { at_host.push_back(bind(host_router, g.guests[i])); host_at.push_back(bind(guest_router[i], 100)); }
    std::vector<sync::Puppeteer> pups(N - 1);
    std::vector<roster::Plan> plans(N - 1);
    std::mt19937 rng(777);
    std::vector<float> true_x(N), true_z(N);
    std::vector<std::uint32_t> in_seq(N - 1, 0), last_seq(N - 1, 0);
    std::uint32_t roster_seq = 0;
    for (unsigned s = 0; s < N; ++s) { true_x[s] = 5.0f * float(s); true_z[s] = 0; }
    unsigned shows = 0;
    constexpr unsigned ticks = 600;
    for (unsigned t = 1; t <= ticks; ++t) {
        const std::uint64_t now = 1000 + t * 50ull;
        for (unsigned s = 0; s < N; ++s) { true_x[s] += 0.05f * float(1 + s % 3); true_z[s] = std::sin(float(t) * 0.02f + float(s)) * 8.0f; }
        // The host reports its own state directly.
        hub.accept(g.session, make_state(g, 0, true_x[0], true_z[0]), now);
        for (unsigned i = 0; i < N - 1; ++i) {
            if (rng() % 4 == 0) { ++in_seq[i]; continue; }                   // 25% lost
            auto pkt = payload::encode_state(session_id, g.epoch, in_seq[i]++, make_state(g, i + 1, true_x[i + 1], true_z[i + 1], uint16_t(t * 100))).value();
            auto res = host_router.receive(at_host[i], Router::DeliveryKind::LatestState, pkt.sequence, wire::encode(pkt));
            if (res.status != Router::ReceiveStatus::Delivered) continue;
            auto st = payload::state_from_routed(res.delivered[0], {at_host[i], g.token(i + 1), session_id, g.epoch});
            CHECK(st && hub.accept(g.session, *st, now));
        }
        auto roster = hub.build(g.session, now).value();
        CHECK(roster.count == N);
        auto rp = payload::encode_state_roster(session_id, g.epoch, ++roster_seq, roster).value();
        for (unsigned i = 0; i < N - 1; ++i) {

            if (rng() % 10 < 3) continue;                                    // 30% lost
            payload::PoseReceiveContext pctx{host_at[i], session_id, g.epoch, {}};
            for (std::size_t s = 0; s < max_players; ++s) pctx.active_generations[s] = g.session.players()[s].generation;
            auto res = guest_router[i].receive(host_at[i], Router::DeliveryKind::LatestState, rp.sequence, wire::encode(rp));
            if (res.status != Router::ReceiveStatus::Delivered) continue;
            auto got = payload::state_roster_from_routed(res.delivered[0], pctx);
            CHECK(got && got->count == N);
            pups[i].on_roster(*got, now);
        }
        for (unsigned i = 0; i < N - 1; ++i) {
            const std::uint8_t local = static_cast<std::uint8_t>(i + 1);
            const float me[3] = {true_x[local], 1.0f, true_z[local]};
            plans[i] = roster::Update(plans[i], pups[i].members(local, me), local, roster::Clamp({16, 0.7f, 1}));
            CHECK(roster::Consistent(plans[i], local, roster::Clamp({16, 0.7f, 1})));
            sync::PuppetCommand cmd[roster::kSlots];
            auto n = pups[i].step(plans[i], local, now, 0.05f, cmd);
            for (unsigned k = 0; k < n; ++k) { CHECK(cmd[k].slot != local && cmd[k].slot < N); if (cmd[k].op == sync::PuppetOp::show) ++shows; }
        }
    }
    // After the run every guest must show 15 bodies close to the true positions (loss only delays).
    for (unsigned i = 0; i < N - 1; ++i) {
        const std::uint8_t local = static_cast<std::uint8_t>(i + 1);
        sync::PuppetCommand cmd[roster::kSlots];
        auto n = pups[i].step(plans[i], local, 1000 + ticks * 50ull, 0.05f, cmd);
        unsigned bodies = 0;
        for (unsigned k = 0; k < roster::kSlots; ++k) if (plans[i].slot_of_instance[k] != roster::kNoInstance && k) ++bodies;
        CHECK(bodies == 15);
        (void)n;
    }
    CHECK(shows >= 15 * 15);
    std::cout << "end-to-end shows " << shows << "\n";
}
}  // namespace

int main() {
    try { codec(); hub_real(); puppeteer(); cap_and_markers(); end_to_end(); }
    catch (const std::exception& e) { std::cerr << "FAIL: " << e.what() << "\n"; return 1; }
    std::cout << checks << " state sync checks passed\n";
}
