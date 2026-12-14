// SPDX-License-Identifier: GPL-3.0-only WITH LicenseRef-JO-Steamworks-MGSV-exception
// Copyright (C) 2026 Hound Protocol and contributors
// Probe 6-1A "prove it": a guided routine (F11, or Back+Start on a controller) that finds which numbers in the game's
// memory are the player's position, facing, camera, stance and movement state, the frame counter, the game clock,
// the pause flag and the area, and checks each finding with tests that must agree. Read-only: it reads the game's own
// writable data (and memory those fields point to), writes nothing into the game and calls none of its code.
//
// How: two discovery steps (stand still, walk) find the 4 KB pages that change only while moving and the pages that
// change all the time, as in 6-0B. Those pages, plus the pages that pointers in the moving pages lead to, are then
// read 10 times a second through cued steps. For every 4-byte field the routine keeps, per step: first and last
// value, how often it changed, the sum of its changes, its biggest single jump, its smallest and biggest value. At the
// end each field is scored, and the loader writes one verdict line per finding, with the values for the few best.
// Values are logged only for those fields (the lead's decision for 6-1A); positions and counts for everything else.
// Written from scratch (HP-POL-003).
#pragma once
#include <cmath>

static volatile LONG g_loadEnds = 0;        // raised by the loader's automatic LOAD markers (for the teleport step)

enum { K_DSTILL, K_DWALK, K_STILL, K_WALK, K_SPRINT, K_BACK, K_TURN, K_CAMERA, K_CROUCH, K_PRONE, K_STAND, K_MENU, K_MENUBACK, K_TELEPORT, K_RIDE, K_SLOW, K_AIM, K_WEAPON };
struct PvStep { int kind, secs; bool optional; const char *head, *detail; };
static const PvStep kPv[] = {
    { K_DSTILL, 8, false, "STAND STILL", "finding what moves" },
    { K_DWALK, 8, false, "JOG FORWARD", "normal pace, don't sprint" },
    { K_STILL, 6, false, "STAND STILL", "hands off" },
    { K_WALK, 8, false, "JOG FORWARD", "normal pace, straight" },
    { K_STILL, 5, false, "STAND STILL", "hands off" },
    { K_SLOW, 8, false, "WALK SLOWLY", "half stick or the walk key" },
    { K_STILL, 5, false, "STAND STILL", "hands off" },
    { K_SPRINT, 8, false, "SPRINT FORWARD", "the same way" },
    { K_STILL, 5, false, "STAND STILL", "hands off" },
    { K_BACK, 20, false, "BACK TO THE START", "where the walk began" },
    { K_STILL, 5, false, "STAND STILL", "hands off" },
    { K_TURN, 12, false, "TURN AROUND ONCE", "in place, full circle" },
    { K_CAMERA, 10, false, "MOVE ONLY THE CAMERA", "Snake stays still" },
    { K_CROUCH, 6, false, "CROUCH", "and stay" },
    { K_PRONE, 6, false, "LIE DOWN", "and stay" },
    { K_STAND, 6, false, "STAND UP", "and stay" },
    { K_MENU, 8, false, "OPEN THE iDROID", "and wait" },
    { K_MENUBACK, 5, false, "CLOSE IT", "stand still" },
    { K_MENU, 12, true, "OPEN THE iDROID AGAIN", "switch between its tabs: map, mission, system \xC2\xB7 F11 skips" },
    { K_MENUBACK, 5, true, "CLOSE IT", "stand still \xC2\xB7 F11 skips" },
    { K_AIM, 8, true, "AIM", "hold the aim button, then let go \xC2\xB7 F11 skips" },
    { K_WEAPON, 8, true, "SWITCH WEAPON", "change it and change back \xC2\xB7 F11 skips" },
    { K_WEAPON, 14, true, "LOOK THROUGH THE BINOCULARS", "zoom in and out, then lower them \xC2\xB7 F11 skips" },
    { K_AIM, 8, true, "HIDE AGAINST A WALL", "stand against a wall and stay \xC2\xB7 F11 skips" },
    { K_WEAPON, 14, true, "GET INTO A VEHICLE", "jeep, truck or helicopter, then get out \xC2\xB7 F11 skips" },
    { K_TELEPORT, 60, true, "FAST TRAVEL OR RELOAD", "checkpoint or heli \xC2\xB7 F11 skips" },
    { K_RIDE, 25, true, "RIDE A HORSE OR JEEP", "F11 skips" },
};
static const int PV_N = sizeof kPv / sizeof kPv[0];

struct PvStat { uint32_t first, last; uint16_t changes, ups; float sumAbs, maxJump, lo, hi; };

