// SPDX-License-Identifier: GPL-3.0-only WITH LicenseRef-JO-Steamworks-MGSV-exception
// Copyright (C) 2026 Hound Protocol and contributors
// Host tests for jo_sha256.h and the chunk-identity helpers in jo_hookobs.h: no Windows, no game.
#include <stdio.h>
#include <string.h>
#include <vector>
#include <string>
#include "../jo_sha256.h"
#include "../jo_hookobs.h"
static int fails = 0, total = 0;
#define CHECK(c) do { total++; if (!(c)) { fails++; printf("FAIL line %d: %s\n", __LINE__, #c); } } while (0)
static std::string h(const void *d, size_t n) { char o[65]; josha::hashHex(d, n, o); return o; }
int main() {
    // FIPS 180 and well-known vectors (also checked against Python's hashlib when written)
    CHECK(h("", 0) == "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855");
    CHECK(h("abc", 3) == "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad");
    const char *two = "abcdbcdecdefdefgefghfghighijhijkijkljklmklmnlmnomnopnopq";
    CHECK(h(two, strlen(two)) == "248d6a61d20638b8e5c026930c3e6039a33ce45964ff2167f6ecedd419db06c1");
    std::vector<uint8_t> million(1000000, 'a');
    CHECK(h(million.data(), million.size()) == "cdc76e5c9914fb9281a1c7e284d73e67f1809a48a497200e046d39ccc7112cd0");
    std::vector<uint8_t> b(1000); for (int i = 0; i < 1000; i++) b[i] = (uint8_t)((i * 7 + 3) & 0xFF);
    const std::string want = "1e9bc38cbf860b9ec31918b065f9b52476c549a782e0e7990bed8ce3868d2371";
    CHECK(h(b.data(), b.size()) == want);
    // streaming in any block size gives the same answer (the observer reads 4 KB at a time)
    for (size_t blk : {1u, 3u, 55u, 56u, 57u, 63u, 64u, 65u, 127u, 4096u}) {
        josha::Ctx c; josha::init(c); for (size_t off = 0; off < b.size(); off += blk) josha::update(c, b.data() + off, off + blk > b.size() ? b.size() - off : blk);
        uint8_t d[32]; josha::final(c, d); char o[65]; josha::toHex(d, o); CHECK(want == o);
    }
    // the padding edges: lengths around 55, 56, 63, 64 bytes must all differ from each other and be stable
    std::string seen[8]; int k = 0; for (size_t n : {54u, 55u, 56u, 57u, 63u, 64u, 65u, 119u}) { seen[k++] = h(b.data(), n); }
    for (int i = 0; i < 8; i++) for (int j = i + 1; j < 8; j++) CHECK(seen[i] != seen[j]);
    // chunk identity line
    char line[400]; johook::obsFormatChunkId(line, sizeof line, 3, "@Tpp/start.lua", true, 1234, 'l', want.c_str());
    CHECK(strcmp(line, "hook: lua chunk #3 name=@Tpp/start.lua size=1234 kind=text sha256=1e9bc38cbf860b9ec31918b065f9b52476c549a782e0e7990bed8ce3868d2371") == 0);
    johook::obsFormatChunkId(line, sizeof line, 4, "x", true, 5, 0x1B, ""); CHECK(strstr(line, "kind=compiled sha256=unread") != nullptr);
    johook::obsFormatChunkId(line, sizeof line, 5, "", false, 0, -1, nullptr); CHECK(strstr(line, "name=(none or not readable)") && strstr(line, "kind=unread") && strstr(line, "sha256=unread"));
    // the line never contains anything but the name, numbers and the hash
    johook::obsFormatChunkId(line, sizeof line, 1, "n", true, 9, 'a', want.c_str()); CHECK(strstr(line, "0x") == nullptr);
    // matcher: all three must match
    std::string upper = want; for (auto &ch : upper) if (ch >= 'a' && ch <= 'f') ch = (char)(ch - 32);
    CHECK(johook::obsChunkMatches("@Tpp/start.lua", 1234, want.c_str(), "@Tpp/start.lua", 1234, want.c_str()));
    CHECK(johook::obsChunkMatches("@Tpp/start.lua", 1234, upper.c_str(), "@Tpp/start.lua", 1234, want.c_str()));   // case does not matter
    CHECK(!johook::obsChunkMatches("@Tpp/start.lua", 1235, want.c_str(), "@Tpp/start.lua", 1234, want.c_str()));   // size
    CHECK(!johook::obsChunkMatches("@Tpp/start.lux", 1234, want.c_str(), "@Tpp/start.lua", 1234, want.c_str()));   // name
    CHECK(!johook::obsChunkMatches("@Tpp/start.lua!", 1234, want.c_str(), "@Tpp/start.lua", 1234, want.c_str())); // longer name
    CHECK(!johook::obsChunkMatches("@Tpp/start.lua", 1234, want.c_str(), "@Tpp/start.lua", 1234, h("x", 1).c_str()));   // hash
    CHECK(!johook::obsChunkMatches("@Tpp/start.lua", 1234, "", "@Tpp/start.lua", 1234, want.c_str()));              // unread hash never matches
    CHECK(!johook::obsChunkMatches("@Tpp/start.lua", 1234, want.substr(0, 63).c_str(), "@Tpp/start.lua", 1234, want.substr(0, 63).c_str()));   // short hash never matches
    CHECK(!johook::obsChunkMatches(nullptr, 1234, want.c_str(), "@Tpp/start.lua", 1234, want.c_str()));
    printf("sha256 tests: %d passed, %d failed\n", total - fails, fails);
    return fails ? 1 : 0;
}
