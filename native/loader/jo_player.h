// SPDX-License-Identifier: GPL-3.0-only WITH LicenseRef-JO-Steamworks-MGSV-exception
// Copyright (C) 2026 Hound Protocol and contributors
// Probe 6-2D: test run 18 showed the game keeps the player object's address in two fixed places in the exe (+0x2ba04a8 and
// +0x2ba15e0, the same on Proton and Windows), with the position at +0x60 and a direction of length 1 at +0x50. So the
// object is now taken from that pointer every second (no code watch needed, a load moves it and the pointer follows), and
// it always wins over the routine's own field as the position sent to the partner. The code watch stays as the fallback.
// Probe 6-2C "read it the way the game does": test run 17 showed that the game code at [watch] code= (+0x9122a2) runs
// every frame on every PC, and that one of its registers then points at a game object holding Snake's position as
// (x, y, z, 1.0) at a fixed offset (+0xf0). This file takes that object from the code watch's register copies, reads the
// position from it (the same field on every PC, so the partner distance can count), looks for a direction of length 1
// in the same object (facing?) and checks it with a short "turn around" step, and searches the exe for a fixed pointer
// to the object. Read-only throughout: nothing is written into the game. Written from scratch (HP-POL-003).
#pragma once

struct PlState {
    uintptr_t obj = 0; uint32_t off = 0, faceOff = 0, bodyOff = 0; bool bodyGuess = false; int reg = -1;   // the object, where the position and the direction sit in it
    ULONGLONG foundAt = 0, lostAt = 0, lastCheck = 0, quietAt = 0; int finds = 0, losses = 0, ptrFinds = 0;
};
static PlState g_pl;
static const char *kRegName[16] = { "rax", "rbx", "rcx", "rdx", "rsi", "rdi", "rbp", "rsp", "r8", "r9", "r10", "r11", "r12", "r13", "r14", "r15" };

// Read len bytes at a only if Windows says the memory is there and readable
static bool plRead(uintptr_t a, void *out, size_t len) {
    MEMORY_BASIC_INFORMATION mi;
    if (!VirtualQuery((void *)a, &mi, sizeof mi) || mi.State != MEM_COMMIT || !p6Readable(mi.Protect)) return false;
    if (a + len > (uintptr_t)mi.BaseAddress + mi.RegionSize) return false;
    memcpy(out, (void *)a, len); return true;
}
static bool plValid() {
    if (!g_pl.obj) return false;
    float v[4]; if (!plRead(g_pl.obj + g_pl.off, v, 16)) return false;
    return v[3] == 1.0f && fabsf(v[0]) < 1e6f && fabsf(v[1]) < 1e6f && fabsf(v[2]) < 1e6f;
}
// The field's name sent to the partner: "the player object, position at +off" (bit 30 set: not a place in the exe)
static uint32_t plField() { return g_pl.obj ? (0x40000000u | (g_pl.bodyOff ? g_pl.bodyOff : g_pl.off)) : 0; }   // 6-2G: Snake's body when known, else the camera's position

// 6-2D: the position from the player object, only while the object is known and still holds a position
static bool plPosRead(float out[3]) {
    if (!g_pl.obj || g_pl.lostAt) return false;
    if (g_pl.bodyOff) {   // 6-2G: Snake's body: three floats, no 1.0 after them
        float b[3]; if (!plRead(g_pl.obj + g_pl.bodyOff, b, 12)) return false;
        if (!std::isfinite(b[0]) || !std::isfinite(b[1]) || !std::isfinite(b[2]) || fabsf(b[0]) > 1e6f || fabsf(b[1]) > 1e6f || fabsf(b[2]) > 1e6f || (b[0] == 0 && b[1] == 0 && b[2] == 0)) return false;
        memcpy(out, b, 12); return true;
    }
    float v[4]; if (!plRead(g_pl.obj + g_pl.off, v, 16)) return false;
    if (v[3] != 1.0f || fabsf(v[0]) > 1e6f || fabsf(v[1]) > 1e6f || fabsf(v[2]) > 1e6f) return false;
    memcpy(out, v, 12); return true;
}
// 6-2D: the field id this PC sends and compares: the player object when known, else 0
static uint32_t plOwnField() { return g_pl.obj && !g_pl.lostAt ? plField() : 0; }

// Facing as an angle in degrees (0..360) from the direction's x and z, if the object has one
static bool plFacing(float *deg, float v[3]) {
    if (!g_pl.obj || !g_pl.faceOff) return false;
    float f[3]; if (!plRead(g_pl.obj + g_pl.faceOff, f, 12)) return false;
    float len = sqrtf(f[0] * f[0] + f[1] * f[1] + f[2] * f[2]); if (len < .9f || len > 1.1f) return false;
    if (v) memcpy(v, f, 12);
    float a = atan2f(f[0], f[2]) * 57.2957795f; *deg = a < 0 ? a + 360 : a; return true;
}