struct PvState {
    volatile bool on = false; volatile int step = -1; ULONGLONG stepActiveMs = 0, lastTick = 0, lastLook = 0, flashUntil = 0;
    volatile bool paused = false; int redos = 0, redoTotal = 0, redoStep = -1; bool skipped[PV_N] = {}; bool done[PV_N] = {};
    // discovery (steps 0-1): page fingerprints of all writable pages of the exe
    std::vector<uint32_t> dRva; std::vector<uint64_t> dPrev; std::vector<uint16_t> dStill, dMove; int dLooks[2] = {}; bool dPrimed = false;
    // the watched pages (absolute addresses) and their fields
    std::vector<uintptr_t> pages; std::vector<int> pageKind;          // 0 always, 1 moving, 2 pointed to, 3 named
    std::vector<uint32_t> prev; std::vector<PvStat> st;                // st[step * fields + i]
    int samples[PV_N] = {}; ULONGLONG stepMs[PV_N] = {};
    std::vector<int> walkCand;                                         // fields that changed while walking, not standing
    int loadsAtStep = 0; ULONGLONG loadSeenAt = 0;
    size_t fields() const { return pages.size() * 1024; }
};
static PvState g_pv;
// What the window and the live view show (written by the worker, read by the window thread)
static char g_pvFlash[48] = "";
static uint32_t g_pvLiveRva = 0;   // 6-2B: the chosen position's place in the exe (0: a heap object), shared with the partner
static uintptr_t g_pvLive[3][3] = {}; static int g_pvLiveN = 0; static volatile int g_pvLiveShow = 0;   // F8: 0 off, 1-3 a candidate
// For the HUD (0.6.0): each verdict's outcome, -1 not checked (step skipped), 0 nothing found, 1 found; and when they landed
enum { PR_POSITION, PR_FACING, PR_CAMERA, PR_STANCE, PR_MOVEMENT, PR_FRAMES, PR_CLOCK, PR_PAUSE, PR_AREA, PR_N };
static volatile signed char g_pvRes[PR_N]; static volatile ULONGLONG g_pvResAt = 0;

static int pvSecs(int i) { return kPv[i].secs * g_p6Plan.scale / 100; }
static bool pvFloatOk(uint32_t u) { float f; memcpy(&f, &u, 4); return std::isfinite(f) && fabsf(f) < 1e7f; }
static float pvF(uint32_t u) { float f; memcpy(&f, &u, 4); return f; }

static void pvDiscoverLook(int phase) {
    BYTE *b = p6Base(); auto *nt = p6Nt(); if (!nt) return;
    P6Map m; m.build(b, b + nt->OptionalHeader.SizeOfImage);
    bool first = !g_pv.dPrimed; g_pv.dPrimed = true;   // 0.4.1: the first look only takes the starting values (0.4.0 never left it)
    for (size_t i = 0; i < g_pv.dRva.size(); i++) {
        uint64_t h = 0xDEAD; p6PageM(m, b + g_pv.dRva[i], &h);
        if (!first && h != g_pv.dPrev[i]) { auto &c = phase ? g_pv.dMove[i] : g_pv.dStill[i]; if (c < 65535) c++; }
        g_pv.dPrev[i] = h;
    }
    if (!first) g_pv.dLooks[phase]++;
}
static bool pvRwPrivate(uintptr_t a) {
    if (a < 0x10000 || a > 0x7FFFFFFF0000ULL || (a & 7)) return false;
    MEMORY_BASIC_INFORMATION mi;
    return VirtualQuery((void *)a, &mi, sizeof mi) && mi.State == MEM_COMMIT && mi.Type != MEM_IMAGE && ((mi.Protect & 0xff) == PAGE_READWRITE || (mi.Protect & 0xff) == PAGE_WRITECOPY);
}
// After discovery: pages that change only while moving, pages that change all the time, and where the moving pages' pointers lead
// 6-2A: fixed places Ghidra tied to the camera and the local player (exe offsets, 1.0.15.4); their pages are watched
// in every run and each gets a verdict line, so a run shows whether they move with the camera or the player
static const struct { uint32_t rva; const char *what; } kPvNamed[] = {
    { 0x2ba1670, "camera selector A" }, { 0x2ba17a8, "camera selector B" }, { 0x2ba17e0, "camera direction A" },
    { 0x2ba1918, "camera direction B" }, { 0x2b49330, "local player" } };
