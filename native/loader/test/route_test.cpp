// SPDX-License-Identifier: GPL-3.0-only WITH LicenseRef-JO-Steamworks-MGSV-exception
// Copyright (C) 2026 Hound Protocol and contributors
// Host tests for the route scan helpers (jo_routeutil.h): no game, no Windows.
#include <stdio.h>
#include "../jo_routeutil.h"
static int fails = 0, total = 0;
#define CHECK(c) do { total++; if (!(c)) { fails++; printf("FAIL line %d: %s\n", __LINE__, #c); } } while (0)
int main() {
    const uint64_t base = 0x140000000ull, size = 0x9e81000ull; uint32_t rva = 0;
    CHECK(rsClassify(0, base, size, &rva) == RS_ZERO);
    CHECK(rsClassify(base + 0x2ba04a8, base, size, &rva) == RS_IMAGE && rva == 0x2ba04a8);
    CHECK(rsClassify(base, base, size, &rva) == RS_IMAGE && rva == 0);
    CHECK(rsClassify(base + size - 1, base, size, &rva) == RS_IMAGE);
    CHECK(rsClassify(base + size, base, size, &rva) == RS_OTHER);        // one past the image
    CHECK(rsClassify(base - 1, base, size, &rva) == RS_OTHER);        // just below the image, above 32 bits: other
    CHECK(rsClassify(0x12345678ull, base, size, &rva) == RS_SMALL);
    CHECK(rsClassify(0xffffffffull, base, size, &rva) == RS_SMALL);
    CHECK(rsClassify(0x100000000ull, base, size, &rva) == RS_OTHER);
    CHECK(rsClassify(0x00007ff612345678ull, base, size, &rva) == RS_OTHER);   // a heap-looking address is never logged
    CHECK(rsClassify(base + 8, base, size, nullptr) == RS_IMAGE);        // null rva pointer is allowed

    uint64_t buf[32]; memset(buf, 0, sizeof buf);
    buf[3] = 0xAABBCCDD11223344ull; buf[9] = 0xAABBCCDD11223344ull; buf[31] = 0xAABBCCDD11223344ull;
    CHECK(rsCountEq8((const uint8_t *)buf, sizeof buf, 0xAABBCCDD11223344ull) == 3);
    CHECK(rsCountEq8((const uint8_t *)buf, sizeof buf - 8, 0xAABBCCDD11223344ull) == 2);      // the last slot cut off
    CHECK(rsCountEq8((const uint8_t *)buf, 12, 0xAABBCCDD11223344ull) == 0);                  // shorter than a slot after the start
    CHECK(rsCountEq8((const uint8_t *)buf, sizeof buf, 7) == 0);
    CHECK(rsCountEq8((const uint8_t *)buf, 0, 0) == 0);
    CHECK(rsFindEq8((const uint8_t *)buf, sizeof buf, 0, 0xAABBCCDD11223344ull) == 3);
    CHECK(rsFindEq8((const uint8_t *)buf, sizeof buf, 4, 0xAABBCCDD11223344ull) == 9);
    CHECK(rsFindEq8((const uint8_t *)buf, sizeof buf, 10, 0xAABBCCDD11223344ull) == 31);
    CHECK(rsFindEq8((const uint8_t *)buf, sizeof buf, 0, 5) == -1);

    // a value straddling two slots is not a match
    uint8_t raw[24]; memset(raw, 0, sizeof raw); uint64_t v = 0x1122334455667788ull; memcpy(raw + 4, &v, 8);
    CHECK(rsCountEq8(raw, sizeof raw, v) == 0);

    // exact names
    const uint8_t s1[] = "\0TppPlayer2\0TppPlayer\0xTppPlayer\0TppPlayerX\0";
    CHECK(rsExactName(s1, sizeof s1 - 1, 1, 10));       // TppPlayer2 between two zeros
    CHECK(rsExactName(s1, sizeof s1 - 1, 12, 9));       // TppPlayer between zeros
    CHECK(!rsExactName(s1, sizeof s1 - 1, 23, 9));      // xTppPlayer: a letter before
    CHECK(!rsExactName(s1, sizeof s1 - 1, 34, 9));      // TppPlayerX: a letter after
    CHECK(!rsExactName(s1, 11, 1, 10));                 // name runs to the end of the buffer: not provable, so not exact
    const uint8_t s2[] = "TppPlayer\0";
    CHECK(rsExactName(s2, sizeof s2 - 1, 0, 9));        // at the very start counts
    // diffs
    { uint64_t a[8] = { 1, 2, 3, 0x1000, 5, 0, 7, 0xffffffffffffull }, b[8] = { 1, 2, 3, 0x2000, 6, 0, 7, 1 };
      CHECK(rsDiffSlots(a, b, 8) == 3); CHECK(rsDiffSlots(a, a, 8) == 0); CHECK(rsDiffSlots(a, b, 0) == 0);
      int out[4]; int k = rsSmallDiffs(a, b, 8, 64, out, 4);
      CHECK(k == 1 && out[0] == 4);                                  // only slot 4 is small on both sides and different
      CHECK(rsSmallDiffs(a, b, 8, 0xffffffffffffull, out, 4) == 3);  // with a big limit: slots 3, 4, 7
      uint64_t c[4] = { 0, 1, 0, 1 }, d[4] = { 1, 0, 1, 0 }; int o2[2]; CHECK(rsSmallDiffs(c, d, 4, 1, o2, 2) == 4 && o2[1] == 1); }   // count goes past max, fill stops at max
    { uint64_t slot = 99; CHECK(rsInVector(0x1000, 0x1000, 16, &slot) && slot == 0);
      CHECK(rsInVector(0x1000 + 8 * 16, 0x1000, 16, &slot) && slot == 16);
      CHECK(!rsInVector(0x1000 + 8 * 17, 0x1000, 16, &slot)); CHECK(!rsInVector(0x1004, 0x1000, 16, &slot)); CHECK(!rsInVector(0xff8, 0x1000, 16, &slot)); }
    printf("route tests: %d passed, %d failed\n", total - fails, fails);
    return fails ? 1 : 0;
}
