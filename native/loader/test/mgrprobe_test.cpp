// SPDX-License-Identifier: GPL-3.0-only WITH LicenseRef-JO-Steamworks-MGSV-exception
// Copyright (C) 2026 Hound Protocol and contributors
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
              void u64(uint64_t a, uint64_t v) { put(a, &v, 8); } void u32(uint64_t a, uint32_t v) { put(a, &v, 4); } void u8(uint64_t a, uint8_t v) { put(a, &v, 1); } void u16(uint64_t a, uint16_t v) { put(a, &v, 2); } };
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
    // part 7: owner and info object, bit sets, parts-block controller, mode value, grid chain (variant 1)
    uint64_t OW = M + MG_OWNER_IN_MGR, INF = 0x37000000ull, QS = 0x38000000ull, S0 = 0x39000000ull, SX = 0x3A000000ull, BS0 = 0x3B000000ull, BS8 = 0x3C000000ull;
    f.u64(BASE + MP_P2_OWNER, OW); f.u64(OW + OW_INFO, INF);
    f.u32(INF + IN_M170, realized >= 2 ? 3 : 1); f.u32(INF + IN_M17C, 0); f.u32(INF + IN_M180, 0); f.u32(INF + IN_M184, 0); f.u32(INF + IN_M194, 0); f.u32(INF + IN_M198, 0);
    f.u64(INF + IN_QUARK, SX); f.u64(SX, BS0); f.u64(SX + 8, BS8); f.u8(BS0, realized >= 2 ? 3 : 1); f.u8(BS8, 1);
    f.u32(C + CT_BASE, 1); f.u32(C + CT_EXTRA, realized >= 2 ? 1 : 0); f.u32(C + CT_STATES, 3); f.u32(C + CT_STATES + 4, realized >= 2 ? 1 : 0);
    f.u32(BASE + MP_MODE_VALUE, 0);
    uint64_t MOD = 0x3D000000ull, X = 0x3E000000ull, GP = 0x3F000000ull, TB = 0x40000000ull;
    f.u64(BASE + MP_QMODULE, MOD); f.u64(MOD + 8, QS); f.u64(QS + 0x98, X); f.u64(X + 8, GP); f.u64(GP, BASE + 0x2300000); f.u64(0x2300000 + BASE, BASE + 0x9C1234);
    (void)S0; (void)TB;
    // part 8: realizer wanted-id list, stage block controller pointers, avatar-borrow byte (read as a pointer target and in place)
    uint64_t LST = 0x41000000ull, BOBJ = 0x42000000ull;
    f.u64(RZ + RZ_LIST, LST); { uint16_t ids[2] = {0, 1}; f.put(LST, &ids[0], 2); f.put(LST + 2, &ids[1], 2); }
    f.u64(BASE + MP_STAGE_MBS, 0); f.u64(BASE + MP_STAGE_CYPRUS, 0); f.u64(BASE + MP_STAGE_FOX, 0x43000000ull);
    f.u64(BASE + MP_BORROW_OBJ, BOBJ); f.u8(BOBJ + BORROW_OFF, 0); f.u8(BASE + MP_BORROW_OBJ + BORROW_OFF, 0);
}
int main() {
    { Fake f; build(f, 1, 1, 0, MP_VT_PLAYER2); MgrEnv e{BASE, SIZE, rd, &f}; MgrResult r; mgrProbe(e, r);
      CHECK(r.camera1 == 1 && r.camera2 == 1); CHECK(r.blockCtrl == 1 && r.callback == 1 && r.manager == 1 && r.vtable == 2);
      CHECK(r.total == 1 && r.realized == 1 && r.capped == 1 && r.local == 0 && r.consistent == 1);
      CHECK(r.nElems == 1 && r.elemPlayers[0] == 1 && r.elemFirst[0] == 0); CHECK(r.statusOnline == 0 && r.statusNoTime == 0); CHECK(!r.why[0]); }
    { Fake f; build(f, 2, 2, 0, MP_VT_PLAYER2); MgrEnv e{BASE, SIZE, rd, &f}; MgrResult r; mgrProbe(e, r);                                                    // two players: both ids realized
      CHECK(r.maps == 1 && r.nIds == 2 && r.idPlayer[0] == 0 && r.idPlayer[1] == 1 && r.idElem[1] == 1); CHECK(r.realizer == 1 && r.rzWanted == 2 && r.rzTotal == 2);
      char t[2048]; mgrFormat(r, t, sizeof t); CHECK(strstr(t, "id 1: realized as player 1 in element 1")); }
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
    // part 7: info masks, bit sets, controller slots, mode value, grid chain
    { Fake f; build(f, 2, 2, 0, MP_VT_PLAYER2); MgrEnv e{BASE, SIZE, rd, &f}; MgrResult r; mgrProbe(e, r);
      CHECK(r.ownerOk == 1); CHECK(r.info == 1 && r.m170 == 3 && r.m194 == 0 && r.m198 == 0); CHECK(r.sets == 1 && r.setExists == 3 && r.setWanted == 1);
      CHECK(r.ctrl == 1 && r.ctrlBase == 1 && r.ctrlExtra == 1 && r.nSlots == 2 && r.slotState[0] == 3 && r.slotState[1] == 1);
      CHECK(r.modeRead && r.modeVal == 0); CHECK(r.grid == 1 && r.gridVariant == 1 && r.gridTableRva == 0x2300000 && r.gridMethodRva == 0x9C1234);
      char t[4096]; mgrFormat(r, t, sizeof t);
      CHECK(strstr(t, "block-control mode value: 0")); CHECK(strstr(t, "grid chain: reached (variant 1)")); CHECK(strstr(t, "sync-active +0x194 0x0, second +0x198 0x0"));
      CHECK(strstr(t, "slot states 3 1")); CHECK(strstr(t, "owner object is the manager's owner (manager + 0x20): yes")); CHECK(strstr(t, "the method was not called")); }
    { Fake f; build(f, 2, 2, 0, MP_VT_PLAYER2); f.u64(BASE + MP_P2_OWNER, 0x32000100ull); MgrEnv e{BASE, SIZE, rd, &f}; MgrResult r; mgrProbe(e, r); CHECK(r.ownerOk == 2); }   // owner is somewhere else: said plainly
    { Fake f; build(f, 2, 2, 0, MP_VT_PLAYER2); f.u64(0x3F000000ull, 0); MgrEnv e{BASE, SIZE, rd, &f}; MgrResult r; mgrProbe(e, r);                                   // grid object has no class table: not reached, no crash
      CHECK(r.grid == 2 && r.gridStep == 4); char t[4096]; mgrFormat(r, t, sizeof t); CHECK(strstr(t, "grid chain: not reached (stopped at step 4 of 5)")); }
    { Fake f; build(f, 2, 2, 0, MP_VT_PLAYER2); f.u64(BASE + MP_QMODULE, 0); f.u64(BASE + MP_QMODULE + 8, 0x38000000ull); MgrEnv e{BASE, SIZE, rd, &f}; MgrResult r; mgrProbe(e, r);   // second variant: the slot is the module itself
      CHECK(r.grid == 1 && r.gridVariant == 2); }
    { Fake f; build(f, 2, 2, 0, MP_VT_PLAYER2); f.u64(0x32000000ull + MG_OWNER_IN_MGR + OW_INFO, 0); MgrEnv e{BASE, SIZE, rd, &f}; MgrResult r; mgrProbe(e, r); CHECK(r.info == 2 && r.sets == 0);   // unreadable info: no crash, rest still read
      CHECK(r.maps == 1); char t[4096]; mgrFormat(r, t, sizeof t); CHECK(strstr(t, "info masks: not readable")); }
    { Fake f; build(f, 2, 2, 0, MP_VT_PLAYER2); f.u32(0x31000000ull + CT_BASE, 99); MgrEnv e{BASE, SIZE, rd, &f}; MgrResult r; mgrProbe(e, r); CHECK(r.ctrl == 2); }   // nonsense slot counts are refused
    { Fake f; build(f, 1, 1, 0, MP_VT_PLAYER2); MgrEnv e{BASE, SIZE, rd, &f}; MgrResult a; mgrProbe(e, a);                                                              // each new field counts as a change
      Fake g1; build(g1, 1, 1, 0, MP_VT_PLAYER2); g1.u32(0x37000000ull + IN_M194, 2); MgrEnv e1{BASE, SIZE, rd, &g1}; MgrResult b1; mgrProbe(e1, b1); CHECK(!mgrSame(a, b1));
      Fake g2; build(g2, 1, 1, 0, MP_VT_PLAYER2); g2.u32(0x31000000ull + CT_STATES, 1); MgrEnv e2{BASE, SIZE, rd, &g2}; MgrResult b2; mgrProbe(e2, b2); CHECK(!mgrSame(a, b2));
      Fake g3; build(g3, 1, 1, 0, MP_VT_PLAYER2); g3.u32(BASE + MP_MODE_VALUE, 1); MgrEnv e3{BASE, SIZE, rd, &g3}; MgrResult b3; mgrProbe(e3, b3); CHECK(!mgrSame(a, b3));
      Fake g4; build(g4, 1, 1, 0, MP_VT_PLAYER2); g4.u8(0x3B000000ull, 3); MgrEnv e4{BASE, SIZE, rd, &g4}; MgrResult b4; mgrProbe(e4, b4); CHECK(!mgrSame(a, b4)); }
    { Fake f; MgrEnv e{BASE, SIZE, rd, &f}; MgrResult r; mgrProbe(e, r); CHECK(r.grid == 2 && !r.modeRead && r.info == 0); }                                              // nothing readable: no crash
    // part 8: wanted ids, stage controller, borrow byte, map steps
    { Fake f; build(f, 2, 2, 0, MP_VT_PLAYER2); MgrEnv e{BASE, SIZE, rd, &f}; MgrResult r; mgrProbe(e, r);
      CHECK(r.nRzIds == 2 && r.rzIds[0] == 0 && r.rzIds[1] == 1); CHECK(r.stage == 1 && !r.stMbs && !r.stCyprus && r.stFox); CHECK(r.borrowA == 0 && r.borrowB == 0);
      char t[4096]; mgrFormat(r, t, sizeof t); CHECK(strstr(t, "wanted ids 0 1")); CHECK(strstr(t, "mbs none, cyprus none, main present")); CHECK(strstr(t, "avatar-borrow byte: as pointer target 0x00, in place 0x00"));
      CHECK(!strstr(t, "realized 4")); }
    { Fake f; build(f, 2, 2, 0, MP_VT_PLAYER2); f.u8(0x42000000ull + BORROW_OFF, 2); MgrEnv e{BASE, SIZE, rd, &f}; MgrResult r; mgrProbe(e, r); CHECK(r.borrowA == 2 && r.borrowB == 0);   // borrow on is seen
      Fake g; build(g, 2, 2, 0, MP_VT_PLAYER2); MgrEnv e2{BASE, SIZE, rd, &g}; MgrResult a; mgrProbe(e2, a); CHECK(!mgrSame(a, r)); }
    { Fake f; build(f, 2, 2, 0, MP_VT_PLAYER2); f.u64(0x32000000ull + MG_ID2PLAYER, 0); MgrEnv e{BASE, SIZE, rd, &f}; MgrResult r; mgrProbe(e, r);                                    // null map pointer: step 2, said plainly
      CHECK(r.maps == 2 && r.mapStep == 2); char t[4096]; mgrFormat(r, t, sizeof t); CHECK(strstr(t, "not readable (step 2")); }
    { Fake f; build(f, 2, 2, 0, MP_VT_PLAYER2); f.u64(0x32000000ull + MG_ID2PLAYER, 0x44000009ull); MgrEnv e{BASE, SIZE, rd, &f}; MgrResult r; mgrProbe(e, r); CHECK(r.maps == 2 && r.mapStep == 3); }   // odd pointer, array unreadable: step 3
    { Fake f; build(f, 2, 2, 0, MP_VT_PLAYER2); f.u16(0x36000000ull + 0x2E, 9); MgrEnv e{BASE, SIZE, rd, &f}; MgrResult r; mgrProbe(e, r); CHECK(r.nRzIds == 0); }   // more than 4 wanted ids: list not read
    // the file must never write into the game or touch a status flag
    { std::ifstream in("../jo_mgrprobe.h"); std::stringstream ss; ss << in.rdbuf(); std::string s = ss.str(); size_t at = s.find("#pragma once"); s = s.substr(at);
      // strip comment lines so the rules text does not trigger the check
      std::string code; std::istringstream is(s); std::string ln; while (std::getline(is, ln)) { size_t c = ln.find("//"); code += (c == std::string::npos ? ln : ln.substr(0, c)) + "\n"; }
      const char *bad[] = {"WriteProcessMemory", "VirtualProtect", "memcpy", "SetStatus", "IsSet", "NtWrite", "CreateRemoteThread", "InterlockedExchange", "*(uint"};
      for (auto b : bad) CHECK(code.find(b) == std::string::npos); }
    // E3l: do the manager and its info object stay the same objects between looks? Never prints an address.
    { Fake f; build(f, 2, 2, 0, MP_VT_PLAYER2); MgrEnv e{BASE, SIZE, rd, &f}; MgrResult a, b; mgrProbe(e, a); mgrProbe(e, b);
      CHECK(a.mgrAddr == 0x32000000ull && a.infoAddr == 0x37000000ull);
      CHECK(mgrObjectsState(false, a, b) == 0);                       // first look
      CHECK(mgrObjectsState(true, a, b) == 1);                        // both the same
      MgrResult c = b; c.infoAddr = 0x37000100ull; CHECK(mgrObjectsState(true, a, c) == 2);   // info object is a new one
      MgrResult d = b; d.mgrAddr = 0x32000200ull; CHECK(mgrObjectsState(true, a, d) == 3);    // manager is a new one
      char t[256]; mgrObjectsLine(0, t, sizeof t); CHECK(strstr(t, "first look"));
      mgrObjectsLine(1, t, sizeof t); CHECK(strstr(t, "manager same as last look: yes") && strstr(t, "info object same: yes"));
      mgrObjectsLine(2, t, sizeof t); CHECK(strstr(t, "manager same as last look: yes") && strstr(t, "info object same: NO"));
      mgrObjectsLine(3, t, sizeof t); CHECK(strstr(t, "manager same as last look: NO"));
      CHECK(!strstr(t, "0x3")); }
    { Fake f; MgrEnv e{BASE, SIZE, rd, &f}; MgrResult r; mgrProbe(e, r); CHECK(r.mgrAddr == 0 && r.infoAddr == 0); }   // nothing readable: no addresses kept
    CHECK(mgrProbeIntervalMs(false) == 5000 && mgrProbeIntervalMs(true) == 1000);
    CHECK(mgrProbeLooks(false) == 360 && mgrProbeLooks(true) == 1800);                                                  // both cover 30 minutes
    printf(fails ? "FAILED %d of %d\n" : "mgrprobe tests: %d passed, 0 failed\n", fails ? fails : total, total); return fails ? 1 : 0;
}