// ---- the fixed pointer search: where in the exe is the player object's address kept? ----
static void plPointers() {
    if (!g_pl.obj) return;
    ULONGLONG t0 = GetTickCount64(); int direct = 0, chained = 0; uintptr_t base = (uintptr_t)p6Base();
    auto *nt = p6Nt(); if (!nt) return;
    IMAGE_SECTION_HEADER *sec = IMAGE_FIRST_SECTION(nt);
    // 1. the object's address stored as is in the exe's own data
    for (unsigned i = 0; i < nt->FileHeader.NumberOfSections && direct < 8; i++) {
        if (!(sec[i].Characteristics & IMAGE_SCN_MEM_WRITE)) continue;
        uintptr_t a = base + sec[i].VirtualAddress, end = a + (sec[i].Misc.VirtualSize ? sec[i].Misc.VirtualSize : sec[i].SizeOfRawData);
        while (a < end && direct < 8) {
            MEMORY_BASIC_INFORMATION mi; if (!VirtualQuery((void *)a, &mi, sizeof mi)) break;
            uintptr_t rEnd = (uintptr_t)mi.BaseAddress + mi.RegionSize; if (rEnd > end) rEnd = end;
            if (mi.State == MEM_COMMIT && p6Readable(mi.Protect))
                for (uintptr_t q = (a + 7) & ~(uintptr_t)7; q + 8 <= rEnd && direct < 8; q += 8)
                    if (*(uintptr_t *)q == g_pl.obj) { logf("probe6: verdict pointer: +0x%llx holds the player object", (unsigned long long)(q - base)); direct++; }
            a = rEnd;
        }
    }
    // 2. one step away from the exe place the position code keeps next to the object (r13 = +0x20a0ea8 on both PCs)
    static const uint32_t kNear[] = { 0x20a0ea8 };
    for (uint32_t rva : kNear) {
        uintptr_t at = base + rva; uintptr_t slots[512];
        if (!plRead(at, slots, sizeof slots)) { logf("probe6: verdict pointer: +0x%x not readable", rva); continue; }
        for (int i = 0; i < 512 && chained < 8; i++) {
            uintptr_t p = slots[i]; if (p < 0x10000 || (p & 7)) continue;
            if (p == g_pl.obj) { logf("probe6: verdict pointer: [+0x%x + 0x%x] is the player object", rva, i * 8); chained++; continue; }
            uintptr_t inner[256]; if (!plRead(p, inner, sizeof inner)) continue;
            for (int k = 0; k < 256 && chained < 8; k++)
                if (inner[k] == g_pl.obj) { logf("probe6: verdict pointer: [[+0x%x + 0x%x] + 0x%x] is the player object", rva, i * 8, k * 8); chained++; }
        }
    }
    logf("probe6: verdict pointer: %d direct, %d one step away (%llu ms)%s", direct, chained, (unsigned long long)(GetTickCount64() - t0),
         direct + chained ? "" : ": none found; the object is reached some other way");
}

// ---- from the code watch: which register points at the object, and where the position and the direction sit ----
static void plFromSnaps(const WcSnap *sn, int n) {
    int bestReg = -1; uint32_t bestOff = 0; uintptr_t bestObj = 0; int bestVotes = 0;
    for (int r = 0; r < 16; r++) {
        if (r == 7) continue;   // rsp: the stack
        for (uint32_t off = 0; off < 0x400; off += 4) {
            int votes = 0; uintptr_t obj = 0;
            for (int i = 0; i < n; i++) {
                if (!sn[i].ok) continue;
                uintptr_t o = (uintptr_t)sn[i].r[r]; if (o < 0x10000) continue;
                float v[4]; if (!plRead(o + off, v, 16)) continue;
                // the position the code is writing (xmm1, ending in 1.0) and what the object holds now: within 2 units
                if (sn[i].x[7] != 1.0f || v[3] != 1.0f) continue;
                if (fabsf(v[0] - sn[i].x[4]) < 2 && fabsf(v[1] - sn[i].x[5]) < 2 && fabsf(v[2] - sn[i].x[6]) < 2) { votes++; obj = o; }
            }
            if (votes > bestVotes) { bestVotes = votes; bestReg = r; bestOff = off; bestObj = obj; }
        }
    }
    if (bestVotes < 2) { logf("probe6: verdict player object: not found (no register pointed at the position the code wrote)"); return; }
    bool fresh = bestObj != g_pl.obj;
    g_pl.obj = bestObj; g_pl.off = bestOff; g_pl.reg = bestReg; g_pl.foundAt = GetTickCount64(); g_pl.lostAt = 0; g_pl.finds++;
    // a direction of length 1 in the same object, matching xmm0
    g_pl.faceOff = 0;
    const WcSnap &s0 = sn[0];
    float xl = sqrtf(s0.x[0] * s0.x[0] + s0.x[1] * s0.x[1] + s0.x[2] * s0.x[2]);
    if (xl > .95f && xl < 1.05f)
        for (uint32_t off = 0; off < 0x400; off += 4) {
            float v[3]; if (!plRead(bestObj + off, v, 12)) continue;
            if (fabsf(v[0] - s0.x[0]) < .05f && fabsf(v[1] - s0.x[1]) < .05f && fabsf(v[2] - s0.x[2]) < .05f) { g_pl.faceOff = off; break; }
        }
    float p[4] = {}; plRead(bestObj + bestOff, p, 16);
    logf("probe6: verdict player object: %s points at it on %d of %d hits; position at +0x%x (%.2f, %.2f, %.2f, %.3f)%s",
         kRegName[bestReg], bestVotes, n, bestOff, p[0], p[1], p[2], p[3], fresh ? "" : " (the same object as before)");
    if (g_pl.faceOff) logf("probe6: verdict player object: a direction of length 1 at +0x%x (%.3f, %.3f, %.3f), the one the code held", g_pl.faceOff, s0.x[0], s0.x[1], s0.x[2]);
    else logf("probe6: verdict player object: the direction the code held (%.3f, %.3f, %.3f) is not stored in the object's first 1 KB", s0.x[0], s0.x[1], s0.x[2]);
    // the position from now on comes from the object: candidate 1 for F8, the partner and the distance
    int keep = g_pvLiveN < 3 ? g_pvLiveN : 2;
    for (int c = keep; c > 0; c--) memcpy(g_pvLive[c], g_pvLive[c - 1], sizeof g_pvLive[0]);
    for (int k = 0; k < 3; k++) g_pvLive[0][k] = bestObj + bestOff + 4 * k;
    g_pvLiveN = keep + 1; g_pvLiveRva = plField(); g_pvRes[PR_POSITION] = 1;
    g_link.posFn = [](float o[3]) { return pvLiveRead(0, o); }; g_link.posField = plField();
    if (g_link.keepMs < 600000) g_link.keepMs = 600000;
    if (fresh) plPointers();
}

