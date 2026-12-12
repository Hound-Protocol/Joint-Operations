// Host tests for the manager probe (jo_mgrprobe.h): fake game memory, no game, no Windows.
#include <stdio.h>
#include <map>
#include <vector>
#include <string>
#include <fstream>
#include <sstream>
#include "../jo_mgrprobe.h"
static int fails = 0, total = 0;
#define CHECK(c) do { total++; if (!(c)) { fails++; printf("FAIL line %d: %s\n", __LINE__, #c); } } while (0)
struct Fake { std::map<uint64_t, uint8_t> m; void put(uint64_t a, const void *p, size_t n) { for (size_t i = 0; i < n; i++) m[a + i] = ((const uint8_t *)p)[i]; }
              void u64(uint64_t a, uint64_t v) { put(a, &v, 8); } void u32(uint64_t a, uint32_t v) { put(a, &v, 4); } void u8(uint64_t a, uint8_t v) { put(a, &v, 1); } };
static bool rd(void *ctx, uint64_t a, void *out, size_t n) { auto *f = (Fake *)ctx; for (size_t i = 0; i < n; i++) { auto it = f->m.find(a + i); if (it == f->m.end()) return false; ((uint8_t *)out)[i] = it->second; } return true; }
static const uint64_t BASE = 0x140000000ull, SIZE = 0x9e81000ull;
static void build(Fake &f, uint32_t total, uint32_t realized, uint32_t flags, uint32_t vt) {
    uint64_t cam = 0x20000000ull, B = 0x30000000ull, C = 0x31000000ull, M = 0x32000000ull, E = 0x33000000ull;
    f.u64(BASE + MP_CAMERA_PTR1, cam); f.u64(BASE + MP_CAMERA_PTR2, cam); f.u64(cam, BASE + MP_CAMERA_VTABLE);
    f.u64(BASE + MP_BLOCKCTRL, B); f.u64(B + 0x10, C); f.u64(C + 0x130, BASE + MP_CALLBACK); f.u64(C + 0x138, M); f.u64(M, BASE + vt);
    uint32_t capped = realized < 4 ? realized : 4;
    f.u32(M + MG_FLAGS, flags); f.u32(M + MG_TOTAL, total); f.u32(M + MG_REALIZED, realized); f.u32(M + MG_CAPPED, capped); f.u32(M + MG_LOCAL, 0); f.u64(M + MG_ELEMS, E);
    for (uint32_t k = 0; k < capped; k++) { f.u32(E + k * MG_ELEM_STRIDE + EL_NPLAYERS, 1); f.u32(E + k * MG_ELEM_STRIDE + EL_FIRST, k); }
    uint64_t M2 = M, MAP1 = 0x34000000ull, MAP2 = 0x35000000ull, RZ = 0x36000000ull;
    f.u64(M2 + MG_ID2PLAYER, MAP1); f.u64(M2 + MG_ID2ELEM, MAP2); f.u32(M2 + MG_LOCALREAL, 0); f.u64(M2 + MG_REALIZER, RZ);
    for (uint32_t k = 0; k < 16; k++) { uint16_t pl = k < realized ? (uint16_t)k : 0xFFFF; f.put(MAP1 + 2 * k, &pl, 2); f.u8(MAP2 + k, k < realized ? (uint8_t)(k < 4 ? k : 3) : 0xFF); }
    { uint16_t v[6] = {0, 0, (uint16_t)realized, (uint16_t)realized, (uint16_t)total, (uint16_t)realized}; f.put(RZ + 0x28, &v[0], 2); f.put(RZ + 0x2A, &v[1], 2); f.put(RZ + 0x2C, &v[2], 2); f.put(RZ + 0x2E, &v[3], 2); f.put(RZ + 0x3A, &v[4], 2); f.put(RZ + 0x3C, &v[5], 2); }
    f.u8(BASE + MP_STATUS_ONLINE, 0); f.u8(BASE + MP_STATUS_NOTIME, 0);
}
int main() {
    { Fake f; build(f, 1, 1, 0, MP_VT_PLAYER2); MgrEnv e{BASE, SIZE, rd, &f}; MgrResult r; mgrProbe(e, r);
      CHECK(r.camera1 == 1 && r.camera2 == 1); CHECK(r.blockCtrl == 1 && r.callback == 1 && r.manager == 1 && r.vtable == 2);
      CHECK(r.total == 1 && r.realized == 1 && r.capped == 1 && r.local == 0 && r.consistent == 1);
      CHECK(r.nElems == 1 && r.elemPlayers[0] == 1 && r.elemFirst[0] == 0); CHECK(r.statusOnline == 0 && r.statusNoTime == 0); CHECK(!r.why[0]); }
    { Fake f; build(f, 2, 2, 0, MP_VT_PLAYER2); MgrEnv e{BASE, SIZE, rd, &f}; MgrResult r; mgrProbe(e, r);                                                    // two players: both ids realized
      CHECK(r.maps == 1 && r.nIds == 2 && r.idPlayer[0] == 0 && r.idPlayer[1] == 1 && r.idElem[1] == 1); CHECK(r.realizer == 1 && r.rzWanted == 2 && r.rzTotal == 2);
      char t[2048]; mgrFormat(r, t, sizeof t); CHECK(strstr(t, "id 1: realized as player 1 in element 1")); }
    { Fake f; build(f, 2, 2, 0x3E4A5, MP_VT_PLAYER2); MgrEnv e{BASE, SIZE, rd, &f}; MgrResult r; mgrProbe(e, r); char t[2048]; mgrFormat(r, t, sizeof t); CHECK(strstr(t, "avatar-borrow bits 13+14 (0x6000): SET")); }
    { Fake f; build(f, 1, 1, 0x18487, MP_VT_PLAYER2); MgrEnv e{BASE, SIZE, rd, &f}; MgrResult r; mgrProbe(e, r); char t[2048]; mgrFormat(r, t, sizeof t); CHECK(strstr(t, "avatar-borrow bits 13+14 (0x6000): clear")); }
    { Fake f; build(f, 2, 2, 0, MP_VT_PLAYER2); uint16_t nr = 0xFFFF; f.put(0x34000000ull + 2, &nr, 2); MgrEnv e{BASE, SIZE, rd, &f}; MgrResult r; mgrProbe(e, r);   // counted but not realized
      char t[2048]; mgrFormat(r, t, sizeof t); CHECK(strstr(t, "id 1: not realized")); }
    { Fake f; build(f, 1, 1, 0, MP_VT_PLAYER2); MgrEnv e{BASE, SIZE, rd, &f}; MgrResult a, b2; mgrProbe(e, a); Fake g; build(g, 1, 1, 0, MP_VT_PLAYER2); uint16_t nr = 7; g.put(0x36000000ull + 0x2E, &nr, 2);
      MgrEnv e2{BASE, SIZE, rd, &g}; mgrProbe(e2, b2); CHECK(!mgrSame(a, b2)); }                                                                               // a realizer count change is a change
    { Fake f; build(f, 2, 2, 0, MP_VT_PLAYER2); f.u64(0x32000000ull + MG_ID2PLAYER, 0); MgrEnv e{BASE, SIZE, rd, &f}; MgrResult r; mgrProbe(e, r); CHECK(r.maps == 2); }   // unreadable maps: no crash
    { Fake f; build(f, 6, 6, 0x100, MP_VT_IFACE); MgrEnv e{BASE, SIZE, rd, &f}; MgrResult r; mgrProbe(e, r);
      CHECK(r.vtable == 1 && r.capped == 4 && r.nElems == 4 && r.consistent == 1); CHECK(r.flags & 0x100); }
    { Fake f; build(f, 2, 3, 0, MP_VT_PLAYER2); MgrEnv e{BASE, SIZE, rd, &f}; MgrResult r; mgrProbe(e, r); CHECK(r.consistent == 0 && r.nElems == 0); }   // realized above total
    { Fake f; build(f, 20, 20, 0, MP_VT_PLAYER2); MgrEnv e{BASE, SIZE, rd, &f}; MgrResult r; mgrProbe(e, r); CHECK(r.consistent == 0); }            // total above 16
    { Fake f; build(f, 1, 1, 0, MP_VT_PLAYER2); f.u64(0x31000000ull + 0x130, BASE + 0x1234); MgrEnv e{BASE, SIZE, rd, &f}; MgrResult r; mgrProbe(e, r);
      CHECK(r.callback == 2 && r.manager == 0 && strstr(r.why, "callback")); }                                                                   // wrong callback: stop
    { Fake f; build(f, 1, 1, 0, MP_VT_PLAYER2); f.u64(BASE + MP_BLOCKCTRL, 0); MgrEnv e{BASE, SIZE, rd, &f}; MgrResult r; mgrProbe(e, r); CHECK(r.blockCtrl == 2 && strstr(r.why, "block controller")); }
    { Fake f; build(f, 1, 1, 0, MP_VT_PLAYER2); f.u64(0x32000000ull, BASE + 0x777); MgrEnv e{BASE, SIZE, rd, &f}; MgrResult r; mgrProbe(e, r); CHECK(r.vtable == 0 && strstr(r.why, "Player2")); }
    { Fake f; MgrEnv e{BASE, SIZE, rd, &f}; MgrResult r; mgrProbe(e, r); CHECK(r.blockCtrl == 2 && r.camera1 == 0); }                            // nothing readable: no crash
    { Fake f; build(f, 1, 1, 0, MP_VT_PLAYER2); f.u64(0x20000000ull, BASE + 0x1000); MgrEnv e{BASE, SIZE, rd, &f}; MgrResult r; mgrProbe(e, r); CHECK(r.camera1 == 2); }   // not a camera
    { Fake f; build(f, 1, 1, 0, MP_VT_PLAYER2); MgrEnv e{BASE, SIZE, rd, &f}; MgrResult r; mgrProbe(e, r); char t[1024]; mgrFormat(r, t, sizeof t);
      CHECK(strstr(t, "total 1, realized 1")); CHECK(strstr(t, "nothing in the game was changed")); CHECK(!strstr(t, "0x3")); CHECK(!strstr(t, "0x2000")); }   // no heap address in the log
    { Fake f; build(f, 1, 1, 0, MP_VT_PLAYER2); MgrEnv e{BASE, SIZE, rd, &f}; MgrResult a, b2; mgrProbe(e, a); mgrProbe(e, b2); CHECK(mgrSame(a, b2));
      Fake g; build(g, 2, 2, 0, MP_VT_PLAYER2); MgrEnv e2{BASE, SIZE, rd, &g}; MgrResult c; mgrProbe(e2, c); CHECK(!mgrSame(a, c));            // 1 player vs 2 players is a change
      Fake h; build(h, 1, 1, 0, MP_VT_PLAYER2); h.u8(BASE + MP_STATUS_NOTIME, 1); MgrEnv e3{BASE, SIZE, rd, &h}; MgrResult d; mgrProbe(e3, d); CHECK(!mgrSame(a, d)); }   // a status byte change counts
    // the file must never write into the game or touch a status flag
    { std::ifstream in("../jo_mgrprobe.h"); std::stringstream ss; ss << in.rdbuf(); std::string s = ss.str(); size_t at = s.find("#pragma once"); s = s.substr(at);
      // strip comment lines so the rules text does not trigger the check
      std::string code; std::istringstream is(s); std::string ln; while (std::getline(is, ln)) { size_t c = ln.find("//"); code += (c == std::string::npos ? ln : ln.substr(0, c)) + "\n"; }
      const char *bad[] = {"WriteProcessMemory", "VirtualProtect", "memcpy", "SetStatus", "IsSet", "NtWrite", "CreateRemoteThread", "InterlockedExchange", "*(uint"};
      for (auto b : bad) CHECK(code.find(b) == std::string::npos); }
    printf(fails ? "FAILED %d of %d\n" : "mgrprobe tests: %d passed, 0 failed\n", fails ? fails : total, total); return fails ? 1 : 0;
}
