// Player census (lab.ini debug_player_census=1; docs/player-census.md): partner_player::ReadPlayerCensus and
// FormatPlayerCensus against a synthetic player object laid out in this process. No game, no game call. Checks that the
// census reads the same fields as ReadState for 16 entries (4 when only 4 are readable), that it works at any manager count (ReadState refuses
// unless the count is 2), that the online bit, the sync object, a wrong vtable and an absent player refuse, that
// unreadable arrays and an unreadable Q block degrade without a refusal, and that it never writes.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include "mgscoop/partner_player.hpp"
#include "partner_player_contract.hpp"

namespace {
namespace pp = mgscoop::partner_player;
namespace c = mgscoop::partner_player_contract;
unsigned checks = 0;
void Check(bool value, const char* what) {
    ++checks;
    if (!value) { std::fprintf(stderr, "failed check %u: %s\n", checks, what); std::exit(1); }
}
template <class T>
void Put(unsigned char* object, std::size_t offset, T value) { std::memcpy(object + offset, &value, sizeof(value)); }
std::uintptr_t Addr(const void* p) { return reinterpret_cast<std::uintptr_t>(p); }

constexpr std::uintptr_t kPVtable = 0x11110000, kQVtable = 0x22220000;

struct Fixture {
    alignas(16) unsigned char P[0x400]{};
    alignas(16) unsigned char Q[0x400]{};
    std::uint16_t ids[16]{0, 1, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF};
    std::uint8_t pool[16]{0, 1, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
    std::uint8_t parts[16]{3, 3};
    std::uintptr_t slot = 0;
    pp::Addresses a{};
    Fixture(std::uint32_t count, std::uint32_t realized) {
        slot = Addr(P);
        a.player_slot = Addr(&slot);
        a.p_vtable = kPVtable;
        a.q_vtable = kQVtable;
        Put<std::uintptr_t>(P, 0, kPVtable);
        Put<std::uint32_t>(P, c::p_flags, 0x00018487u);
        Put<std::uint32_t>(P, c::p_count, count);
        Put<std::uint32_t>(P, c::p_realized_count, realized);
        Put<std::uint32_t>(P, c::p_local, 0);
        Put<std::uintptr_t>(P, c::p_q, Addr(Q));
        Put<std::uintptr_t>(P, c::p_ids, Addr(ids));
        Put<std::uintptr_t>(P, c::p_pool, Addr(pool));
        Put<std::uintptr_t>(P, c::p_parts, Addr(parts));
        Put<std::uintptr_t>(Q, 0, kQVtable);
        Put<std::uint32_t>(Q, c::q_exists_mask, 0x3);
        Put<std::uint32_t>(Q, c::q_bits_a, 0x2);
        Put<std::uint32_t>(Q, c::q_bits_b, 0x2);
    }
};
}  // namespace

int main() {
    // The census works at count 2 and at count 4, and reads four entries each.
    {
        Fixture f(2, 2);
        pp::PlayerCensus s{};
        Check(pp::ReadPlayerCensus(f.a, s) == pp::Refusal::none, "count 2: ok");
        Check(s.count == 2 && s.realized_count == 2 && s.local == 0 && s.flags == 0x00018487u, "count 2: P fields");
        Check(s.arrays_ok && s.slots_read == 16 && s.ids[0] == 0 && s.ids[1] == 1 && s.ids[2] == 0xFFFF && s.ids[3] == 0xFFFF, "count 2: ids");
        Check(s.pool[1] == 1 && s.pool[2] == 0xFF && s.parts[0] == 3 && s.parts[3] == 0, "count 2: pool and parts");
        Check(s.bits_ok && s.q170 == 0x3 && s.q194 == 0x2 && s.q198 == 0x2, "count 2: realize bits");
    }
    {
        Fixture f(4, 4);
        f.ids[2] = 2; f.ids[3] = 3; f.pool[2] = 2; f.pool[3] = 3; f.parts[2] = 3; f.parts[3] = 3;
        pp::PlayerCensus s{};
        pp::State st{};
        Check(pp::ReadState(f.a, st) == pp::Refusal::count, "ReadState still refuses count 4 (the driver stays inert)");
        Check(pp::ReadPlayerCensus(f.a, s) == pp::Refusal::none, "count 4: ok");
        Check(s.count == 4 && s.realized_count == 4 && s.ids[2] == 2 && s.ids[3] == 3 && s.pool[3] == 3, "count 4: entries 2 and 3");
        char line[480]{};
        const std::size_t n = pp::FormatPlayerCensus(s, line, sizeof(line));
        Check(n > 0 && std::strcmp(line,
              "partner_player_census=ok; count=4; realized=4; local=0; flags=0x00018487; "
              "ids=0000,0001,0002,0003,ffff,ffff,ffff,ffff,ffff,ffff,ffff,ffff,ffff,ffff,ffff,ffff; "
              "pool=00,01,02,03,ff,ff,ff,ff,ff,ff,ff,ff,ff,ff,ff,ff; parts=03,03,03,03,00,00,00,00,00,00,00,00,00,00,00,00; "
              "q170_194_198=0x3,0x2,0x2\r\n") == 0, "format with sixteen entries");
        char tiny[16]{};
        Check(pp::FormatPlayerCensus(s, tiny, sizeof(tiny)) == 0 && tiny[0] == 0, "a small buffer gives 0 and an empty string");
        Check(pp::FormatPlayerCensus(s, nullptr, 10) == 0 && pp::FormatPlayerCensus(s, line, 0) == 0, "null or empty buffer gives 0");
    }
    // Refusals: online bit, sync object, wrong vtable, absent player, valid flag missing.
    {
        Fixture f(2, 2);
        Put<std::uint32_t>(f.P, c::p_flags, 0x00018487u | c::flag_online);
        pp::PlayerCensus s{};
        Check(pp::ReadPlayerCensus(f.a, s) == pp::Refusal::online_bit, "online bit refuses");
    }
    {
        Fixture f(2, 2);
        Put<std::uintptr_t>(f.P, c::p_sync, 0x1000);
        pp::PlayerCensus s{};
        Check(pp::ReadPlayerCensus(f.a, s) == pp::Refusal::sync_present, "a sync object refuses");
    }
    {
        Fixture f(2, 2);
        Put<std::uintptr_t>(f.P, 0, 0xDEAD);
        pp::PlayerCensus s{};
        Check(pp::ReadPlayerCensus(f.a, s) == pp::Refusal::vtable, "a wrong vtable refuses");
    }
    {
        Fixture f(2, 2);
        f.slot = 0;
        pp::PlayerCensus s{};
        Check(pp::ReadPlayerCensus(f.a, s) == pp::Refusal::player_absent, "no player object refuses");
        Fixture g(2, 2);
        Put<std::uint32_t>(g.P, c::p_flags, 0);
        Check(pp::ReadPlayerCensus(g.a, s) == pp::Refusal::player_absent, "the valid flag missing refuses");
        char line[480]{};
        Check(pp::FormatPlayerCensus(s, line, sizeof(line)) > 0, "a refused census still formats safely");
    }
    // Degrades without a refusal: no array pointers, a bad Q object.
    {
        Fixture f(2, 2);
        Put<std::uintptr_t>(f.P, c::p_ids, 0);
        pp::PlayerCensus s{};
        Check(pp::ReadPlayerCensus(f.a, s) == pp::Refusal::none && !s.arrays_ok, "null array pointer: ok but arrays unreadable");
        Check(s.ids[0] == 0xFFFF && s.pool[0] == 0xFF && s.parts[0] == 0, "unreadable arrays read as empty");
        char line[480]{};
        Check(pp::FormatPlayerCensus(s, line, sizeof(line)) > 0 && std::strstr(line, "ids=?; pool=?; parts=?;") != nullptr,
              "unreadable arrays print as ?");
        Fixture g(2, 2);
        Put<std::uintptr_t>(g.Q, 0, 0xBEEF);
        Check(pp::ReadPlayerCensus(g.a, s) == pp::Refusal::none && !s.bits_ok && s.arrays_ok, "bad Q vtable: no bits, arrays still read");
        Check(pp::FormatPlayerCensus(s, line, sizeof(line)) > 0 && std::strstr(line, "q170_194_198=?") != nullptr, "missing bits print as ?");
    }
    // Arrays that end in a no-access page: the 16-entry read fails and the census falls back to four entries.
    {
        Fixture f(4, 4);
        auto* page = static_cast<unsigned char*>(VirtualAlloc(nullptr, 2 * 4096, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));
        Check(page != nullptr, "two pages");
        DWORD old = 0;
        Check(VirtualProtect(page + 4096, 4096, PAGE_NOACCESS, &old) != 0, "guard page");
        std::uint16_t* ids = reinterpret_cast<std::uint16_t*>(page + 4096 - 16);
        std::uint8_t* pool = page + 4096 - 8;
        std::uint8_t* parts = page + 4096 - 4;
        for (unsigned i = 0; i < 4; ++i) { ids[i] = static_cast<std::uint16_t>(i); pool[i] = static_cast<std::uint8_t>(i); parts[i] = 3; }
        Put<std::uintptr_t>(f.P, c::p_ids, Addr(ids));
        Put<std::uintptr_t>(f.P, c::p_pool, Addr(pool));
        Put<std::uintptr_t>(f.P, c::p_parts, Addr(parts));
        pp::PlayerCensus s{};
        Check(pp::ReadPlayerCensus(f.a, s) == pp::Refusal::none && s.arrays_ok && s.slots_read == 4, "fallback to four entries");
        Check(s.ids[3] == 3 && s.pool[3] == 3 && s.parts[3] == 3 && s.ids[4] == 0xFFFF && s.pool[4] == 0xFF, "fallback keeps the rest empty");
        char line[480]{};
        Check(pp::FormatPlayerCensus(s, line, sizeof(line)) > 0 &&
                  std::strstr(line, "ids=0000,0001,0002,0003; pool=00,01,02,03; parts=03,03,03,03;") != nullptr,
              "fallback prints four entries");
        VirtualFree(page, 0, MEM_RELEASE);
    }
    // Read only: the player object, its arrays and the Q block are bit for bit unchanged.
    {
        Fixture f(4, 2);
        Fixture before = f;
        pp::PlayerCensus s{};
        (void)pp::ReadPlayerCensus(f.a, s);
        Check(std::memcmp(f.P, before.P, sizeof(f.P)) == 0 && std::memcmp(f.Q, before.Q, sizeof(f.Q)) == 0 &&
              std::memcmp(f.ids, before.ids, sizeof(f.ids)) == 0 && std::memcmp(f.pool, before.pool, sizeof(f.pool)) == 0 &&
              std::memcmp(f.parts, before.parts, sizeof(f.parts)) == 0, "the census writes nothing");
    }
    std::printf("partner_player_census_tests: %u checks passed\n", checks);
    return 0;
}