// ---- the facing check: 10 s of turning on the spot, after the code watch ----
struct PfState { bool on = false; ULONGLONG at = 0; float last = 0, turned = 0, lo = 1e9f, hi = -1e9f; int looks = 0; bool have = false; };
static PfState g_pf;
static const int PF_SECS = 10;
static void pfStart() {
    if (!g_pl.faceOff) { logf("probe6: facing check: skipped (no direction found in the player object)"); return; }
    g_pf = PfState(); g_pf.on = true; g_pf.at = GetTickCount64();
    logf("probe6: facing check: turn around on the spot for %d s", PF_SECS);
}
static void pfStop() { if (g_pf.on) { g_pf.on = false; logf("probe6: facing check: stopped (reset)"); } }
// every 100 ms; true while it runs
static bool pfTick() {
    if (!g_pf.on) return false;
    float d; if (plFacing(&d, nullptr)) {
        if (g_pf.have) { float dd = d - g_pf.last; if (dd > 180) dd -= 360; if (dd < -180) dd += 360; g_pf.turned += fabsf(dd); }
        g_pf.last = d; g_pf.have = true; g_pf.looks++; if (d < g_pf.lo) g_pf.lo = d; if (d > g_pf.hi) g_pf.hi = d;
    }
    if (GetTickCount64() - g_pf.at < (ULONGLONG)PF_SECS * 1000) return true;
    g_pf.on = false;
    bool follows = g_pf.turned >= 270;
    logf("probe6: verdict facing (player object +0x%x): turned %.0f degrees in %d s over %d looks%s", g_pl.faceOff, g_pf.turned, PF_SECS, g_pf.looks,
         follows ? ": it follows Snake's turning" : g_pf.looks ? ": too little turning (did Snake turn around?)" : ": no readings");
    if (follows) g_pvRes[PR_FACING] = 1;
    return false;
}
static bool pfView(char *head, size_t hn, char *detail, size_t dn, float *progress, long *left) {
    if (!g_pf.on) return false;
    ULONGLONG ms = GetTickCount64() - g_pf.at;
    snprintf(head, hn, "TURN AROUND ON THE SPOT");
    snprintf(detail, dn, "a full circle or two \xC2\xB7 %.0f\xC2\xB0 so far", g_pf.turned);
    *progress = ovClamp(ms / (PF_SECS * 1000.f)); *left = PF_SECS - (long)(ms / 1000);
    return true;
}

