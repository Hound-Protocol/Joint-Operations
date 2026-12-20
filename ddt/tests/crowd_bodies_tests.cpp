// Crowd body lifecycle against a fake engine. Pure: no Windows, no game memory.
#include "mgscoop/crowd_bodies.hpp"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

using mgscoop::crowd_bodies::Armer;
using mgscoop::crowd_bodies::Ops;
using mgscoop::crowd_bodies::Phase;
using mgscoop::crowd_bodies::kArmTimeoutMs;
using mgscoop::crowd_bodies::kMaxInstances;

using mgscoop::sync::PuppetCommand;
using mgscoop::sync::PuppetOp;

namespace {
unsigned checks = 0;
#define CHECK(c) do { ++checks; if (!(c)) { std::fprintf(stderr, "failed check %u (line %d): %s\n", checks, __LINE__, #c); std::exit(1); } } while (0)

struct Engine {
    // Fake engine: an instance becomes ready realize_delay_ms after its bits were first set.
    std::uint64_t now = 0, realize_delay_ms = 400;
    bool bits[kMaxInstances]{};
    std::uint64_t bits_at[kMaxInstances]{};
    float slot[kMaxInstances][4]{};
    float placed[kMaxInstances][3]{};
    unsigned snap_calls[kMaxInstances]{}; bool first_apply_snapped[kMaxInstances]{};
    unsigned or_calls[kMaxInstances]{}, clear_calls[kMaxInstances]{}, apply_calls[kMaxInstances]{}, slot_calls[kMaxInstances]{};
    unsigned effects_this_tick[kMaxInstances]{}, max_effects_per_tick = 0;
    const char* refuse_or = nullptr; const char* refuse_clear = nullptr; const char* refuse_apply = nullptr; const char* refuse_slot = nullptr;
    bool never_ready = false;
    std::vector<std::string> logs;
    void BeginTick(std::uint64_t t) { now = t; for (auto& e : effects_this_tick) e = 0; }
    void EndTick() { for (auto e : effects_this_tick) if (e > max_effects_per_tick) max_effects_per_tick = e; }
};
const char* OrBits(void* c, std::uint32_t i) noexcept {
    auto* e = static_cast<Engine*>(c);
    ++e->effects_this_tick[i]; ++e->or_calls[i];
    if (e->refuse_or) return e->refuse_or;
    if (!e->bits[i]) { e->bits[i] = true; e->bits_at[i] = e->now; }
    return nullptr;
}
const char* ClearBits(void* c, std::uint32_t i) noexcept {
    auto* e = static_cast<Engine*>(c);
    ++e->effects_this_tick[i]; ++e->clear_calls[i];
    if (e->refuse_clear) return e->refuse_clear;
    e->bits[i] = false;
    return nullptr;
}
const char* WriteSlot(void* c, std::uint32_t i, const float (&p)[4]) noexcept {
    auto* e = static_cast<Engine*>(c);
    ++e->effects_this_tick[i]; ++e->slot_calls[i];
    if (e->refuse_slot) return e->refuse_slot;
    for (int k = 0; k < 4; ++k) e->slot[i][k] = p[k];
    return nullptr;
}
const char* Apply(void* c, const PuppetCommand& cmd) noexcept {
    auto* e = static_cast<Engine*>(c);
    ++e->effects_this_tick[cmd.instance]; ++e->apply_calls[cmd.instance];
    if (e->refuse_apply) return e->refuse_apply;
    if (e->apply_calls[cmd.instance] == 1) e->first_apply_snapped[cmd.instance] = cmd.snap;
    if (cmd.snap) ++e->snap_calls[cmd.instance];
    for (int k = 0; k < 3; ++k) e->placed[cmd.instance][k] = cmd.position[k];
    return nullptr;
}
bool Ready(void* c, std::uint32_t i) noexcept {
    auto* e = static_cast<Engine*>(c);
    return !e->never_ready && e->bits[i] && e->now - e->bits_at[i] >= e->realize_delay_ms;
}
void Log(void* c, const char* line) noexcept { static_cast<Engine*>(c)->logs.push_back(line); }

Ops MakeOps(Engine& e) { Ops o; o.ctx = &e; o.or_bits = &OrBits; o.clear_bits = &ClearBits; o.write_slot = &WriteSlot; o.apply = &Apply; o.ready = &Ready; o.log = &Log; return o; }
PuppetCommand Cmd(PuppetOp op, unsigned instance, float x) { PuppetCommand c; c.op = op; c.instance = static_cast<std::uint8_t>(instance); c.position[0] = x; c.position[1] = 1; c.position[2] = 2; return c; }

// Runs ticks of 50 ms; `cmds` is given on every tick (a steady stream, like the puppeteer's move per frame).
void Run(Armer& a, Engine& e, const Ops& ops, std::uint64_t& t, std::uint64_t ms, const std::vector<PuppetCommand>& cmds) {
    for (std::uint64_t end = t + ms; t < end; t += 50) { e.BeginTick(t); a.Tick(ops, cmds.data(), cmds.size(), t); e.EndTick(); }
}

void happy_path() {
    Engine e; Armer a(2); const Ops ops = MakeOps(e); std::uint64_t t = 1000;
    Run(a, e, ops, t, 50, {Cmd(PuppetOp::show, 2, 10.f)});
    CHECK(e.slot_calls[2] == 1 && e.or_calls[2] == 1 && e.bits[2]);                  // slot written BEFORE the bits are set
    CHECK(e.slot[2][0] == 10.f && e.slot[2][1] == 1.f && e.slot[2][2] == 2.f);
    CHECK(a.stats(2).phase == Phase::arming && e.apply_calls[2] == 0);                // nothing placed while the body is not ready
    Run(a, e, ops, t, 300, {Cmd(PuppetOp::move, 2, 11.f)});
    CHECK(e.apply_calls[2] == 0);                                                      // still not ready (400 ms engine delay)
    Run(a, e, ops, t, 400, {Cmd(PuppetOp::move, 2, 12.f)});
    CHECK(a.stats(2).phase == Phase::live && e.apply_calls[2] > 0 && e.placed[2][0] == 12.f);
    CHECK(a.stats(2).arms == 1 && a.stats(2).parks == 0);
    CHECK(e.or_calls[2] <= 3);                                                         // no bit spam while arming
    CHECK(e.max_effects_per_tick <= 2);                                                // one write sequence (slot + bits) per instance per tick
    // untouched instances stay untouched
    CHECK(e.or_calls[3] == 0 && e.slot_calls[3] == 0 && e.apply_calls[3] == 0);
}

void first_placement_is_a_teleport() {
    Engine e; Armer a(2); const Ops ops = MakeOps(e); std::uint64_t t = 0;
    // The request stream is plain moves (snap=false) from the start, as the puppeteer sends it.
    Run(a, e, ops, t, 1500, {Cmd(PuppetOp::move, 2, 5.f)});
    CHECK(e.apply_calls[2] > 3 && e.snap_calls[2] == 1 && e.first_apply_snapped[2]);   // exactly the first placement teleports
    // After a park and re-arm the first placement teleports again.
    Run(a, e, ops, t, 100, {Cmd(PuppetOp::hide, 2, 0.f)});
    Run(a, e, ops, t, 3500, {Cmd(PuppetOp::move, 2, 6.f)});
    CHECK(e.snap_calls[2] == 2);
}

void park_and_cooldown() {
    Engine e; Armer a(2); const Ops ops = MakeOps(e); std::uint64_t t = 0;
    Run(a, e, ops, t, 1500, {Cmd(PuppetOp::show, 2, 1.f)});
    CHECK(a.stats(2).phase == Phase::live);
    Run(a, e, ops, t, 100, {Cmd(PuppetOp::hide, 2, 0.f)});
    CHECK(!e.bits[2] && a.stats(2).phase == Phase::parked && a.stats(2).parks == 1);
    const unsigned applies = e.apply_calls[2];
    Run(a, e, ops, t, 200, {});                                          // no commands: stays parked, nothing written
    CHECK(e.apply_calls[2] == applies && !e.bits[2]);
    // asked to show again inside the cooldown: must wait
    const unsigned arms_before = a.stats(2).arms;
    Run(a, e, ops, t, 1000, {Cmd(PuppetOp::show, 2, 2.f)});
    CHECK(a.stats(2).arms == arms_before && !e.bits[2]);                 // cooldown (3 s) not over yet
    Run(a, e, ops, t, 3000, {Cmd(PuppetOp::move, 2, 2.f)});
    CHECK(a.stats(2).arms == arms_before + 1 && e.bits[2]);              // re-armed after the cooldown
    Run(a, e, ops, t, 1000, {Cmd(PuppetOp::move, 2, 3.f)});
    CHECK(a.stats(2).phase == Phase::live && e.placed[2][0] == 3.f);
}

void refusals_back_off() {
    Engine e; Armer a(2); const Ops ops = MakeOps(e); std::uint64_t t = 0;
    e.refuse_or = "alignment";
    Run(a, e, ops, t, 1000, {Cmd(PuppetOp::show, 2, 1.f)});
    CHECK(e.or_calls[2] >= 1 && e.or_calls[2] <= 3);                      // 500 ms backoff, not a retry every tick
    CHECK(a.stats(2).refusals == e.or_calls[2] && a.stats(2).phase == Phase::parked && !e.bits[2]);
    Run(a, e, ops, t, 20000, {Cmd(PuppetOp::show, 2, 1.f)});
    CHECK(e.or_calls[2] <= 20);                                           // long backoff after repeated refusals
    CHECK(e.logs.size() <= 8);                                            // the log is capped
    e.refuse_or = nullptr;
    Run(a, e, ops, t, 8000, {Cmd(PuppetOp::move, 2, 1.f)});
    CHECK(a.stats(2).phase == Phase::live);                               // it recovers once the engine accepts
    // a refused slot write never sets the bits
    Engine e2; Armer a2(2); const Ops o2 = MakeOps(e2); std::uint64_t t2 = 0;
    e2.refuse_slot = "fault";
    Run(a2, e2, o2, t2, 3000, {Cmd(PuppetOp::show, 3, 1.f)});
    CHECK(e2.or_calls[3] == 0 && !e2.bits[3]);
    // a refused clear keeps the bit and retries later (the body is still shown: be honest about it)
    Engine e3; Armer a3(2); const Ops o3 = MakeOps(e3); std::uint64_t t3 = 0;
    Run(a3, e3, o3, t3, 1500, {Cmd(PuppetOp::show, 2, 1.f)});
    e3.refuse_clear = "fault";
    Run(a3, e3, o3, t3, 2000, {Cmd(PuppetOp::hide, 2, 0.f)});
    CHECK(e3.bits[2] && a3.stats(2).parks == 0 && a3.stats(2).refusals >= 1);
    e3.refuse_clear = nullptr;
    Run(a3, e3, o3, t3, 2000, {Cmd(PuppetOp::hide, 2, 0.f)});
    CHECK(!e3.bits[2] && a3.stats(2).parks == 1);
}

void never_ready_is_abandoned() {
    Engine e; Armer a(2); const Ops ops = MakeOps(e); std::uint64_t t = 0;
    e.never_ready = true;
    Run(a, e, ops, t, kArmTimeoutMs - 500, {Cmd(PuppetOp::show, 2, 1.f)});
    CHECK(a.stats(2).phase == Phase::arming && e.apply_calls[2] == 0);
    CHECK(e.or_calls[2] >= 20 && e.or_calls[2] <= 40);                    // re-asserted about once a second, not every tick
    Run(a, e, ops, t, 2000, {Cmd(PuppetOp::show, 2, 1.f)});
    CHECK(a.stats(2).phase == Phase::abandoned && !e.bits[2] && a.stats(2).abandoned == 1);
    const unsigned or_calls = e.or_calls[2];
    Run(a, e, ops, t, 5000, {Cmd(PuppetOp::show, 2, 1.f)});
    CHECK(e.or_calls[2] == or_calls);                                      // abandoned means quiet while it is still wanted
    Run(a, e, ops, t, 200, {Cmd(PuppetOp::hide, 2, 0.f)});                 // asking to hide forgives it
    CHECK(a.stats(2).phase == Phase::parked);
}

void engine_drops_a_live_body() {
    Engine e; Armer a(2); const Ops ops = MakeOps(e); std::uint64_t t = 0;
    Run(a, e, ops, t, 1500, {Cmd(PuppetOp::show, 2, 1.f)});
    CHECK(a.stats(2).phase == Phase::live);
    e.never_ready = true;                                                  // e.g. the realizer unrealized it
    const unsigned applies = e.apply_calls[2];
    Run(a, e, ops, t, 200, {Cmd(PuppetOp::move, 2, 1.f)});
    CHECK(a.stats(2).phase == Phase::arming && e.apply_calls[2] == applies);   // no placement into an unrealized body
    e.never_ready = false; e.bits[2] = true; e.bits_at[2] = 0;
    Run(a, e, ops, t, 500, {Cmd(PuppetOp::move, 2, 4.f)});
    CHECK(a.stats(2).phase == Phase::live && e.placed[2][0] == 4.f);
}

void scope_and_reset() {
    Engine e; Armer a(2); const Ops ops = MakeOps(e); std::uint64_t t = 0;
    Run(a, e, ops, t, 2000, {Cmd(PuppetOp::show, 0, 1.f), Cmd(PuppetOp::show, 1, 1.f), Cmd(PuppetOp::show, 99, 1.f)});
    CHECK(e.or_calls[0] == 0 && e.or_calls[1] == 0 && e.slot_calls[0] == 0 && e.slot_calls[1] == 0);   // below first_instance: not ours
    Run(a, e, ops, t, 2000, {Cmd(PuppetOp::show, 2, 1.f), Cmd(PuppetOp::show, 3, 9.f)});
    CHECK(a.stats(2).phase == Phase::live && a.stats(3).phase == Phase::live && e.placed[3][0] == 9.f);
    const unsigned clears = e.clear_calls[2];
    a.Reset();
    CHECK(e.clear_calls[2] == clears && e.bits[2]);                        // Reset writes nothing
    CHECK(a.stats(2).phase == Phase::parked && a.stats(2).arms == 0);
    Run(a, e, ops, t, 100, {});
    CHECK(e.clear_calls[2] == clears);                                      // and does not later try to park what it forgot
    // ParkAll clears what it set
    Engine f; Armer b(2); const Ops of = MakeOps(f); std::uint64_t u = 0;
    Run(b, f, of, u, 2000, {Cmd(PuppetOp::show, 2, 1.f), Cmd(PuppetOp::show, 3, 1.f)});
    b.ParkAll(of);
    CHECK(!f.bits[2] && !f.bits[3] && b.stats(2).parks == 1 && b.stats(3).parks == 1);
    b.ParkAll(of);
    CHECK(f.clear_calls[2] == 1);                                           // idempotent
    // Unwired ops: does nothing and does not crash
    Armer c(2); Ops none{}; const PuppetCommand cm = Cmd(PuppetOp::show, 2, 1.f); c.Tick(none, &cm, 1, 100);
    CHECK(c.stats(2).phase == Phase::parked);
    c.Tick(of, nullptr, 0, 200);
}

void sixteen_instances_stress() {
    Engine e; Armer a(2); const Ops ops = MakeOps(e); std::uint64_t t = 0;
    std::vector<PuppetCommand> all; for (unsigned i = 2; i < 16; ++i) all.push_back(Cmd(PuppetOp::show, i, float(i)));
    Run(a, e, ops, t, 3000, all);
    for (unsigned i = 2; i < 16; ++i) CHECK(a.stats(i).phase == Phase::live && e.placed[i][0] == float(i));
    CHECK(e.max_effects_per_tick <= 2);
    // everyone leaves, then half return: only the returning ones re-arm
    std::vector<PuppetCommand> hide; for (unsigned i = 2; i < 16; ++i) hide.push_back(Cmd(PuppetOp::hide, i, 0));
    Run(a, e, ops, t, 200, hide);
    for (unsigned i = 2; i < 16; ++i) CHECK(!e.bits[i] && a.stats(i).parks == 1);
    std::vector<PuppetCommand> back; for (unsigned i = 2; i < 16; i += 2) back.push_back(Cmd(PuppetOp::show, i, float(i)));
    Run(a, e, ops, t, 6000, back);
    for (unsigned i = 2; i < 16; ++i) CHECK((i % 2 == 0) == e.bits[i]);
}
}  // namespace

int main() {
    happy_path(); first_placement_is_a_teleport(); park_and_cooldown(); refusals_back_off(); never_ready_is_abandoned();
    engine_drops_a_live_body(); scope_and_reset(); sixteen_instances_stress();
    std::printf("%u crowd body checks passed\n", checks);
    return 0;
}
