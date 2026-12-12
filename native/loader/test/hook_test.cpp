// Host tests for the hook planner (jo_hook.h): bytes only, no Windows, no game.
#include <stdio.h>
#include <string.h>
#include "../jo_hook.h"
static int fails = 0, total = 0;
#define CHECK(c) do { total++; if (!(c)) { fails++; printf("FAIL line %d: %s\n", __LINE__, #c); } } while (0)
using namespace johook;
int main() {
    Spec s = {"test", 0x1000, {0x48, 0x89, 0x5C, 0x24, 0x08, 0x57, 0x48, 0x83, 0xEC, 0x20}, 10};
    uint8_t mem[32]; memcpy(mem, s.expect, 10);
    CHECK(specOk(s)); CHECK(matches(mem, s));
    mem[3] ^= 1; CHECK(!matches(mem, s)); mem[3] ^= 1;             // one changed byte: no hook
    Spec shortS = s; shortS.len = 4; CHECK(!specOk(shortS) && !matches(mem, shortS));
    Spec longS = s; longS.len = MAX_STOLEN + 1; CHECK(!specOk(longS));
    // trampoline: stolen bytes, then FF 25 00000000 + target+len
    uint8_t t[64]; uint64_t target = 0x1409B59D0ull; int n = buildTrampoline(t, s, target);
    CHECK(n == 10 + ISLAND_SIZE); CHECK(memcmp(t, s.expect, 10) == 0); CHECK(t[10] == 0xFF && t[11] == 0x25 && t[12] == 0 && t[13] == 0 && t[14] == 0 && t[15] == 0);
    uint64_t back = 0; for (int i = 0; i < 8; i++) back |= (uint64_t)t[16 + i] << (8 * i); CHECK(back == target + 10);
    // island: absolute jump to the hook function
    uint8_t is[16]; uint64_t hookFn = 0x7FF612345678ull; CHECK(buildIsland(is, hookFn) == 14);
    uint64_t got = 0; for (int i = 0; i < 8; i++) got |= (uint64_t)is[6 + i] << (8 * i); CHECK(got == hookFn && is[0] == 0xFF && is[1] == 0x25);
    // patch: E9 rel32 to the island, NOP fill
    uint8_t p[32]; uint64_t island = target - 0x100000; CHECK(buildPatch(p, s, target, island));
    CHECK(p[0] == 0xE9); int32_t r = 0; memcpy(&r, p + 1, 4); CHECK((int64_t)target + 5 + r == (int64_t)island);
    for (int i = 5; i < 10; i++) CHECK(p[i] == 0x90);
    island = target + 0x2000000; CHECK(buildPatch(p, s, target, island)); memcpy(&r, p + 1, 4); CHECK((int64_t)target + 5 + r == (int64_t)island);   // island after the target
    CHECK(!buildPatch(p, s, target, target + 0x80000005ull));        // one byte too far: refused, nothing written
    CHECK(!buildPatch(p, s, target, target - 0x80000100ull));
    CHECK(buildPatch(p, s, target, target + 0x80000004ull));          // the largest forward distance still fits
    CHECK(buildPatch(p, s, target, target + 5 - 0x80000000ull));      // the largest backward distance still fits
    CHECK(!buildPatch(p, s, target, target + 4 - 0x80000000ull));
    Spec five = {"five", 0x2000, {0x55, 0x48, 0x89, 0xE5, 0x90}, 5}; CHECK(specOk(five)); CHECK(buildPatch(p, five, target, target - 0x1000)); CHECK(p[0] == 0xE9);
    CHECK(buildTrampoline(t, shortS, target) == 0);
    printf("hook tests: %d passed, %d failed\n", total - fails, fails);
    return fails ? 1 : 0;
}