// ---- 6-2D: the object from the fixed pointer in the exe (read-only) ----
static const uint32_t kPlPtrRva[] = { 0x2ba04a8, 0x2ba15e0 };
static void plApply() {   // the object is the position for F8, the link and the partner distance; not while the routine measures
    if (!g_pl.obj || g_pl.lostAt) { if (g_link.posFn) g_link.posField = g_pvLiveRva; return; }   // no object: the routine's own field, as before
    g_link.posFn = [](float o[3]) { return pvLiveRead(0, o); }; g_link.posField = plField();
    if (g_link.keepMs < 600000) g_link.keepMs = 600000;
    if (!g_pv.on) {
        g_pvLiveRva = plField(); g_pvRes[PR_POSITION] = 1;
        for (int k = 0; k < 3; k++) g_pvLive[0][k] = g_pl.obj + (g_pl.bodyOff ? g_pl.bodyOff : g_pl.off) + 4 * k;
        if (!g_pvLiveN) g_pvLiveN = 1;
    }
}
static bool plTryPointer() {
    uintptr_t base = (uintptr_t)p6Base(); if (!base) return false;
    for (uint32_t rva : kPlPtrRva) {
        uintptr_t p = 0; if (!plRead(base + rva, &p, sizeof p) || p < 0x10000 || (p & 7)) continue;
        uint32_t off = g_pl.off ? g_pl.off : 0x60;
        float v[4]; if (!plRead(p + off, v, 16) || v[3] != 1.0f) continue;
        if (fabsf(v[0]) > 1e6f || fabsf(v[1]) > 1e6f || fabsf(v[2]) > 1e6f || (v[0] == 0 && v[1] == 0 && v[2] == 0)) continue;
        bool fresh = p != g_pl.obj || g_pl.lostAt;
        g_pl.obj = p; g_pl.off = off; g_pl.lostAt = 0;
        if (!g_pl.faceOff) { float f[3]; if (plRead(p + 0x50, f, 12)) { float l = sqrtf(f[0] * f[0] + f[1] * f[1] + f[2] * f[2]); if (l > .9f && l < 1.1f) g_pl.faceOff = 0x50; } }
        if (!g_pl.bodyOff) {   // 6-2G: test run 21 (both PCs): Snake's body sits at +0xf0, about 5 units from the camera at +0x60; the routine's scan confirms or replaces it
            float b[3]; if (plRead(p + 0xf0, b, 12) && std::isfinite(b[0]) && std::isfinite(b[1]) && std::isfinite(b[2]) && !(b[0] == 0 && b[1] == 0 && b[2] == 0)
                && fabsf(b[0] - v[0]) < 30 && fabsf(b[1] - v[1]) < 30 && fabsf(b[2] - v[2]) < 30) {
                g_pl.bodyOff = 0xf0; g_pl.bodyGuess = true;
                logf("probe6: verdict player object: Snake's body position taken at +0xf0 (%.2f, %.2f, %.2f), %.1f from the camera's at +0x%x; the routine's scan checks it", b[0], b[1], b[2],
                     sqrtf((b[0]-v[0])*(b[0]-v[0]) + (b[1]-v[1])*(b[1]-v[1]) + (b[2]-v[2])*(b[2]-v[2])), off);
            }
        }
        if (fresh) {
            g_pl.foundAt = GetTickCount64(); g_pl.finds++; g_pl.ptrFinds++;
            logf("probe6: verdict player object: taken from the fixed pointer +0x%x: position at +0x%x (%.2f, %.2f, %.2f), direction %s", rva, off, v[0], v[1], v[2], g_pl.faceOff ? "at +0x50" : "not found");
        }
        plApply(); return true;
    }
    return false;
}

