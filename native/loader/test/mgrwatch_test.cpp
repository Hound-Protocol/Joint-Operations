// SPDX-License-Identifier: GPL-3.0-only WITH LicenseRef-JO-Steamworks-MGSV-exception
// Copyright (C) 2026 Hound Protocol and contributors
// Host tests for the manager watch (jo_mgrwatch.h): fake memory and the hit table, no game, no Windows.
#include <stdio.h>
#include <map>
#include <fstream>
#include <sstream>
#include "../jo_mgrwatch.h"
static int fails = 0, total = 0;
#define CHECK(c) do { total++; if (!(c)) { fails++; printf("FAIL line %d: %s\n", __LINE__, #c); } } while (0)
struct Fake { std::map<uint64_t, uint8_t> m; void u64(uint64_t a, uint64_t v) { for (int i = 0; i < 8; i++) m[a + i] = (uint8_t)(v >> (8 * i)); } };
static bool rd(void *ctx, uint64_t a, void *out, size_t n) { auto *f = (Fake *)ctx; for (size_t i = 0; i < n; i++) { auto it = f->m.find(a + i); if (it == f->m.end()) return false; ((uint8_t *)out)[i] = it->second; } return true; }
static MgrResult good(uint64_t mgr, uint64_t info) { MgrResult r; r.manager = 1; r.vtable = 2; r.info = 1; r.mgrAddr = mgr; r.infoAddr = info; return r; }
int main() {
    { Fake f; MgrEnv e{0x140000000ull, 0x9e81000ull, rd, &f}; MwTarget t[MW_FIELDS];
      MgrResult r = good(0x32000000ull, 0x37000000ull);
      CHECK(!mwTargets(e, r, 1, t));                                // realizer pointer not readable: nothing is watched
      f.u64(0x32000000ull + MG_REALIZER, 0x36000000ull);
      CHECK(mwTargets(e, r, 1, t)); CHECK(t[0].addr == 0x37000170ull && t[0].len == 4); CHECK(t[1].addr == 0x32000224ull && t[1].len == 4); CHECK(t[2].addr == 0x3600002Eull && t[2].len == 2);
      f.u64(0x32000000ull + MG_REALIZER, 0x36000001ull); CHECK(!mwTargets(e, r, 1, t));   // odd pointer: refused
      MgrResult none; CHECK(!mwTargets(e, none, 1, t));
      MgrResult c2; c2.ctrlAddr = 0x31000000ull; CHECK(mwTargets(e, c2, 2, t)); CHECK(t[0].addr == 0x3100016Cull && t[0].len == 4); CHECK(t[1].addr == 0x3100017Cull); CHECK(t[2].addr == 0x31000180ull && t[2].len == 4);   // E3n set
      c2.ctrlAddr = 0x31000004ull; CHECK(!mwTargets(e, c2, 2, t));   // not 8-byte aligned: not a heap object, refused
      c2.ctrlAddr = 0x31000001ull; CHECK(!mwTargets(e, c2, 2, t)); MgrResult c0; CHECK(!mwTargets(e, c0, 2, t)); }
    { MwTable t; mwClear(t); bool nw = false;
      int a = mwRecord(t, 0, 0x9B1234, 3, 100, &nw, 77); CHECK(a == 0 && nw);
      int b = mwRecord(t, 0, 0x9B1234, 0, 250, &nw); CHECK(b == 0 && !nw);
      int c = mwRecord(t, 0, 0x6D676, 1, 300, &nw); CHECK(c == 1 && nw);
      mwAddHint(t, 0, a, 0xDF99E); mwAddHint(t, 0, a, 0x6EBBE);
      CHECK(t.h[0][0].n == 2 && t.h[0][0].first == 3 && t.h[0][0].last == 0 && t.h[0][0].tLast == 250 && t.total[0] == 3);
      std::string s = mwReport(t, 2, 25.0, false);
      CHECK(s.find("info mask +0x170: 3 write(s) from 2 place(s)") != std::string::npos);
      CHECK(mwReport(t, 1, 1, false, 2).find("controller slot 1 state +0x180: 0 write(s)") != std::string::npos);
      CHECK(s.find("after game code +0x9B1234: 2 time(s), first at +0.1 s wrote 0x3, last at +0.2 s wrote 0x0; callers (INFERRED, from the stack) +0xDF99E +0x6EBBE") != std::string::npos);
      CHECK(s.find("manager flags +0x224: 0 write(s) from 0 place(s)") != std::string::npos && s.find("nothing wrote it while watched") != std::string::npos);
      CHECK(s.find("+0x6EBBE; first on thread 77") != std::string::npos);
      { char w[24]; mwClassify(1, 0x140000000ull, 0x2000000ull, w, sizeof w); CHECK(!strcmp(w, "0x1"));
        mwClassify(0x140123456ull, 0x140000000ull, 0x2000000ull, w, sizeof w); CHECK(!strcmp(w, "+0x123456"));
        mwClassify(0x1F2A3B4C5D6ull, 0x140000000ull, 0x2000000ull, w, sizeof w); CHECK(!strcmp(w, "ptr"));
        mwClassify(0xFFFF800000000000ull, 0x140000000ull, 0x2000000ull, w, sizeof w); CHECK(!strcmp(w, "big")); }
      mwSetInfo(t, 0, a, 0x5432, "rax=0x1 rcx=ptr");
      CHECK(mwReport(t, 1, 60.0, false, 2).find("started at game code +0x5432; registers at the first hit: rax=0x1 rcx=ptr") != std::string::npos);
      CHECK(s.find("0x32000000") == std::string::npos);             // no heap address in the text
      CHECK(s.find("0x9B1234") < s.find("0x6D676"));                // most frequent place first
      for (int i = 0; i < MW_PLACES + 3; i++) mwRecord(t, 1, 0x1000 + i, 0, 0, &nw);
      CHECK(t.overflow[1] == 3); CHECK(mwReport(t, 1, 1, true).find("more places than kept") != std::string::npos);
      CHECK(mwReport(t, 1, 1, true).find("ended early") != std::string::npos); }
    { uint8_t ok1[8] = {0, 0, 0, 0xE8, 1, 2, 3, 4}, ok2[8] = {0, 0, 0xFF, 0x15, 1, 2, 3, 4}, no[8] = {0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90};
      CHECK(mwLooksLikeReturn(ok1)); CHECK(mwLooksLikeReturn(ok2)); CHECK(!mwLooksLikeReturn(no)); }
    { MwState st; MgrResult a = good(0x1000, 0x2000), b = good(0x3000, 0x4000), none;
      { MwState s2; MgrResult c1; c1.ctrlAddr = 0x5000; MgrResult c2b; c2b.ctrlAddr = 0x6000;                       // E3n: a window per new controller
        CHECK(mwNext(s2, c1, 0, false, 2) == MW_ARM); s2.active = true; s2.have = true; mwObjects(c1, 2, &s2.mgr, &s2.info); s2.startMs = s2.lastArmMs = 0;
        CHECK(mwNext(s2, c1, 100, false, 2) == MW_NONE); CHECK(mwNext(s2, c2b, 100, false, 2) == MW_END);
        CHECK(mwNext(s2, none, 100, false, 2) == MW_NONE);
        c1.manager = 1; c1.vtable = 2; c1.mgrAddr = 0x7000; CHECK(mwNext(s2, c1, 200, false, 2) == MW_NONE);       // the manager shows up after the controller: same window
        MgrResult c1b = c1; c1b.mgrAddr = 0x8000; CHECK(mwNext(s2, c1b, 300, false, 2) == MW_END);                  // a rebuilt manager on the same controller: new window
        s2.lastArmMs = 25000; CHECK(mwNext(s2, c1, 25000, false, 2) == MW_NONE);                                                           // set 2 windows last 60 s
        s2.lastArmMs = 25000; CHECK(mwNext(s2, c1, 25400, false, 2) == MW_NONE); CHECK(mwNext(s2, c1, 25500, false, 2) == MW_REARM); CHECK(mwRearmMs(1) == 2000 && mwRearmMs(2) == 500);
        CHECK(mwNext(s2, c1, 60000, false, 2) == MW_END); CHECK(mwWindowMs(1) == 25000 && mwWindowMs(2) == 60000); }
      CHECK(mwNext(st, none, 0, false) == MW_NONE);                  // no manager: nothing to do
      CHECK(mwNext(st, a, 0, false) == MW_ARM);
      st.active = true; st.have = true; st.mgr = a.mgrAddr; st.info = a.infoAddr; st.startMs = 0; st.lastArmMs = 0; st.windows = 1;
      CHECK(mwNext(st, a, 1000, false) == MW_NONE);
      CHECK(mwNext(st, a, 2500, false) == MW_REARM);
      CHECK(mwNext(st, a, 2500, true) == MW_END);                    // too busy
      CHECK(mwNext(st, a, MW_WINDOW_MS, false) == MW_END);           // time is up
      CHECK(mwNext(st, b, 3000, false) == MW_END);                   // a new manager ends the window
      st.active = false; CHECK(mwNext(st, a, MW_WINDOW_MS + 5, false) == MW_NONE);   // same manager: no second window
      CHECK(mwNext(st, b, MW_WINDOW_MS + 5, false) == MW_ARM);
      st.windows = MW_MAX_WINDOWS; CHECK(mwNext(st, b, MW_WINDOW_MS + 5, false) == MW_NONE); }
    // the files must never write into the game: debug registers only
    for (const char *fn : { "../jo_mgrwatch.h", "../jo_mgrwatch_win.h" }) {
      std::ifstream in(fn); std::stringstream ss; ss << in.rdbuf(); std::string s = ss.str(); size_t at = s.find("#pragma once"); if (at == std::string::npos) { CHECK(false); continue; } s = s.substr(at);
      std::string code; std::istringstream is(s); std::string ln; while (std::getline(is, ln)) { size_t c = ln.find("//"); code += (c == std::string::npos ? ln : ln.substr(0, c)) + "\n"; }
      const char *bad[] = {"WriteProcessMemory", "VirtualProtect", "memcpy", "SetStatus", "NtWrite", "CreateRemoteThread", "*(uint"};
      for (auto b : bad) CHECK(code.find(b) == std::string::npos); }
    printf(fails ? "FAILED %d of %d\n" : "mgrwatch tests: %d passed, 0 failed\n", fails ? fails : total, total); return fails ? 1 : 0;
}