static int pvBuildWatch() {
    BYTE *b = p6Base(); g_pv.pages.clear(); g_pv.pageKind.clear();
    auto add = [](uintptr_t a, int k) { for (uintptr_t x : g_pv.pages) if (x == a) return; g_pv.pages.push_back(a); g_pv.pageKind.push_back(k); };
    int moving = 0, always = 0;
    for (size_t i = 0; i < g_pv.dRva.size() && moving < 16; i++) if (g_pv.dMove[i] >= 2 && g_pv.dStill[i] == 0) { add((uintptr_t)(b + g_pv.dRva[i]), 1); moving++; }
    for (size_t i = 0; i < g_pv.dRva.size() && always < 16; i++) if (g_pv.dStill[i] * 2 >= g_pv.dLooks[0] && g_pv.dStill[i]) { add((uintptr_t)(b + g_pv.dRva[i]), 0); always++; }
    int targets = 0; size_t movingPages = g_pv.pages.size();
    for (int pass = 1; pass >= 0; pass--)   // the moving pages' pointers first, then the always-changing pages'
    for (size_t p = 0; p < movingPages && targets < 24; p++) {
        if (g_pv.pageKind[p] != pass) continue;
        for (int k = 0; k < 512 && targets < 24; k++) {
            uint64_t v; memcpy(&v, (void *)(g_pv.pages[p] + k * 8), 8);
            if (pvRwPrivate((uintptr_t)v)) { uintptr_t pg = (uintptr_t)v & ~(uintptr_t)0xFFF; size_t before = g_pv.pages.size(); add(pg, 2); if (g_pv.pages.size() > before) targets++; }
        }
    }
    int named = 0;
    for (auto &nm : kPvNamed) {
        uintptr_t pg = ((uintptr_t)b + nm.rva) & ~(uintptr_t)0xFFF; MEMORY_BASIC_INFORMATION mi;
        if (VirtualQuery((void *)pg, &mi, sizeof mi) && mi.State == MEM_COMMIT && p6Readable(mi.Protect)) { size_t before = g_pv.pages.size(); add(pg, 3); if (g_pv.pages.size() > before) named++; }
    }
    size_t n = g_pv.fields();
    g_pv.prev.assign(n, 0); g_pv.st.assign(n * PV_N, PvStat{});
    for (size_t f = 0; f < n; f++) memcpy(&g_pv.prev[f], (void *)(g_pv.pages[f / 1024] + (f % 1024) * 4), 4);
    logf("probe6: prove: watching %zu pages: %d change only while moving, %d all the time, %d reached through their pointers, %d named (camera, local player)", g_pv.pages.size(), moving, always, targets, named);
    return moving;
}
// One look at the watched pages during step s (pages that vanished are skipped for that look)
static void pvLook(int s) {
    size_t n = g_pv.fields(); PvStat *S = &g_pv.st[s * n]; bool first = g_pv.samples[s] == 0;
    for (size_t p = 0; p < g_pv.pages.size(); p++) {
        if (g_pv.pageKind[p] == 2) { MEMORY_BASIC_INFORMATION mi; if (!VirtualQuery((void *)g_pv.pages[p], &mi, sizeof mi) || mi.State != MEM_COMMIT || !p6Readable(mi.Protect)) continue; }
        const uint32_t *v = (const uint32_t *)g_pv.pages[p];
        for (int k = 0; k < 1024; k++) {
            size_t f = p * 1024 + k; uint32_t u = v[k]; PvStat &x = S[f];
            if (first) { x.first = u; x.lo = x.hi = pvF(u); }
            else if (u != g_pv.prev[f]) {
                x.changes++;
                if ((int32_t)u > (int32_t)g_pv.prev[f]) x.ups++;
                if (pvFloatOk(u) && pvFloatOk(g_pv.prev[f])) { float d = fabsf(pvF(u) - pvF(g_pv.prev[f])); x.sumAbs += d; if (d > x.maxJump) x.maxJump = d; }
            }
            if (pvFloatOk(u)) { float fv = pvF(u); if (fv < x.lo || !pvFloatOk(x.first)) x.lo = fv; if (fv > x.hi) x.hi = fv; }
            x.last = u; g_pv.prev[f] = u;
        }
    }
    g_pv.samples[s]++;
}
static const PvStat &pvS(int s, size_t f) { return g_pv.st[s * g_pv.fields() + f]; }
static int pvStepOf(int kind, int nth = 0) { for (int i = 0; i < PV_N; i++) if (kPv[i].kind == kind && nth-- == 0) return i; return -1; }
static bool pvStillStep(int i) { return kPv[i].kind == K_STILL; }
static bool pvChecked(int i) { return g_pv.done[i] && !g_pv.skipped[i] && g_pv.samples[i] > 2; }
// The self-check after a step: false = "didn't catch that", the step runs again
static bool pvStepOk(int i) {
    int k = kPv[i].kind;
    if (k == K_DWALK) return pvBuildWatch() > 0;
    if (k == K_WALK) {
        g_pv.walkCand.clear(); int still = i - 1;
        for (size_t f = 0; f < g_pv.fields(); f++) {
            const PvStat &w = pvS(i, f), &st0 = pvS(still, f);
            if (w.changes * 3 >= g_pv.samples[i] && w.sumAbs >= 0.05f && st0.sumAbs <= 0.05f * w.sumAbs && pvFloatOk(w.last) && fabsf(pvF(w.last)) >= 1e-3f) g_pv.walkCand.push_back((int)f);
        }
        return !g_pv.walkCand.empty();
    }
    if (g_pv.walkCand.empty()) return true;
    int moved = 0; for (int f : g_pv.walkCand) if (pvS(i, f).changes > 2) moved++;
    if (k == K_STILL) return true;     // 6-2G: the player object is known; no redo of a STAND STILL (they failed twice on one PC)
    if (k == K_SLOW) return moved * 5 >= (int)g_pv.walkCand.size();                 // 6-2E: half stick moves fewer fields than a jog: a fifth is enough
    if (k == K_SPRINT || k == K_BACK) return moved * 2 >= (int)g_pv.walkCand.size();
    return true;
}
static void pvStartStep(int i) {
    g_pv.step = i; g_pv.stepActiveMs = 0; g_pv.loadsAtStep = g_loadEnds; g_pv.loadSeenAt = 0;
    g_pv.samples[i] = 0; if (!g_pv.st.empty()) memset(&g_pv.st[i * g_pv.fields()], 0, g_pv.fields() * sizeof(PvStat));
    if (i == 0) { g_pv.dLooks[0] = g_pv.dLooks[1] = 0; g_pv.dPrimed = false; std::fill(g_pv.dStill.begin(), g_pv.dStill.end(), 0); std::fill(g_pv.dMove.begin(), g_pv.dMove.end(), 0); }
    logf("probe6: prove: step %d of %d: %s (%s)", i + 1, PV_N, kPv[i].head, kPv[i].detail);
}
static void pvStart() {
    if (g_pv.on) return;
    auto *nt = p6Nt(); if (!nt) return;
    g_pv = PvState();
    IMAGE_SECTION_HEADER *sec = IMAGE_FIRST_SECTION(nt);
    for (unsigned i = 0; i < nt->FileHeader.NumberOfSections; i++) {
        if (!(sec[i].Characteristics & IMAGE_SCN_MEM_WRITE)) continue;
        DWORD size = sec[i].Misc.VirtualSize ? sec[i].Misc.VirtualSize : sec[i].SizeOfRawData;
        for (DWORD off = 0; off < size; off += 4096) g_pv.dRva.push_back(sec[i].VirtualAddress + off);
    }
    g_pv.dPrev.assign(g_pv.dRva.size(), 0); g_pv.dStill.assign(g_pv.dRva.size(), 0); g_pv.dMove.assign(g_pv.dRva.size(), 0);
    g_pv.on = true; g_pv.lastTick = GetTickCount64(); g_pvLiveN = 0; g_pvLiveRva = 0;
    logf("probe6: prove: routine started, %d steps, steps at %d%%, a look every %d ms", PV_N, g_p6Plan.scale, g_p6Plan.sampleMs);
    pvStartStep(0);
}
static void pvSkip() { if (g_pv.on && g_pv.step >= 0 && kPv[g_pv.step].optional) { g_pv.skipped[g_pv.step] = true; g_pv.stepActiveMs = 1ULL << 40; logf("probe6: prove: step %d skipped", g_pv.step + 1); } }