// ---- 6-2E: the object scan: what in the player object moves with Snake, and what only with the camera ----
// Test run 19: turning the camera changes the coordinates read at +0x60, so that vector may be the camera's. While the F11
// routine runs, the first 4 KB of the object are read ten times a second, per step. At the end the log says how far the
// object's position moved in each step, which other vectors of three numbers move with walking but not with the camera
// (Snake's body?) or with the camera, and which whole numbers are steady in each pace (movement state) or each stance.
static const int SC_WORDS = 1024;   // 6-2F: 4 KB (was 2 KB)
struct ScStat { uint32_t first, last; float lo, hi; uint16_t changes, n; };
static ScStat g_sc[PV_N][SC_WORDS];
// 6-2H checks: does the direction at +0x50 point from the camera at Snake's body (a third-person camera should), how far is the camera, how fast does the body move in each step
static struct { long n = 0; double sumDot = 0; float minDot = 2, maxDot = -2, minD = 1e9f, maxD = 0; } g_ck;
static struct SpdS { double dist = 0, ms = 0; float top = 0; } g_spd[PV_N];
static float g_spPrev[3]; static ULONGLONG g_spAt = 0; static int g_spStep = -1;
static int g_scStep = -1; static ULONGLONG g_scMs = 0, g_scLook = 0; static uintptr_t g_scObj = 0; static bool g_scAny = false;
static bool scFloat(uint32_t u, float *f) { float x; memcpy(&x, &u, 4); if (!std::isfinite(x) || fabsf(x) > 1e7f) return false; *f = x; return true; }
static void scClear(int step) { for (int w = 0; w < SC_WORDS; w++) g_sc[step][w] = ScStat{ 0, 0, 1e30f, -1e30f, 0, 0 }; }
// every 100 ms from the routine's loop
static void plScanSample() {
    if (!g_pv.on || g_pv.paused || g_pv.step < 0 || g_pv.step >= PV_N || g_pv.stepActiveMs < 1000) return;
    if (!g_pl.obj || g_pl.lostAt) return;
    ULONGLONG now = GetTickCount64(); if (now - g_scLook < 90) return; g_scLook = now;
    int i = g_pv.step;
    if (g_scObj != g_pl.obj) { if (g_scObj) logf("probe6: scan: the player object moved to another address; the scan starts over"); for (int k = 0; k < PV_N; k++) scClear(k); g_scObj = g_pl.obj; g_scStep = -1; }
    if (i != g_scStep || g_pv.stepActiveMs < g_scMs) scClear(i);   // a new step, or the same step again after "repeat the step"
    g_scStep = i; g_scMs = g_pv.stepActiveMs;
    uint32_t buf[SC_WORDS];
    if (!plRead(g_pl.obj, buf, sizeof buf)) return;
    g_scAny = true;
    {   // 6-2H: the camera's direction against the line to the body, and the body's speed
        float cam[3], fw[3], b[3]; memcpy(cam, &buf[0x60 / 4], 12); memcpy(fw, &buf[0x50 / 4], 12);
        if (g_pl.bodyOff) memcpy(b, &buf[g_pl.bodyOff / 4], 12); else memcpy(b, cam, 12);
        if (g_pl.bodyOff && std::isfinite(cam[0] + cam[1] + cam[2] + fw[0] + fw[1] + fw[2] + b[0] + b[1] + b[2])) {
            float d[3] = { b[0] - cam[0], b[1] - cam[1], b[2] - cam[2] }, dl = sqrtf(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]), fl = sqrtf(fw[0] * fw[0] + fw[1] * fw[1] + fw[2] * fw[2]);
            if (dl > 0.2f && fl > .5f) { float dot = (d[0] * fw[0] + d[1] * fw[1] + d[2] * fw[2]) / (dl * fl); g_ck.n++; g_ck.sumDot += dot; if (dot < g_ck.minDot) g_ck.minDot = dot; if (dot > g_ck.maxDot) g_ck.maxDot = dot; if (dl < g_ck.minD) g_ck.minD = dl; if (dl > g_ck.maxD) g_ck.maxD = dl; }
            if (g_spStep == i && g_spAt && now - g_spAt > 0 && now - g_spAt < 400) { float dx = b[0] - g_spPrev[0], dy = b[1] - g_spPrev[1], dz = b[2] - g_spPrev[2], dd = sqrtf(dx * dx + dy * dy + dz * dz); double ms = (double)(now - g_spAt);
                if (dd < 20) { g_spd[i].dist += dd; g_spd[i].ms += ms; float v = (float)(dd / (ms / 1000.0)); if (v > g_spd[i].top) g_spd[i].top = v; } }
            memcpy(g_spPrev, b, 12); g_spAt = now; g_spStep = i;
        }
    }
    for (int w = 0; w < SC_WORDS; w++) {
        ScStat &s = g_sc[i][w]; uint32_t u = buf[w]; float f;
        if (!s.n) s.first = u; else if (u != s.last) s.changes++;
        s.last = u; if (s.n < 65535) s.n++;
        if (scFloat(u, &f)) { if (f < s.lo) s.lo = f; if (f > s.hi) s.hi = f; }
    }
}
static float scRange(int step, int w) { if (step < 0) return -1; const ScStat &s = g_sc[step][w]; if (s.n < 15) return -1; return s.hi >= s.lo ? s.hi - s.lo : 0; }
static float scVec(int step, int w) {   // the largest of the three axes' ranges, or -1 when not measured or not three numbers
    float m = 0; for (int k = 0; k < 3; k++) { float r = scRange(step, w + k); if (r < 0) return -1; if (r > m) m = r; } return m;
}
static bool scSteady(int step, int w, uint32_t *v) { if (step < 0) return false; const ScStat &s = g_sc[step][w]; if (s.n < 15 || s.changes > 3) return false; *v = s.last; return true; }
static void plScanVerdict() {
    if (!g_scAny || !g_pl.obj) { logf("probe6: scan: nothing scanned (no player object during the routine)"); return; }
    int J = pvStepOf(K_WALK), SL = pvStepOf(K_SLOW), R = pvStepOf(K_SPRINT), T = pvStepOf(K_TURN), C = pvStepOf(K_CAMERA);
    int S1 = J >= 0 ? J + 1 : -1, CR = pvStepOf(K_CROUCH), PR = pvStepOf(K_PRONE), ST = pvStepOf(K_STAND);
    uint32_t po = g_pl.off / 4;
    // 1. the object's own position field
    {
        float rj = scVec(J, po), rs = scVec(SL, po), rr = scVec(R, po), rst = scVec(S1, po), rt = scVec(T, po), rc = scVec(C, po);
        logf("probe6: scan: the object's position (+0x%x) moved %.1f jogging, %.1f walking slowly, %.1f sprinting, %.1f standing, %.1f turning on the spot, %.1f while only the camera moved",
             g_pl.off, rj, rs, rr, rst, rt, rc);
        if (rj >= 3 && rc >= 0) logf("probe6: scan: verdict: the position at +0x%x follows %s", g_pl.off,
                                    rc >= 0.5f ? "the CAMERA (it moved with Snake standing still)" : "Snake's body (it stayed put while only the camera moved)");
        else logf("probe6: scan: verdict: the position at +0x%x could not be judged (jog %.1f, camera step %.1f; -1 = not measured)", g_pl.off, rj, rc);
    }
    // 2. vectors of three numbers that move with walking and not with the camera: Snake's body?
    int body = 0, cam = 0;
    for (int w = 0; w + 2 < SC_WORDS; w++) {
        if ((uint32_t)w == po) continue;
        float rj = scVec(J, w), rr = scVec(R, w), rst = scVec(S1, w), rt = scVec(T, w), rc = scVec(C, w), rs = scVec(SL, w);
        if (rj < 3 || rr < 3) continue;
        if (rc >= 0 && rc <= 0.3f && rst <= 0.3f && rt <= 0.3f && rst >= 0 && body < 6) {
            logf("probe6: scan: Snake's body candidate +0x%x: moved %.1f jogging, %.1f slowly, %.1f sprinting, %.1f standing, %.1f turning, %.1f camera only", w * 4, rj, rs, rr, rst, rt, rc); body++;
        } else if (rc >= 0.5f && cam < 4) {
            logf("probe6: scan: camera candidate +0x%x: moved %.1f jogging, %.1f camera only", w * 4, rj, rc); cam++;
        }
    }
    if (!body) logf("probe6: scan: no other vector of three numbers in the object's first 4 KB moves with walking and stays put with the camera");
    // 2b. 6-2F: every number that moved, one line each (up to 70), so the body's place can be read off by eye
    {
        int lines = 0; float jr = -1;
        for (int w = 0; w < SC_WORDS && lines < 70; w++) {
            float rj = scRange(J, w), rc = scRange(C, w), rr = scRange(R, w); jr = rj;
            if (!(rj >= 0.5f || rc >= 0.5f || rr >= 0.5f)) continue;
            float lastStand = 0; if (S1 >= 0 && g_sc[S1][w].n) scFloat(g_sc[S1][w].last, &lastStand);
            logf("probe6: scan: number +0x%x moved %.1f jogging, %.1f slowly, %.1f sprinting, %.1f standing, %.1f turning, %.1f camera only; standing value %.3f",
                 w * 4, rj, scRange(SL, w), rr, scRange(S1, w), scRange(T, w), rc, lastStand); lines++;
        }
        (void)jr;
    }
    // 2c. 6-2G: Snake's body: three numbers in a row that move with walking and sprinting (first and last axis at least 1 unit) and not with standing, turning or the camera
    {
        int found = -1;
        for (int w = 0; w + 2 < SC_WORDS && found < 0; w++) {
            if ((uint32_t)w == po) continue;
            bool ok = true;
            for (int k = 0; k < 3 && ok; k++) {
                float rj = scRange(J, w + k), rr = scRange(R, w + k), rst = scRange(S1, w + k), rt = scRange(T, w + k), rc = scRange(C, w + k);
                if (rj < 0 || rr < 0 || rst < 0 || rt < 0 || rc < 0 || rst > 0.3f || rt > 1.6f || rc > 0.3f) { ok = false; break; }
                if ((k == 0 || k == 2) && (rj < 1 || rr < 1)) ok = false;
                float lv; if (!scFloat(g_sc[J][w + k].last, &lv) || fabsf(lv) > 1e5f) ok = false;
            }
            if (ok) found = w;
        }
        if (found < 0) logf("probe6: scan: no body position found by the scan; the link keeps %s", g_pl.bodyOff ? "the one taken at +0xf0" : "the camera's position");
        else if ((uint32_t)found * 4 == g_pl.bodyOff) { g_pl.bodyGuess = false; logf("probe6: scan: verdict: Snake's body position at +0x%x confirmed (moves with walking and sprinting, not with the camera)", found * 4); }
        else { g_pl.bodyOff = found * 4; g_pl.bodyGuess = false; logf("probe6: scan: verdict: Snake's body position taken at +0x%x, replacing the guess (moves with walking and sprinting, not with standing, turning or the camera)", found * 4); plApply(); }
    }
    // 2d. 6-2H: the checks
    if (g_ck.n > 20) logf("probe6: scan: camera check: the direction at +0x50 points from the camera at Snake's body with a dot of %.3f on average (%.3f to %.3f over %ld looks); the camera is %.1f to %.1f from the body", g_ck.sumDot / g_ck.n, g_ck.minDot, g_ck.maxDot, g_ck.n, g_ck.minD, g_ck.maxD);
    else logf("probe6: scan: camera check: too few looks (%ld)", g_ck.n);
    for (int i = 0; i < PV_N; i++) if (g_spd[i].ms > 1500) logf("probe6: scan: speed step %d (%s): %.2f units a second on average, top %.2f", i + 1, kPv[i].head, g_spd[i].dist / (g_spd[i].ms / 1000.0), g_spd[i].top);
    // 3. whole numbers steady within each pace and different between them: the movement state
    int mv = 0;
    for (int w = 0; w < SC_WORDS && mv < 6; w++) {
        uint32_t a, sl, j, r;
        if (!scSteady(S1, w, &a) || !scSteady(J, w, &j) || !scSteady(R, w, &r) || a > 0xFFFF || j > 0xFFFF || r > 0xFFFF) continue;
        bool haveSl = scSteady(SL, w, &sl) && sl <= 0xFFFF;
        if (a == j || j == r || a == r) continue;
        if (haveSl && (sl == a || sl == j || sl == r)) { logf("probe6: scan: pace candidate +0x%x = %u still, %u slow walk, %u jog, %u sprint (slow walk not apart)", w * 4, a, sl, j, r); mv++; continue; }
        logf("probe6: scan: movement-state candidate +0x%x = %u still, %s%u jogging, %u sprinting", w * 4, a, haveSl ? "" : "(slow walk not measured) ", j, r); mv++;
        if (haveSl) { logf("probe6: scan: movement-state candidate +0x%x tells all four apart: %u still, %u slow walk, %u jog, %u sprint", w * 4, a, sl, j, r); }
    }
    if (!mv) logf("probe6: scan: no whole number in the object told still, jog and sprint apart");
    // 4. stance: steady and different standing, crouching and lying down
    int st = 0;
    for (int w = 0; w < SC_WORDS && st < 6; w++) {
        uint32_t a, c, p, u;
        if (!scSteady(S1, w, &a) || !scSteady(CR, w, &c) || !scSteady(PR, w, &p) || !scSteady(ST, w, &u)) continue;
        if (a > 0xFFFF || c > 0xFFFF || p > 0xFFFF || u > 0xFFFF) continue;
        if (a != u || c == a || p == a || c == p) continue;
        logf("probe6: scan: stance candidate +0x%x = %u standing, %u crouching, %u lying down", w * 4, a, c, p); st++;
    }
    if (!st) logf("probe6: scan: no whole number in the object told standing, crouching and lying down apart");
    g_scAny = false;
}


