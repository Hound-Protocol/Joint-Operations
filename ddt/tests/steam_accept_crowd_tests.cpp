// Steam accept policy with a crowd of guests (16 players). Pure policy: no Steam, no sockets.
#include <cstdio>
#include <cstdlib>

#include "mgscoop/steam_transport.hpp"

namespace lab = mgscoop::lab;
namespace {
unsigned checks = 0;
void Check(bool ok, const char* what) {
    ++checks;
    if (!ok) { std::fprintf(stderr, "failed check %u: %s\n", checks, what); std::exit(1); }
}
constexpr std::uint64_t kHost = 0x0110000100010000ull;

void Crowd() {
    using P = lab::SteamAcceptPolicy;
    using D = P::Decision;
    static P p;
    p.Reset(kHost);
    std::uint64_t t = 500000;
    const std::uint64_t base = 0x0110000100030000ull;
    p.SetPeer(base + 1, t);                                   // the first guest, as before
    for (std::uint64_t i = 2; i <= 15; ++i) Check(p.AddCrowdPeer(base + i, t), "crowd peer added");
    Check(p.crowd_peers() == 14 && !p.AddCrowdPeer(base + 16, t), "14 extra guests, the 16th refused");
    Check(!p.AddCrowdPeer(kHost, t) && !p.AddCrowdPeer(0, t), "self and zero refused");
    for (std::uint64_t i = 1; i <= 15; ++i) {
        Check(p.OnRequest(base + i, false, t) == D::known_peer, "crowd guest is known");
        Check(p.CheckKnown(base + i, false, t) == D::known_peer, "crowd guest is known (poll)");
        Check(p.Accepted(base + i), "crowd guest accepted");
    }
    Check(p.non_peer() == 0, "crowd guests are not non-peers");
    Check(p.OnRequest(base + 99, false, t) == D::not_accepting, "a stranger is still gated");
    Check(p.OnRequest(base + 99, true, t) == D::accept, "a stranger is accepted when accepting");
    std::uint64_t ids[32]{}; lab::KnownKind kinds[32]{};
    const unsigned due = p.DuePolls(t + 1000, false, ids, kinds, 32);
    unsigned seen = 0;
    for (unsigned i = 0; i < due; ++i) if (ids[i] > base && ids[i] <= base + 15) ++seen;
    Check(seen == 15, "all 15 guests polled");
    t += P::kFormerPeerIdleMs - 1000;
    for (std::uint64_t i = 1; i <= 15; ++i) if (i != 7) p.OnMessage(base + i, true, t);
    std::uint64_t expired = 0;
    Check(!p.NextExpired(t, expired), "nobody expired yet");
    t += 1500;
    Check(p.NextExpired(t, expired) && expired == base + 7, "only the silent guest expires");
    Check(!p.IsCrowdPeer(base + 7) && p.crowd_peers() == 13, "and it left the crowd");
    p.RemoveCrowdPeer(base + 3);
    Check(p.crowd_peers() == 12 && p.OnRequest(base + 3, false, t) == D::not_accepting, "a removed guest is a stranger again");
    Check(p.AddCrowdPeer(base + 40, t) && p.IsCrowdPeer(base + 40), "freed seat reused");
}

// With no crowd guests the policy must behave exactly as before.
void SingleUnchanged() {
    using P = lab::SteamAcceptPolicy;
    using D = P::Decision;
    static P p;
    p.Reset(kHost);
    const std::uint64_t g1 = 0x0110000100040001ull, g2 = 0x0110000100040002ull;
    std::uint64_t t = 1000;
    p.SetPeer(g1, t);
    Check(p.crowd_peers() == 0 && !p.IsCrowdPeer(g1), "no crowd by default");
    Check(p.OnRequest(g1, false, t) == D::known_peer, "peer known");
    Check(p.OnRequest(g2, false, t) == D::not_accepting, "a second identity is not a peer");
    p.SetPeer(g2, t + 10);                                    // the old peer becomes last_peer, as before
    Check(p.peer() == g2 && p.last_peer() == g1, "peer swap unchanged");
    std::uint64_t expired = 0;
    Check(p.NextExpired(t + P::kFormerPeerIdleMs + 20, expired) && expired == g1, "former peer closes after idle");
}
}  // namespace

int main() {
    Crowd();
    SingleUnchanged();
    std::printf("steam_accept_crowd_tests: %u checks passed\n", checks);
    return 0;
}