// ---------- the verdicts ----------
static void pvVal(char *o, size_t n, uint32_t u, bool asInt) { if (asInt || !pvFloatOk(u)) snprintf(o, n, "%d", (int32_t)u); else snprintf(o, n, "%.3f", pvF(u)); }
static void pvAt(char *o, size_t n, size_t f) {
    uintptr_t a = g_pv.pages[f / 1024] + (f % 1024) * 4; uintptr_t base = (uintptr_t)p6Base();
    if (g_pv.pageKind[f / 1024] == 2) snprintf(o, n, "heap %p", (void *)a); else snprintf(o, n, "+0x%llx", (unsigned long long)(a - base));
}
static void pvVerdicts() {
    for (int r = 0; r < PR_N; r++) g_pvRes[r] = -1;
    g_pvResAt = GetTickCount64();
    size_t n = g_pv.fields(); if (!n) { for (int r = 0; r < PR_N; r++) g_pvRes[r] = 0; logf("probe6: verdict: nothing watched (the walk found no moving pages)"); return; }
    int W = pvStepOf(K_WALK), SL = pvStepOf(K_SLOW), R = pvStepOf(K_SPRINT), B = pvStepOf(K_BACK), T = pvStepOf(K_TURN), C = pvStepOf(K_CAMERA), TP = pvStepOf(K_TELEPORT);
    int CR = pvStepOf(K_CROUCH), PR = pvStepOf(K_PRONE), ST = pvStepOf(K_STAND), M = pvStepOf(K_MENU), MB = pvStepOf(K_MENUBACK);
    std::vector<int> still; for (int i = 2; i < PV_N; i++) if (pvStillStep(i) && pvChecked(i)) still.push_back(i);
    auto stillAbs = [&](size_t f) { float a = 0; for (int s : still) a += pvS(s, f).sumAbs; return a; };
    auto stillCh = [&](size_t f) { int c = 0; for (int s : still) c += pvS(s, f).changes; return c; };
    // --- position: vectors of three floats in a row, tested together ---
    // 6-2B: test run 16 showed two PCs picking different windows of the same data. A window whose value is 0.000
    // through the whole walk, sprint and way back is padding, not a coordinate: rejected. A window followed by 1.000
    // (x, y, z, w) is the usual shape of a game position: preferred, then the exe's own data over heap objects.
    struct Cand { size_t f; int pass, tests; float sprint, back, jump, hold, mag; bool w1, global; };
    int padded = 0;
    auto zeroAll = [&](size_t f) { for (int s : { W, R, B }) { if (!pvChecked(s)) continue; const PvStat &t = pvS(s, f); if (t.changes || t.first != 0 || t.last != 0) return false; } return true; };
    std::vector<Cand> pos;
    for (size_t f = 0; f + 2 < n; f++) {
        if ((f % 1024) > 1021) continue;
        bool ok = true; for (int k = 0; k < 3; k++) if (!pvFloatOk(pvS(W, f + k).last) || !pvFloatOk(pvS(W, f + k).first)) ok = false;
        if (!ok) continue;
        float wAbs = 0, sAbs = 0; int moving = 0;
        for (int k = 0; k < 3; k++) { wAbs += pvS(W, f + k).sumAbs; sAbs += stillAbs(f + k); if (pvS(W, f + k).changes * 3 >= g_pv.samples[W]) moving++; }
        // 0.4.3: a position is a real place: some value of at least 1, and at least half a unit walked (test run 15:
        // fields near zero in heap objects, and speeds that go back to 0, came out on top)
        float mag = 0; for (int k = 0; k < 3; k++) mag = fmaxf(mag, fmaxf(fabsf(pvF(pvS(W, f + k).first)), fabsf(pvF(pvS(W, f + k).last))));
        if (moving < 2 || wAbs < 0.5f || mag < 1.0f) continue;
        { bool pad = false; for (int k = 0; k < 3; k++) if (zeroAll(f + k)) pad = true; if (pad) { padded++; continue; } }
        Cand c = { f, 0, 0, 0, -1, 0, -1, mag, false, g_pv.pageKind[f / 1024] != 2 };
        if ((f % 1024) + 3 < 1024) { uint32_t a = pvS(W, f + 3).first, z = g_pv.prev[f + 3]; c.w1 = a == 0x3f800000u && z == 0x3f800000u; }
        c.tests++; if (sAbs <= 0.02f * wAbs) c.pass++;                                    // 1 moves only when moving
        if (pvChecked(W + 1)) {                                                            // 2 holds where you stopped (a speed drops to 0)
            float gap = 0, walked = 0;
            for (int k = 0; k < 3; k++) { gap += powf(pvF(pvS(W + 1, f + k).first) - pvF(pvS(W, f + k).last), 2); walked += powf(pvF(pvS(W, f + k).last) - pvF(pvS(W, f + k).first), 2); }
            c.hold = walked > 0 ? sqrtf(gap) / sqrtf(walked) : -1; c.tests++; if (c.hold >= 0 && c.hold <= 0.25f) c.pass++;
        }
        if (pvChecked(R)) { float rAbs = 0; for (int k = 0; k < 3; k++) rAbs += pvS(R, f + k).sumAbs; c.sprint = rAbs / wAbs; c.tests++; if (c.sprint >= 1.3f) c.pass++; }   // 2 faster when sprinting
        if (pvChecked(B) && pvChecked(R)) {                                                // 3 back to the start
            float away = 0, back = 0;
            for (int k = 0; k < 3; k++) { float s0 = pvF(pvS(W, f + k).first); away += powf(pvF(pvS(R, f + k).last) - s0, 2); back += powf(pvF(pvS(B, f + k).last) - s0, 2); }
            away = sqrtf(away); back = sqrtf(back);
            if (away > 0) { c.back = back / away; c.tests++; if (c.back <= 0.5f) c.pass++; }
        }
        if (pvChecked(TP)) {                                                               // 4 jumps on a teleport
            float step = 0, jump = 0; int ch = 0;
            for (int k = 0; k < 3; k++) { step += pvS(W, f + k).sumAbs; ch += pvS(W, f + k).changes; if (pvS(TP, f + k).maxJump > jump) jump = pvS(TP, f + k).maxJump; }
            float per = ch ? step / ch : 0; c.jump = per > 0 ? jump / per : 0; c.tests++; if (c.jump >= 20 && jump > 1) c.pass++;
        }
        pos.push_back(c);
    }
    std::sort(pos.begin(), pos.end(), [](const Cand &a, const Cand &b) {
        if (a.pass != b.pass) return a.pass > b.pass;
        if (a.w1 != b.w1) return a.w1;
        if (a.global != b.global) return a.global;
        return a.jump > b.jump; });
    if (padded) logf("probe6: verdict position: %d windows dropped because one value stayed 0.000 the whole time", padded);
    // drop overlapping vectors (f, f+1 of the same three)
    std::vector<Cand> best; for (auto &c : pos) { bool overlap = false; for (auto &b2 : best) if (c.f + 2 >= b2.f && c.f <= b2.f + 2) overlap = true; if (!overlap) best.push_back(c); if (best.size() >= 3) break; }
    int liveN = 0;
    for (size_t i = 0; i < best.size(); i++) {
        auto &c = best[i]; char at[48], a[4][24], z[4][24]; pvAt(at, sizeof at, c.f);
        for (int k = 0; k < 4; k++) { size_t f = (c.f % 1024) + k < 1024 ? c.f + k : c.f; pvVal(a[k], 24, pvS(W, f).first, false); pvVal(z[k], 24, g_pv.prev[f], false); }
        logf("probe6: verdict position %zu: %s (3 floats) passed %d of %d: moves only when moving, holds when stopped (gap %.0f%% of the walk), sprint %.1fx the walk, back at start %.0f%% of the way out, teleport jump %.0fx a step; %s; at the walk start (%s, %s, %s | next %s), now (%s, %s, %s | next %s)",
             i + 1, at, c.pass, c.tests, c.hold < 0 ? -1.f : c.hold * 100, c.sprint, c.back < 0 ? -1.f : c.back * 100, c.jump,
             c.w1 ? "followed by 1.000 (x, y, z, w)" : "not followed by 1.000", a[0], a[1], a[2], a[3], z[0], z[1], z[2], z[3]);
        if (i == 0) { g_pvLiveRva = c.global ? (uint32_t)(g_pv.pages[c.f / 1024] + (c.f % 1024) * 4 - (uintptr_t)p6Base()) : 0; }
        for (int k = 0; k < 3; k++) g_pvLive[liveN][k] = g_pv.pages[(c.f + k) / 1024] + ((c.f + k) % 1024) * 4;
        liveN++;
    }
    g_pvLiveN = liveN; g_pvRes[PR_POSITION] = liveN ? 1 : 0;
    if (best.empty()) {
        logf("probe6: verdict position: no candidate (no three floats in a row, with a value of at least 1, moved at least half a unit while walking)");
        // 6-2B: why not (Aaron's run in test run 16): the walk's biggest movers, so the next probe knows where to look
        std::vector<std::pair<float, size_t>> mv; for (size_t f = 0; f < n; f++) if (pvFloatOk(pvS(W, f).last)) mv.push_back({ pvS(W, f).sumAbs, f });
        std::sort(mv.begin(), mv.end(), [](const std::pair<float, size_t> &a, const std::pair<float, size_t> &b) { return a.first > b.first; });
        logf("probe6: verdict position: %zu pages watched, %d looks while walking", g_pv.pages.size(), g_pv.samples[W]);
        for (size_t i = 0; i < mv.size() && i < 5 && mv[i].first > 0; i++) {
            char at[48], a[24], z[24]; pvAt(at, sizeof at, mv[i].second); pvVal(a, 24, pvS(W, mv[i].second).first, false); pvVal(z, 24, pvS(W, mv[i].second).last, false);
            logf("probe6: verdict position near miss %zu: %s moved %.2f while walking (%s -> %s)", i + 1, at, mv[i].first, a, z);
        }
    }
    // --- facing: one full circle while turning, little change while walking straight or moving only the camera ---
    if (pvChecked(T)) {
        int shown = 0;
        for (size_t f = 0; f < n && shown < 3; f++) {
            const PvStat &t = pvS(T, f); if (!pvFloatOk(t.last) || t.changes * 3 < g_pv.samples[T]) continue;
            float range = t.hi - t.lo, ret = fabsf(pvF(t.last) - pvF(t.first));
            bool rad = range > 5.0f && range < 6.8f, deg = range > 290 && range < 370, wrap = t.maxJump > 4.5f && t.maxJump < 6.8f;
            if (!(rad || deg || wrap)) continue;
            if (pvChecked(W) && pvS(W, f).sumAbs > 0.3f * t.sumAbs) continue;
            char at[48], a[24], z[24]; pvAt(at, sizeof at, f); pvVal(a, 24, t.first, false); pvVal(z, 24, t.last, false);
            logf("probe6: verdict facing: %s ranged %.2f (%s) while turning, back within %.2f; camera step changed it %s; values %s to %s",
                 at, range, deg ? "degrees" : "radians", ret, pvChecked(C) && pvS(C, f).changes > 2 ? "too" : "not", a, z);
            shown++;
        }
        if (!shown) logf("probe6: verdict facing: no field made one full circle");
        g_pvRes[PR_FACING] = shown ? 1 : 0;
    }
    // --- camera: changes when only the camera moves, still otherwise ---
    if (pvChecked(C)) {
        int cnt = 0; std::string list;
        for (size_t f = 0; f < n; f++) if (pvS(C, f).changes * 2 >= g_pv.samples[C] && stillCh(f) == 0 && pvFloatOk(pvS(C, f).last)) { if (++cnt <= 6) { char at[48]; pvAt(at, sizeof at, f); list += (list.empty() ? "" : " ") + std::string(at); } }
        logf("probe6: verdict camera: %d fields move with the camera only%s%s", cnt, cnt ? ", first: " : "", list.c_str());
        g_pvRes[PR_CAMERA] = cnt ? 1 : 0;
    }
    // --- stance: a small whole number, steady in each of crouch, prone and stand, different in each ---
    if (pvChecked(CR) && pvChecked(PR) && pvChecked(ST)) {
        int shown = 0;
        for (size_t f = 0; f < n && shown < 3; f++) {
            int32_t c = (int32_t)pvS(CR, f).last, p = (int32_t)pvS(PR, f).last, s = (int32_t)pvS(ST, f).last;
            if (c < 0 || p < 0 || s < 0 || c > 64 || p > 64 || s > 64 || c == p || p == s || c == s) continue;
            if (pvS(CR, f).changes > 3 || pvS(PR, f).changes > 3 || pvS(ST, f).changes > 3) continue;
            bool sameStill = true; for (int st2 : still) if ((int32_t)pvS(st2, f).last != s) sameStill = false;
            if (!sameStill) continue;
            char at[48]; pvAt(at, sizeof at, f); logf("probe6: verdict stance: %s = %d standing, %d crouching, %d prone", at, s, c, p); shown++;
        }
        if (!shown) logf("probe6: verdict stance: no small number matched the three stances");
        g_pvRes[PR_STANCE] = shown ? 1 : 0;
    }
    // --- movement state: a small whole number, steady within still, walk and sprint, different between them ---
    if (pvChecked(W) && pvChecked(R)) {
        int shown = 0, S0 = still.empty() ? -1 : still[0];
        for (size_t f = 0; f < n && shown < 3 && S0 >= 0; f++) {
            int32_t a = (int32_t)pvS(S0, f).last, w = (int32_t)pvS(W, f).last, r = (int32_t)pvS(R, f).last;
            if (a < 0 || w < 0 || r < 0 || a > 255 || w > 255 || r > 255 || a == w || w == r || a == r) continue;
            if (pvS(S0, f).changes > 1 || pvS(W, f).changes > 4 || pvS(R, f).changes > 4) continue;
            char at[48]; pvAt(at, sizeof at, f); logf("probe6: verdict movement state: %s = %d still, %d walking, %d sprinting", at, a, w, r); shown++;
        }
        // 6-2D: the same with the slow walk: still, slow walk, jog and sprint all different (the game has three paces)
        int shown4 = 0;
        if (pvChecked(SL))
            for (size_t f = 0; f < n && shown4 < 3 && S0 >= 0; f++) {
                int32_t a = (int32_t)pvS(S0, f).last, sl = (int32_t)pvS(SL, f).last, w = (int32_t)pvS(W, f).last, r = (int32_t)pvS(R, f).last;
                if (a < 0 || sl < 0 || w < 0 || r < 0 || a > 255 || sl > 255 || w > 255 || r > 255) continue;
                if (a == sl || a == w || a == r || sl == w || sl == r || w == r) continue;
                if (pvS(S0, f).changes > 1 || pvS(SL, f).changes > 4 || pvS(W, f).changes > 4 || pvS(R, f).changes > 4) continue;
                char at[48]; pvAt(at, sizeof at, f); logf("probe6: verdict movement state (three paces): %s = %d still, %d walking slowly, %d jogging, %d sprinting", at, a, sl, w, r); shown4++;
            }
        else logf("probe6: verdict movement state (three paces): the slow walk was not measured");
        if (pvChecked(SL) && !shown4) logf("probe6: verdict movement state (three paces): no small number told still, slow walk, jog and sprint apart");
        shown += shown4;
        if (!shown) logf("probe6: verdict movement state: no small number told still, walk and sprint apart");
        g_pvRes[PR_MOVEMENT] = shown ? 1 : 0;
    }
    // --- frame counter and game clock: rise steadily while standing still; freeze or not in the menu ---
    {
        int fc = 0, ck = 0;
        for (size_t f = 0; f < n; f++) {
            bool allUp = !still.empty(); double rate = 0; int rates = 0; bool isInt = true;
            for (int s : still) {
                const PvStat &x = pvS(s, f); int32_t d = (int32_t)(x.last - x.first);
                if (x.changes + 2 < g_pv.samples[s] || x.ups < x.changes || d <= 0) { allUp = false; break; }
                double secs = g_pv.stepMs[s] / 1000.0; if (secs <= 0) { allUp = false; break; }
                if (pvFloatOk(x.last) && pvFloatOk(x.first) && fabsf(pvF(x.last)) > 1e-3f && pvF(x.last) > pvF(x.first) && (x.last >> 23) != 0) isInt = isInt && (d < 100000);
                rate += d / secs; rates++;
            }
            if (!allUp || !rates) continue;
            rate /= rates;
            char at[48]; pvAt(at, sizeof at, f);
            bool frozen = pvChecked(M) && pvS(M, f).changes == 0;
            if (rate >= 20 && rate <= 400 && fc < 3) { logf("probe6: verdict frame counter: %s rises %.1f a second while standing (%s in the iDroid)", at, rate, frozen ? "frozen" : "still rising"); fc++; }
            else if (ck < 3) {
                float a = 0, b2 = 0; int k = 0; for (int s : still) { a += pvF(pvS(s, f).last) - pvF(pvS(s, f).first); b2 += g_pv.stepMs[s] / 1000.f; k++; }
                if (pvFloatOk(pvS(still[0], f).last) && b2 > 0 && a / b2 > 0.001f) { logf("probe6: verdict clock: %s (float) rises %.3f a second (%s in the iDroid), now %.3f", at, a / b2, frozen ? "frozen" : "still running", pvF(g_pv.prev[f])); ck++; }
            }
        }
        if (!fc) logf("probe6: verdict frame counter: none found in the watched pages");
        g_pvRes[PR_FRAMES] = fc ? 1 : 0; g_pvRes[PR_CLOCK] = ck ? 1 : 0;
    }
    // --- pause flag: steady and different while the iDroid is open ---
    if (pvChecked(M) && pvChecked(MB)) {
        int shown = 0;
        for (size_t f = 0; f < n && shown < 3; f++) {
            int32_t m = (int32_t)pvS(M, f).last, b2 = (int32_t)pvS(MB, f).last;
            if (m == b2 || m < 0 || m > 16 || b2 < 0 || b2 > 16 || pvS(M, f).changes > 2 || pvS(MB, f).changes > 2) continue;
            bool same = true; for (int s : still) if ((int32_t)pvS(s, f).last != b2) same = false;
            if (!same) continue;
            char at[48]; pvAt(at, sizeof at, f); logf("probe6: verdict pause: %s = %d with the iDroid open, %d in play", at, m, b2); shown++;
        }
        if (!shown) logf("probe6: verdict pause: no small number marked the open iDroid");
        g_pvRes[PR_PAUSE] = shown ? 1 : 0;
    }
    // --- area: changes on the teleport only ---
    if (pvChecked(TP)) {
        int shown = 0;
        for (size_t f = 0; f < n && shown < 3; f++) {
            const PvStat &t = pvS(TP, f); if (t.changes < 1 || t.changes > 3) continue;
            bool calm = true; for (int s = 2; s < PV_N; s++) if (s != TP && pvChecked(s) && pvS(s, f).changes) calm = false;
            int32_t a = (int32_t)t.first, b2 = (int32_t)t.last; if (!calm || a == b2 || a < 0 || b2 < 0 || a > 100000 || b2 > 100000) continue;
            char at[48]; pvAt(at, sizeof at, f); logf("probe6: verdict area: %s changed %d -> %d on the teleport and nowhere else", at, a, b2); shown++;
        }
        if (!shown) logf("probe6: verdict area: no field changed only on the teleport");
        g_pvRes[PR_AREA] = shown ? 1 : 0;
    }
    // --- 6-2A: the named places from the exe analysis ---
    {
        uintptr_t base = (uintptr_t)p6Base();
        auto ch = [&](int s, size_t f) { return s >= 0 && pvChecked(s) ? (int)pvS(s, f).changes : -1; };
        for (auto &nm : kPvNamed) {
            uintptr_t a = base + nm.rva, pg = a & ~(uintptr_t)0xFFF; long p = -1;
            for (size_t i = 0; i < g_pv.pages.size(); i++) if (g_pv.pages[i] == pg) p = (long)i;
            if (p < 0) { logf("probe6: verdict named %s (+0x%x): not readable", nm.what, nm.rva); continue; }
            size_t f = (size_t)p * 1024 + (a & 0xFFF) / 4; char v0[24], v1[24];
            pvVal(v0, sizeof v0, pvS(W, f).first, false); pvVal(v1, sizeof v1, g_pv.prev[f], false);
            logf("probe6: verdict named %s (+0x%x): changes standing %d, walking %d, turning %d, camera only %d, iDroid %d; at the walk start %s, now %s (as a whole number %d)",
                 nm.what, nm.rva, stillCh(f), ch(W, f), ch(T, f), ch(C, f), ch(M, f), v0, v1, (int32_t)g_pv.prev[f]);
        }
    }
    int okSteps = 0; for (int i = 0; i < PV_N; i++) if (pvChecked(i) || (g_pv.done[i] && i < 2)) okSteps++;
    logf("probe6: prove: done, %d of %d steps measured, %d redone, %zu fields watched", okSteps, PV_N, g_pv.redoTotal, n);
}