// ---- 6-2G: the recorder: the player object's first 4 KB, twice a second, only what changed, with the routine's step number ----
// jointops-trace.log (text, part of the report): "F ..." a full snapshot (every minute, and when the object changes), "D ..." only the numbers that changed
// since the last line, as index=hex pairs (index in 4-byte words from the object's start). The step is the routine's step number (1-based), 0 when it is not running.
static FILE *g_trF = nullptr; static ULONGLONG g_trAt = 0, g_trFull = 0; static uint32_t g_trPrev[SC_WORDS]; static uintptr_t g_trObj = 0; static ULONGLONG g_trBytes = 0; static bool g_trDead = false;
// 6-2J: what the player object points to (read-only). 6-2I's trace found no stance or aim in the object's own 4 KB, so the
// state may sit in other heap objects it points to: up to 16 of them (private memory, not code), 128 words each, traced the
// same way (full lines, then only the numbers that changed). Every pointer is checked with VirtualQuery before it is read.
enum { CH_N = 16, CH_W = 128 };
static uintptr_t g_chPtr[CH_N]; static int g_chWord[CH_N], g_chN = 0; static uint32_t g_chPrev[CH_N][CH_W]; static bool g_chFull[CH_N];
static ULONGLONG g_chScanAt = 0, g_chBytes = 0; static uintptr_t g_chObj = 0;
static void plChildScan(const uint32_t *buf) {
    g_chN = 0; g_chScanAt = GetTickCount64(); g_chObj = g_pl.obj;
    for (int w = 0; w + 1 < SC_WORDS && g_chN < CH_N; w += 2) {
        uint64_t p = (uint64_t)buf[w] | ((uint64_t)buf[w + 1] << 32);
        if (p < 0x10000ull || p > 0x7fffffffffffull || (p & 7)) continue;
        if (p + 0x1000 >= g_pl.obj && p < g_pl.obj + SC_WORDS * 4 + 0x1000) continue;
        MEMORY_BASIC_INFORMATION mi;
        if (!VirtualQuery((void *)(uintptr_t)p, &mi, sizeof mi) || mi.State != MEM_COMMIT || mi.Type != MEM_PRIVATE || !p6Readable(mi.Protect)) continue;
        if ((uintptr_t)p + CH_W * 4 > (uintptr_t)mi.BaseAddress + mi.RegionSize) continue;
        bool dup = false; for (int k = 0; k < g_chN; k++) if (g_chPtr[k] == (uintptr_t)p) dup = true;
        if (dup) continue;
        g_chPtr[g_chN] = (uintptr_t)p; g_chWord[g_chN] = w; g_chFull[g_chN] = true; g_chN++;
    }
    logf("probe6: trace: the player object points to %d heap objects that are traced too (first at word 0x%x)", g_chN, g_chN ? g_chWord[0] : 0);
}
// 6-2J: two numbers that changed with the iDroid and with travel in 6-2I's run (+0xc60 and +0xc90): every change is logged with the step
static void plStateLog(const uint32_t *buf) {
    static uint32_t a = 0xffffffffu, b = 0xffffffffu; static int lines = 0;
    uint32_t na = buf[0xc60 / 4], nb = buf[0xc90 / 4];
    if (a != 0xffffffffu && (na != a || nb != b) && lines < 400) { lines++; logf("state: +0xc90 %u -> %u, +0xc60 %u -> %u, step %d%s", b, nb, a, na, g_pv.on && g_pv.step >= 0 ? g_pv.step + 1 : 0, g_pv.paused ? " (game not in front)" : ""); }
    a = na; b = nb;
}
static void plTraceSample(const wchar_t *dir) {
    if (g_trDead || !g_pl.obj || g_pl.lostAt) return;
    ULONGLONG now = GetTickCount64(); if (now - g_trAt < 480) return; g_trAt = now;
    uint32_t buf[SC_WORDS]; if (!plRead(g_pl.obj, buf, sizeof buf)) return;
    plStateLog(buf);
    if (!g_trF) {
        wchar_t path[MAX_PATH]; swprintf(path, MAX_PATH, L"%ls\\jointops-trace.log", dir);
        g_trF = _wfopen(path, L"wb"); if (!g_trF) { g_trDead = true; return; }
        fprintf(g_trF, "# trace of the player object: local time, step (0 = routine not running), then F (full: index=hex) or D (changed numbers only); 4-byte words from the object's start; %d words\n", SC_WORDS);
    }
    if (g_trBytes > 40ull * 1024 * 1024) { if (!g_trDead) { fprintf(g_trF, "# 40 MB reached, nothing more is written\n"); fflush(g_trF); } g_trDead = true; return; }
    SYSTEMTIME t; GetLocalTime(&t);
    bool full = g_trObj != g_pl.obj || now - g_trFull > 60000; if (full) { g_trFull = now; g_trObj = g_pl.obj; }
    int step = g_pv.on && g_pv.step >= 0 ? g_pv.step + 1 : 0;
    char line[SC_WORDS * 14 + 80]; int n = snprintf(line, sizeof line, "%c %02u:%02u:%02u.%03u s%d%s obj=%llx", full ? 'F' : 'D', t.wHour, t.wMinute, t.wSecond, t.wMilliseconds, step, g_pv.paused ? "p" : "", (unsigned long long)g_pl.obj);
    for (int w = 0; w < SC_WORDS; w++) if (full || buf[w] != g_trPrev[w]) n += snprintf(line + n, sizeof line - n, " %x=%x", w, buf[w]);
    line[n++] = '\n'; fwrite(line, 1, n, g_trF); g_trBytes += n;
    memcpy(g_trPrev, buf, sizeof buf);
    if (g_chObj != g_pl.obj || now - g_chScanAt > 60000) plChildScan(buf);
    for (int k = 0; k < g_chN && g_chBytes < 12ull * 1024 * 1024; k++) {
        uint32_t cur[CH_W]; if (!plRead(g_chPtr[k], cur, sizeof cur)) { g_chFull[k] = true; continue; }
        char cl[CH_W * 14 + 120]; int m = 0; bool any = false;
        m = snprintf(cl, sizeof cl, "C%c %02u:%02u:%02u.%03u s%d%s %llx @%x", g_chFull[k] ? 'F' : 'D', t.wHour, t.wMinute, t.wSecond, t.wMilliseconds, step, g_pv.paused ? "p" : "", (unsigned long long)g_chPtr[k], g_chWord[k]);
        for (int w = 0; w < CH_W; w++) if (g_chFull[k] || cur[w] != g_chPrev[k][w]) {
            if (m > (int)sizeof cl - 40) break;                       // never past the buffer: a line is at most ~1.7 KB
            int n = snprintf(cl + m, sizeof cl - m, " %x=%x", w, cur[w]); if (n > 0) m += n; any = true; }
        if (any) { cl[m++] = '\n'; fwrite(cl, 1, m, g_trF); g_chBytes += m; }
        memcpy(g_chPrev[k], cur, sizeof cur); g_chFull[k] = false;
    }
    static int flushes = 0; if (++flushes % 10 == 0) fflush(g_trF);
}

