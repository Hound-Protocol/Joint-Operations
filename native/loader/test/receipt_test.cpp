// SPDX-License-Identifier: GPL-3.0-only WITH LicenseRef-JO-Steamworks-MGSV-exception
// Copyright (C) 2026 Hound Protocol and contributors
// Host tests for jo_receipt.h: no Windows, no Lua, no game.
#include <stdio.h>
#include <string.h>
#include <string>
#include "../jo_receipt.h"
static int fails = 0, total = 0;
#define CHECK(c) do { total++; if (!(c)) { fails++; printf("FAIL line %d: %s\n", __LINE__, #c); } } while (0)
using namespace jorcpt;
int main() {
    char tk[64], fr[128], tiny[64];
    CHECK(buildToken("copy_parts", 0x1A2B3C4Du, tk, sizeof tk) > 0 && strcmp(tk, "JO_RCPT_copy_parts_1A2B3C4D") == 0 && isToken(tk));
    CHECK(buildToken("", 1, tk, sizeof tk) == 0 && buildToken(nullptr, 1, tk, sizeof tk) == 0);
    CHECK(buildToken("Copy", 1, tk, sizeof tk) == 0 && buildToken("a b", 1, tk, sizeof tk) == 0 && buildToken("a\"b", 1, tk, sizeof tk) == 0);   // no quote, space or capital: the token cannot break out of a Lua string
    CHECK(buildToken("abcdefghijklmnopqrstuvwxyz", 1, tk, sizeof tk) == 0);                                                                          // too long
    CHECK(buildToken("bit13", 1, tk, 10) == 0);                                                                                                      // buffer too small
    CHECK(buildToken("bit13", 0xFFFFFFFFu, tk, sizeof tk) > 0 && strcmp(tk, "JO_RCPT_bit13_FFFFFFFF") == 0);
    // isToken is strict
    CHECK(!isToken("JO_RCPT_bit13_1A2B3C4") && !isToken("JO_RCPT_bit13_1a2b3c4d") && !isToken("JO_RCPT__1A2B3C4D") && !isToken("XX_RCPT_bit13_1A2B3C4D") && !isToken("") && !isToken(nullptr));
    CHECK(!isToken("JO_RCPT_bit13_1A2B3C4DX") && !isToken("JO_RCPT_bit-13_1A2B3C4D"));
    // fragment
    buildToken("bit13", 0x10, tk, sizeof tk);
    size_t fl = buildFragment(tk, fr, sizeof fr); CHECK(fl > 0 && fl == strlen(fr) && strcmp(fr, "local _jo_rcpt = \"JO_RCPT_bit13_00000010\"\n") == 0);
    CHECK(buildFragment("not a token", fr, sizeof fr) == 0 && buildFragment(tk, tiny, 10) == 0);
    // detection: whole word only
    std::string tok = tk;
    std::string c1 = "local x = 1\n" + std::string(fr) + "return x\n";
    CHECK(chunkHasToken((const uint8_t *)c1.data(), c1.size(), tk));
    std::string c2 = "abc" + tok; CHECK(!chunkHasToken((const uint8_t *)c2.data(), c2.size(), tk));       // glued to a name before
    std::string c3 = tok + "9"; CHECK(!chunkHasToken((const uint8_t *)c3.data(), c3.size(), tk));         // glued after
    std::string c4 = tok; CHECK(chunkHasToken((const uint8_t *)c4.data(), c4.size(), tk));                 // exactly the token
    std::string c5 = "JO_RCPT_bit13_0000001"; CHECK(!chunkHasToken((const uint8_t *)c5.data(), c5.size(), tk));
    CHECK(!chunkHasToken(nullptr, 5, tk) && !chunkHasToken((const uint8_t *)"", 0, tk) && !chunkHasToken((const uint8_t *)c1.data(), c1.size(), "nope"));
    // binary bytes and NUL inside do not matter
    std::string bin("\x1B" "Lua\0\0", 6); bin += tok; bin.push_back('\0'); CHECK(chunkHasToken((const uint8_t *)bin.data(), bin.size(), tk));
    // tracker
    Tracker t; trackerInit(t); char t2[64]; buildToken("slot_probe", 7, t2, sizeof t2);
    int a = trackerExpect(t, tk), b = trackerExpect(t, t2); CHECK(a == 0 && b == 1 && trackerExpect(t, "bad") == -1);
    CHECK(!trackerSeen(t, 0) && !trackerSeen(t, 1) && !trackerSeen(t, 5) && !trackerSeen(t, -1));
    CHECK(trackerFeed(t, (const uint8_t *)c1.data(), c1.size()) == 1 && trackerSeen(t, 0) && !trackerSeen(t, 1));
    CHECK(trackerFeed(t, (const uint8_t *)c1.data(), c1.size()) == 0);                                      // not counted twice
    for (int i = 2; i < 8; i++) { char x[64]; buildToken("bit13", (uint32_t)i, x, sizeof x); trackerExpect(t, x); }
    CHECK(t.n == 8 && trackerExpect(t, tk) == -1);                                                           // table full
    printf("receipt tests: %d passed, %d failed\n", total - fails, fails);
    return fails ? 1 : 0;
}