// F6 (0.6.1): forget the routine, its verdicts and the found positions
static void pvReset() {
    bool was = g_pv.on; g_pv.on = false; g_pv.step = -1;
    g_pv = PvState(); g_pvLiveN = 0; g_pvLiveRva = 0; g_pvLiveShow = 0; g_pvResAt = 0;
    if (was) logf("probe6: prove: routine stopped (reset)");
}
// Called every 100 ms by the worker. Returns 1 on a step change, 2 on a redo, 3 when done (for the sounds).
static int pvTick(bool front) {
    if (!g_pv.on) return 0;
    ULONGLONG now = GetTickCount64(), dt = now - g_pv.lastTick; g_pv.lastTick = now;
    g_pv.paused = !front;
    if (g_pv.paused) return 0;
    int i = g_pv.step; g_pv.stepActiveMs += dt; g_pv.stepMs[i] += dt;
    int k = kPv[i].kind;
    // 0.4.1: the first second of a step is not measured, so Snake still sliding from the last step is not counted
    bool settled = g_pv.stepActiveMs >= 1000;
    if (k == K_DSTILL || k == K_DWALK) { if (settled && now - g_pv.lastLook >= 1000) { g_pv.lastLook = now; pvDiscoverLook(k == K_DWALK); } }
    else if (settled && now - g_pv.lastLook >= (ULONGLONG)g_p6Plan.sampleMs) { g_pv.lastLook = now; pvLook(i); }
    // the teleport step ends 3 s after the game finished a load (6-2E: was 8 s, and 60 s without a load instead of 120)
    bool end = g_pv.stepActiveMs >= (ULONGLONG)pvSecs(i) * 1000; bool byLoad = false;
    if (k == K_TELEPORT && g_loadEnds != g_pv.loadsAtStep) { if (!g_pv.loadSeenAt) { g_pv.loadSeenAt = now; logf("probe6: prove: load seen after %.0f s, 3 s more", g_pv.stepActiveMs / 1000.0); } if (now - g_pv.loadSeenAt >= 3000) { end = true; byLoad = true; } }
    if (end && k == K_TELEPORT && !g_pv.skipped[i]) logf("probe6: prove: fast travel step ended %s after %.0f s", byLoad ? "by the load" : "by the time limit, no load seen", g_pv.stepActiveMs / 1000.0);
    if (!end) return 0;
    g_pv.done[i] = true;
    bool ok = g_pv.skipped[i] || pvStepOk(i);
    if (!ok && g_pv.redoStep != i) { g_pv.redoStep = i; g_pv.redos = 0; }
    if (!ok && g_pv.redos < 2) {
        g_pv.redos++; g_pv.redoTotal++;
        int back = (k == K_DWALK) ? 0 : (k == K_WALK || k == K_SPRINT || k == K_SLOW) ? i - 1 : i;
        snprintf(g_pvFlash, sizeof g_pvFlash, "REPEAT THE STEP"); g_pv.flashUntil = now + 2500;
        logf("probe6: prove: step %d did not show what it should; again from step %d", i + 1, back + 1);
        pvStartStep(back); return 2;
    }
    if (!ok) logf("probe6: prove: step %d still did not show it after 2 tries; going on", i + 1);
    if (g_pv.redoStep == i) { g_pv.redoStep = -1; g_pv.redos = 0; }
    if (i + 1 >= PV_N) { pvVerdicts(); g_pv.on = false; g_pv.step = -1; g_pv.st.clear(); g_pv.st.shrink_to_fit(); return 3; }
    pvStartStep(i + 1); return 1;
}
// For the window: what to show while the routine runs
static bool pvView(char *head, size_t hn, char *detail, size_t dn, float *progress, bool *moveStep) {
    if (!g_pv.on || g_pv.step < 0) return false;
    int i = g_pv.step; long left = (long)pvSecs(i) - (long)(g_pv.stepActiveMs / 1000); if (left < 0) left = 0;
    if (GetTickCount64() < g_pv.flashUntil) { snprintf(head, hn, "%s", g_pvFlash); snprintf(detail, dn, "didn't catch that \xC2\xB7 %d/%d %s", i + 1, PV_N, kPv[i].head); *progress = -1; *moveStep = false; return true; }
    if (g_pv.paused) { snprintf(head, hn, "PAUSED"); snprintf(detail, dn, "back to the game to go on \xC2\xB7 %d/%d", i + 1, PV_N); *progress = -1; *moveStep = false; return true; }
    snprintf(head, hn, "%s", kPv[i].head);
    snprintf(detail, dn, "%ld s \xC2\xB7 %d/%d \xC2\xB7 %s", left, i + 1, PV_N, (kPv[i].kind == K_TELEPORT && g_pv.loadSeenAt) ? "load seen \xC2\xB7 done in a moment" : kPv[i].detail);
    *progress = (float)i / PV_N + (pvSecs(i) ? (float)g_pv.stepActiveMs / (pvSecs(i) * 1000.f) / PV_N : 0);
    int k = kPv[i].kind; *moveStep = k != K_STILL && k != K_DSTILL && k != K_MENUBACK && k != K_CROUCH && k != K_PRONE && k != K_STAND && k != K_MENU;
    return true;
}
// F8 live view: the chosen position candidate's three values, read now (read-only, only if still readable)
static bool plPosRead(float out[3]);   // 6-2D: jo_player.h; the player object's position, if the object is known and valid
static bool pvLiveReadRaw(int c, float out[3]) {
    if (c < 0 || c >= g_pvLiveN) return false;
    for (int k = 0; k < 3; k++) {
        MEMORY_BASIC_INFORMATION mi; if (!VirtualQuery((void *)g_pvLive[c][k], &mi, sizeof mi) || mi.State != MEM_COMMIT || !p6Readable(mi.Protect)) return false;
        uint32_t u; memcpy(&u, (void *)g_pvLive[c][k], 4); if (!pvFloatOk(u)) return false; out[k] = pvF(u);
    }
    return true;
}
// 6-2D: candidate 0 is the player object whenever one is known (test run 18: SHAK's PC sent the routine's field, z 0.00,
// while the lead's sent the object, so the two never matched); otherwise the routine's pick, as before
static bool pvLiveRead(int c, float out[3]) { if (c == 0 && plPosRead(out)) return true; return pvLiveReadRaw(c, out); }