// ---- keeping the object: after a load or when it stops looking like a position, ask the code again (2 s, no prompt) ----
static void wwStartQuiet();
static void plTick(LONG loadEnds) {
    ULONGLONG now = GetTickCount64();
    static LONG loadsSeen = 0; static ULONGLONG loadAt = 0; static int tries = 0;   // at most 6 quiet tries per load (in a menu the code does not run)
    if (loadEnds != loadsSeen) { loadsSeen = loadEnds; loadAt = now; tries = 0; }
    if (now - g_pl.lastCheck < 1000) return;
    g_pl.lastCheck = now;
    if (plTryPointer()) { if (g_pl.obj && plValid()) return; }   // 6-2D: the pointer gave a valid object: no code watch needed
    plApply();
    if (g_pl.obj && !plValid()) { if (!g_pl.lostAt) { g_pl.lostAt = now; g_pl.losses++; logf("probe6: player object: no longer holds a position (a load?); asking the game's code again"); } }
    bool want = !g_pl.obj ? loadsSeen > 0 && loadAt && now - loadAt > 15000 : g_pl.lostAt != 0;   // first find: 15 s after the first load ends
    if (want && tries < 6 && !g_ww.phase && !g_pv.on && !g_pf.on && now - g_pl.quietAt > 30000) { g_pl.quietAt = now; tries++; wwStartQuiet(); }
}
