// SPDX-License-Identifier: GPL-3.0-only WITH LicenseRef-JO-Steamworks-MGSV-exception
// Copyright (C) 2026 Hound Protocol and contributors
// Probe 7-1A: one guided routine (Ctrl+Alt+R) and one class census (Ctrl+Alt+C). Everything here only READS the game:
// no write into its memory, no call into its code. Written from scratch (HP-POL-003); the addresses and field offsets are
// facts found by our own tests (research/exe-analysis.md, test runs), no code from other projects.
//
//  camera hunt   a heap scan (own thread, low priority, ReadProcessMemory on ourselves, so an unreadable page is a failed read and
//                never a crash) for copies of the camera direction that sit next to a position near the camera's; then, while the
//                tester pans, a sampler follows every candidate and the best one is the render camera: its correlation, its slope and
//                how many milliseconds (and frames) it leads or lags the camera in the player object (+0x50)
//  instances     the same scan counts objects that start with the local player object's first word (its class), and lists
//                every class by object count (a class census: the soldiers are one of the big ones)
//  pose watch    the player object read ten times a second while the tester stands, crouches, crawls, walks, runs and aims;
//                fields that hold a steady value in a pose and come back to it on standing are logged (stance), and fields
//                that grow with speed (movement)
//  aim           camera yaw and pitch against the body's facing, from the pan and aim steps
//  clock         numbers in the exe's data that grow at a steady rate while the tester stands still (a frame counter, a time)
//  frame times   the game's own rhythm counter (controller reads, once per frame) timed to the microsecond during the routine
//  env           Wine/Proton, the graphics API the game loaded, the picture and focal length, how our panels stack on the game
//  area          the data block the game's own "current location / mission" functions read, watched for changes
// Switches in JointOps\jointops.ini: [p7] camera=1 inst=1 pose=1 clock=1 frames=1 env=1 area=1, scan_pace_ms=2, routine_scale=100.
#pragma once
#include <cstdarg>
#include <algorithm>
#include <unordered_map>
#include <vector>

// append with snprintf and never let the length pass the buffer (snprintf returns the length it WOULD have written)
static int p71Cat(char *buf, size_t cap, int at, const char *fmt, ...) {
    if (at < 0 || (size_t)at >= cap) return (int)(cap ? cap - 1 : 0);
    va_list ap; va_start(ap, fmt); int r = vsnprintf(buf + at, cap - (size_t)at, fmt, ap); va_end(ap);
    if (r < 0) return at;
    return (size_t)(at + r) >= cap ? (int)(cap - 1) : at + r;
}
struct P71Cfg { bool camera = true, inst = true, pose = true, clock = true, frames = true, env = true, area = true; int paceMs = 2, scale = 100; };
static P71Cfg g_p71c;
static void p71Settings(const wchar_t *ini) {
    g_p71c.camera = GetPrivateProfileIntW(L"p7", L"camera", 1, ini) != 0; g_p71c.inst = GetPrivateProfileIntW(L"p7", L"inst", 1, ini) != 0;
    g_p71c.pose = GetPrivateProfileIntW(L"p7", L"pose", 1, ini) != 0; g_p71c.clock = GetPrivateProfileIntW(L"p7", L"clock", 1, ini) != 0;
    g_p71c.frames = GetPrivateProfileIntW(L"p7", L"frames", 1, ini) != 0; g_p71c.env = GetPrivateProfileIntW(L"p7", L"env", 1, ini) != 0;
    g_p71c.area = GetPrivateProfileIntW(L"p7", L"area", 1, ini) != 0;
    int pc = (int)GetPrivateProfileIntW(L"p7", L"scan_pace_ms", 2, ini); g_p71c.paceMs = pc < 0 ? 0 : pc > 50 ? 50 : pc;
    int sc = (int)GetPrivateProfileIntW(L"p7", L"routine_scale", 100, ini); g_p71c.scale = sc < 25 ? 25 : sc > 400 ? 400 : sc;
}

// a read that fails instead of faulting
static bool p71Rd(uintptr_t a, void *out, size_t n) { SIZE_T got = 0; return ReadProcessMemory(GetCurrentProcess(), (LPCVOID)a, out, n, &got) && got == n; }

// ---- the exe's own sections: where a class table (vtable) can be, and where code is ----
struct P71Img { uintptr_t base = 0, end = 0, rd0[8] = {}, rd1[8] = {}, tx0[8] = {}, tx1[8] = {}; int nrd = 0, ntx = 0; };
static P71Img g_p71i;
static void p71ImgInit() {
    if (g_p71i.base) return;
    auto *nt = p6Nt(); if (!nt) return;
    g_p71i.base = (uintptr_t)p6Base(); g_p71i.end = g_p71i.base + nt->OptionalHeader.SizeOfImage; IMAGE_SECTION_HEADER *sec = IMAGE_FIRST_SECTION(nt);
    for (unsigned i = 0; i < nt->FileHeader.NumberOfSections; i++) {
        uintptr_t a = g_p71i.base + sec[i].VirtualAddress, b = a + (sec[i].Misc.VirtualSize ? sec[i].Misc.VirtualSize : sec[i].SizeOfRawData);
        if (sec[i].Characteristics & IMAGE_SCN_MEM_EXECUTE) { if (g_p71i.ntx < 8) { g_p71i.tx0[g_p71i.ntx] = a; g_p71i.tx1[g_p71i.ntx++] = b; } }
        else if ((sec[i].Characteristics & IMAGE_SCN_MEM_READ) && !(sec[i].Characteristics & IMAGE_SCN_MEM_WRITE)) { if (g_p71i.nrd < 8) { g_p71i.rd0[g_p71i.nrd] = a; g_p71i.rd1[g_p71i.nrd++] = b; } }
    }
}
static inline bool p71InRd(uintptr_t v) { for (int i = 0; i < g_p71i.nrd; i++) if (v >= g_p71i.rd0[i] && v < g_p71i.rd1[i]) return true; return false; }
static inline bool p71InTx(uintptr_t v) { for (int i = 0; i < g_p71i.ntx; i++) if (v >= g_p71i.tx0[i] && v < g_p71i.tx1[i]) return true; return false; }
// a class table: a pointer into read-only data whose first entry points at code (the image is always mapped: a plain read is safe)
static inline bool p71IsVtable(uintptr_t q) { return (q & 7) == 0 && p71InRd(q) && p71InTx(*(const uintptr_t *)q); }

// ---- the heap scan ----
struct P71Cand { uintptr_t addr = 0; float dir[3] = {}, pos[3] = {}, posDist = 1e9f; int posOff = 0; bool mirror = false, hasPos = false, inChild = false;
                 uintptr_t objStart = 0, vt = 0; double r = 0, slope = 0, lagMs = 0, yawRange = 0; };
struct P71Scan {
    volatile LONG state = 0, pct = 0, restarts = 0;   // state: 0 idle, 1 running, 2 done, 3 stopped
    bool wantCam = false, wantInst = false; HANDLE th = nullptr;
    float d0[3] = {}, p0[3] = {}; uintptr_t obj = 0, vtable = 0;
    std::vector<P71Cand> cands, dirOnly; std::vector<uintptr_t> inst, inObj;
    std::unordered_map<uintptr_t, int> census; std::unordered_map<uintptr_t, uintptr_t> sample;
    uint64_t bytes = 0, total = 0; ULONGLONG ms = 0; long matches = 0; int moved = 0; bool reported = false;
};
static P71Scan g_p71s;
static bool p71DirOk(const float d[3]) { int big = 0; for (int k = 0; k < 3; k++) if (fabsf(d[k]) > .05f) big++; float m = std::max(fabsf(d[0]), std::max(fabsf(d[1]), fabsf(d[2]))); return big >= 2 && m < .97f; }
static bool p71ReadCam(uintptr_t obj, float d[3], float p[3]) {
    if (!p71Rd(obj + 0x50, d, 12) || !p71Rd(obj + 0x60, p, 12)) return false;
    float l = sqrtf(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]); if (!(l > .9f && l < 1.1f)) return false;
    for (int k = 0; k < 3; k++) d[k] /= l;
    return true;
}
static DWORD WINAPI p71ScanThread(LPVOID) {
    P71Scan &S = g_p71s; ULONGLONG t0 = GetTickCount64(); SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_BELOW_NORMAL);
    const size_t CH = 1u << 20, MG = 256; std::vector<uint8_t> buf(CH + 2 * MG + 64);
    // how much memory there is to read, for the percentage
    S.total = 0; { uintptr_t a = 0x10000; MEMORY_BASIC_INFORMATION mi; while (a < 0x7fffffff0000ull && VirtualQuery((void *)a, &mi, sizeof mi)) {
        if (mi.State == MEM_COMMIT && mi.Type == MEM_PRIVATE && p6Readable(mi.Protect)) { S.total += mi.RegionSize; }
        a = (uintptr_t)mi.BaseAddress + mi.RegionSize; } }
    for (int attempt = 0; attempt < 4; attempt++) {
        S.cands.clear(); S.dirOnly.clear(); S.inst.clear(); S.inObj.clear(); S.census.clear(); S.sample.clear(); S.bytes = 0; S.matches = 0; bool restart = false;
        uintptr_t a = 0x10000; MEMORY_BASIC_INFORMATION mi; ULONGLONG lastCheck = 0;
        while (a < 0x7fffffff0000ull && !restart && VirtualQuery((void *)a, &mi, sizeof mi)) {
            uintptr_t rb = (uintptr_t)mi.BaseAddress, re = rb + mi.RegionSize; a = re;
            if (mi.State != MEM_COMMIT || mi.Type != MEM_PRIVATE || !p6Readable(mi.Protect) || (mi.Protect & (PAGE_NOCACHE | PAGE_WRITECOMBINE))) continue;
            for (uintptr_t c = rb; c < re && !restart; c += CH) {
                if (S.state == 3) return 0;
                size_t n = std::min<size_t>(CH, re - c); uintptr_t rs = c > rb + MG ? c - MG : rb, rEnd = std::min<uintptr_t>(re, c + n + MG);
                size_t got = 0; if (!ReadProcessMemory(GetCurrentProcess(), (LPCVOID)rs, buf.data(), rEnd - rs, &got) || got < 16) { S.bytes += n; continue; }
                const float *f = (const float *)buf.data(); size_t nf = got / 4, i0 = (c - rs) / 4, i1 = std::min(nf, i0 + n / 4);
                if (S.wantCam) for (size_t i = i0; i + 2 < i1; i++) {
                    float x = f[i]; bool pm = fabsf(x - S.d0[0]) < .002f, nm = fabsf(x + S.d0[0]) < .002f; if (!pm && !nm) continue;
                    if (pm && !(fabsf(f[i + 1] - S.d0[1]) < .002f && fabsf(f[i + 2] - S.d0[2]) < .002f)) pm = false;
                    if (nm && !(fabsf(f[i + 1] + S.d0[1]) < .002f && fabsf(f[i + 2] + S.d0[2]) < .002f)) nm = false;
                    if (!pm && !nm) continue;
                    S.matches++;
                    uintptr_t ad = rs + i * 4;
                    if (ad >= S.obj && ad < S.obj + 0x1000) { if (S.inObj.size() < 16 && ad != S.obj + 0x50) S.inObj.push_back(ad); continue; }
                    P71Cand k; k.addr = ad; k.mirror = !pm; memcpy(k.dir, f + i, 12);
                    size_t j0 = i > 48 ? i - 48 : 0, j1 = std::min(nf, i + 51);
                    for (size_t j = j0; j + 2 < j1; j++) {   // a position near the camera's, within 192 bytes
                        float dx = f[j] - S.p0[0], dy = f[j + 1] - S.p0[1], dz = f[j + 2] - S.p0[2]; float dd = sqrtf(dx * dx + dy * dy + dz * dz);
                        if (std::isfinite(dd) && dd < 25.f && dd < k.posDist && (fabsf(f[j]) + fabsf(f[j + 1]) + fabsf(f[j + 2])) > .5f) { k.hasPos = true; k.posDist = dd; k.posOff = (int)(j * 4) - (int)(i * 4); memcpy(k.pos, f + j, 12); }
                    }
                    if (k.hasPos) { if (S.cands.size() < 4000) S.cands.push_back(k); } else if (S.dirOnly.size() < 400) S.dirOnly.push_back(k);
                }
                if (S.wantInst) for (size_t i = i0 + ((i0 & 1) ? 1 : 0); i + 1 < i1; i += 2) {   // 8-byte aligned words (the buffer starts 8-aligned)
                    uintptr_t q = *(const uintptr_t *)(f + i); if (q < g_p71i.base || q >= g_p71i.end) continue;
                    uintptr_t ad = rs + i * 4; if (ad & 15) continue; if (!p71IsVtable(q)) continue;
                    int &cnt = S.census[q]; if (!cnt) S.sample[q] = ad; cnt++;
                    if (q == S.vtable && S.inst.size() < 256) S.inst.push_back(ad);
                }
                S.bytes += n; S.pct = S.total ? (LONG)(S.bytes * 100 / S.total) : 0;
                ULONGLONG now = GetTickCount64();
                if (S.wantCam && now - lastCheck > 700) { lastCheck = now; float d[3], p[3];   // the tester must hold still: a moved camera restarts the scan (up to 3 times)
                    if (S.obj == g_pl.obj && !g_pl.lostAt && p71ReadCam(S.obj, d, p)) {
                        if (fabsf(d[0] - S.d0[0]) + fabsf(d[1] - S.d0[1]) + fabsf(d[2] - S.d0[2]) > .01f && attempt < 3) { memcpy(S.d0, d, 12); memcpy(S.p0, p, 12); S.moved++; S.restarts++; restart = true; }
                    } else { S.state = 3; return 0; }
                }
                if (g_p71c.paceMs) Sleep(g_p71c.paceMs);
            }
        }
        if (!restart) break;
    }
    S.ms = GetTickCount64() - t0; S.pct = 100; S.state = 2; return 0;
}

// ---- what the scan found, in the log ----
static const char *p71Kind(uintptr_t a, char *out, size_t n) {
    MEMORY_BASIC_INFORMATION mi; if (!VirtualQuery((void *)a, &mi, sizeof mi)) { snprintf(out, n, "?"); return out; }
    snprintf(out, n, "%s region %llx+%llu KB", mi.Type == MEM_PRIVATE ? "heap" : mi.Type == MEM_MAPPED ? "mapped" : "image", (unsigned long long)(uintptr_t)mi.BaseAddress, (unsigned long long)(mi.RegionSize >> 10)); return out;
}
// the object a field belongs to: the nearest class table going backwards from it (within 0x400 bytes), as an offset in the exe
static void p71ObjectOf(P71Cand &k) {
    uint8_t b[0x400]; size_t back = 0x400; uintptr_t st = k.addr & ~(uintptr_t)7; if (st < 0x1000 + back) return;
    if (!p71Rd(st - back, b, back)) { back = 0x100; if (!p71Rd(st - back, b, back)) return; }
    for (size_t o = back; o >= 8; o -= 8) { uintptr_t q; memcpy(&q, b + back - o, 8); uintptr_t at = st - o; if (!(at & 15)) { if (p71IsVtable(q)) { k.objStart = at; k.vt = q; return; } } }
}
static void p71ReportScan(bool full) {
    P71Scan &S = g_p71s; if (S.reported) return; S.reported = true; char kb[96];
    logf("p7inst: heap scan done in %.1f s: %llu MB read of %llu MB private memory%s", S.ms / 1000.0, (unsigned long long)(S.bytes >> 20), (unsigned long long)(S.total >> 20), S.moved ? " (restarted: the camera moved)" : "");
    if (S.wantInst) {
        std::vector<std::pair<int, uintptr_t>> v; for (auto &e : S.census) v.push_back({ e.second, e.first }); std::sort(v.begin(), v.end(), [](auto &a, auto &b) { return a.first > b.first; });
        int lp = 0, nOwn = S.vtable ? S.census[S.vtable] : 0; int rank = 1; for (auto &e : v) { if (e.second == S.vtable) break; rank++; }
        logf("p7inst: %zu classes (objects that start with a class table) found; the player object's class (+0x%llx) has %d objects, rank %d", v.size(), (unsigned long long)(S.vtable - g_p71i.base), nOwn, S.vtable ? rank : 0);
        for (size_t i = 0; i < v.size() && i < 12; i++) { lp++; logf("p7inst: class +0x%llx: %d objects (first at %llx)%s", (unsigned long long)(v[i].second - g_p71i.base), v[i].first, (unsigned long long)S.sample[v[i].second], v[i].second == S.vtable ? "  <- the player object's class" : ""); }
        int pl = 0; for (size_t i = 0; i < v.size() && pl < 12; i++) {   // 7-1B: classes whose first object looks like a player object (a unit direction at +0x50, a focal length at +0x110), wherever they rank
            uintptr_t sa = S.sample[v[i].second]; float d[3] = {}, fl = 0; if (!sa || !p71Rd(sa + 0x50, d, 12) || !p71Rd(sa + 0x110, &fl, 4)) continue; float l = sqrtf(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]);
            if (l > .98f && l < 1.02f && fl > 5.f && fl < 100.f) { pl++; logf("p7inst: player-like class +0x%llx: %d objects, first at %llx, focal length %.1f%s", (unsigned long long)(v[i].second - g_p71i.base), v[i].first, (unsigned long long)sa, fl, v[i].second == S.vtable ? "  <- the player object's class" : ""); } }
        for (size_t i = 0; i < S.inst.size() && i < 24; i++) {   // does each look like a player object? the camera direction at +0x50, a focal length at +0x110
            float d[3] = {}, fl = 0, p[4] = {}; bool okd = p71Rd(S.inst[i] + 0x50, d, 12), okf = p71Rd(S.inst[i] + 0x110, &fl, 4), okp = p71Rd(S.inst[i] + 0x60, p, 16); float l = sqrtf(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]);
            logf("p7inst: object %llx%s: direction %s, position %s, focal length %.1f (%s)", (unsigned long long)S.inst[i], S.inst[i] == S.obj ? " (the local player)" : "", okd && l > .9f && l < 1.1f ? "unit length" : "not a direction", okp && std::isfinite(p[0]) && fabsf(p[0]) < 1e6f ? "plausible" : "no", okf ? fl : 0.f, p71Kind(S.inst[i], kb, sizeof kb));
        }
        (void)lp;
    }
    if (S.wantCam && full) {
        logf("p7cam: %ld places hold the camera direction (as seen from +0x50): %zu with a position near the camera's, %zu without, %zu more inside the player object itself", S.matches, S.cands.size(), S.dirOnly.size(), S.inObj.size());
        for (uintptr_t a : S.inObj) logf("p7cam: copy of the direction inside the player object at +0x%llx", (unsigned long long)(a - S.obj));
        std::sort(S.cands.begin(), S.cands.end(), [](const P71Cand &a, const P71Cand &b) { return a.posDist < b.posDist; });
    }
}

// ---- the sampler: follows the camera candidates while the tester pans, and times the game's frames the whole routine ----
#ifdef JO_HOST_TEST
static JoRhythm *p71Rhythm() { return nullptr; }
#else
static JoRhythm *p71Rhythm() {
    static JoRhythm *r = nullptr; static bool tried = false; if (r || tried) return r; tried = true;
    wchar_t p[MAX_PATH]; GetModuleFileNameW(nullptr, p, MAX_PATH); wchar_t *sl = wcsrchr(p, L'\\'); if (sl) wcscpy(sl + 1, L"xinput1_3.dll");
    HMODULE h = GetModuleHandleW(p); typedef JoRhythm *(WINAPI *G)(); G g = h ? (G)GetProcAddress(h, "JO_Rhythm") : nullptr; r = g ? g() : nullptr; return r;
}
#endif
struct P71Samp {
    volatile LONG run = 0, pan = 0; HANDLE th = nullptr; uintptr_t obj = 0; std::vector<P71Cand> chosen; JoRhythm *rh = nullptr; uintptr_t fcAddr = 0; int64_t qf = 1, qStart = 0;   // fcAddr (7-1B): the game's own frame counter in the exe, used when the controller stand-in gives no rhythm
    std::vector<int64_t> t; std::vector<float> base, cd; std::vector<int64_t> fAt; std::vector<float> fMs;   // samples; frame gaps and when they ended
    double costSum = 0, costMax = 0; long passes = 0; std::vector<std::pair<int64_t, int>> stepAt;   // when each routine step began (QPC), for the frame report
};
static P71Samp g_p71m;
static DWORD WINAPI p71SampThread(LPVOID) {
    P71Samp &M = g_p71m; LARGE_INTEGER q; timeBeginPeriod(1); int64_t lastRh = 0, nextAt = 0, step = 0, lastCAt = 0; uint32_t lastC = 0; bool haveC = false;
    M.t.reserve(4096); M.base.reserve(4096 * 3); M.cd.reserve((size_t)4096 * 3 * 96); M.fMs.reserve(2048); M.fAt.reserve(2048);
    while (M.run) {
        QueryPerformanceCounter(&q); int64_t now = q.QuadPart; step = M.qf * 6 / 1000;
        if (M.rh) { int64_t l = M.rh->last; if (l && l != lastRh) { if (!lastRh) lastRh = l; else if (l - lastRh > M.qf * 3 / 1000) { M.fAt.push_back(l); M.fMs.push_back((float)((l - lastRh) * 1000.0 / M.qf)); lastRh = l; } } }
        if (!M.rh && M.fcAddr) { uint32_t c = 0; if (p71Rd(M.fcAddr, &c, 4)) {   // 7-1B: the exe's frame counter changes once a frame: the time between changes is the frame time
            if (!haveC) { haveC = true; lastC = c; lastCAt = now; }
            else if (c != lastC) { uint32_t dc = c - lastC; double ms = (now - lastCAt) * 1000.0 / M.qf; lastC = c; lastCAt = now; if (dc >= 1 && dc <= 4 && ms > 2.0) { M.fAt.push_back(now); M.fMs.push_back((float)(ms / dc)); } } } }
        if (M.pan && now >= nextAt) {
            size_t n = M.chosen.size(); nextAt = now + step; float b[3]; bool ok = p71Rd(M.obj + 0x50, b, 12);
            if (!ok) { b[0] = b[1] = b[2] = NAN; }
            M.t.push_back(now); M.base.insert(M.base.end(), b, b + 3);
            for (size_t i = 0; i < n; i++) { float d[3]; if (!p71Rd(M.chosen[i].addr, d, 12)) d[0] = d[1] = d[2] = NAN; M.cd.insert(M.cd.end(), d, d + 3); }
            QueryPerformanceCounter(&q); double us = (q.QuadPart - now) * 1e6 / M.qf; M.costSum += us; if (us > M.costMax) M.costMax = us; M.passes++;
        }
        Sleep(1);
    }
    timeEndPeriod(1); return 0;
}
static void p71SampStop() { if (g_p71m.th) { InterlockedExchange(&g_p71m.run, 0); WaitForSingleObject(g_p71m.th, 3000); CloseHandle(g_p71m.th); g_p71m.th = nullptr; } }
static bool p71SampStart(uintptr_t obj, const std::vector<P71Cand> &chosen) {
    p71SampStop(); P71Samp &M = g_p71m; M.chosen = chosen; M.obj = obj; M.t.clear(); M.base.clear(); M.cd.clear(); M.fAt.clear(); M.fMs.clear(); M.stepAt.clear(); M.costSum = M.costMax = 0; M.passes = 0;
    LARGE_INTEGER f, q; QueryPerformanceFrequency(&f); QueryPerformanceCounter(&q); M.qf = f.QuadPart; M.qStart = q.QuadPart; M.rh = g_p71c.frames ? p71Rhythm() : nullptr; M.fcAddr = 0; if (g_p71c.frames && !M.rh) { p71ImgInit(); if (g_p71i.base) M.fcAddr = g_p71i.base + 0x2b592b0; } M.pan = 0;
    InterlockedExchange(&M.run, 1); M.th = CreateThread(nullptr, 0, p71SampThread, nullptr, 0, nullptr); if (M.th) SetThreadPriority(M.th, THREAD_PRIORITY_ABOVE_NORMAL); return M.th != nullptr;
}

// ---- after the pan: which candidate follows the camera, and how far ahead or behind ----
static double p71Median(std::vector<float> v) { if (v.empty()) return 0; std::sort(v.begin(), v.end()); return v[v.size() / 2]; }
static bool g_p71camFound = false; static char g_p71camText[24] = "NONE";
static void p71Analyse() {
    P71Samp &M = g_p71m; size_t ns = M.t.size(), nc = M.chosen.size();
    if (!nc) { logf("p7cam: no candidates to follow (the scan found no copy of the camera direction next to a position)"); return; }
    if (ns < 150) { logf("p7cam: the pan was too short: %zu samples", ns); return; }
    std::vector<double> tm(ns), yb(ns); const double R2D = 57.29578;
    for (size_t i = 0; i < ns; i++) tm[i] = (M.t[i] - M.t[0]) * 1000.0 / M.qf;
    auto unwrap = [&](std::vector<double> &y, bool *bad) { *bad = false; for (size_t i = 0; i < y.size(); i++) { if (!std::isfinite(y[i])) { *bad = true; return; } if (i) { while (y[i] - y[i - 1] > 180) y[i] -= 360; while (y[i] - y[i - 1] < -180) y[i] += 360; } } };
    double pmin = 1e9, pmax = -1e9; for (size_t i = 0; i < ns; i++) { const float *d = &M.base[i * 3]; yb[i] = atan2((double)d[0], (double)d[2]) * R2D; double pi = asin(std::max(-1.f, std::min(1.f, d[1]))) * R2D; if (std::isfinite(pi)) { pmin = std::min(pmin, pi); pmax = std::max(pmax, pi); } }
    bool bad; unwrap(yb, &bad); if (bad) { logf("p7cam: the camera direction in the player object could not be read during the pan"); return; }
    double ymin = *std::min_element(yb.begin(), yb.end()), ymax = *std::max_element(yb.begin(), yb.end());
    logf("p7cam: pan: %zu samples in %.1f s (every %.1f ms on average); camera turned %.0f degrees sideways and %.0f up/down; sampler cost %.0f us a pass (longest %.0f)", ns, tm[ns - 1] / 1000, tm[ns - 1] / ns, ymax - ymin, pmax - pmin, M.passes ? M.costSum / M.passes : 0, M.costMax);
    if (ymax - ymin < 25) { logf("p7cam: the pan was too small to tell candidates apart (need 25 degrees sideways, got %.0f): turn further next time", ymax - ymin); return; }
    const double DT = 4.0; size_t G = (size_t)(tm[ns - 1] / DT); if (G < 100) return;
    auto grid = [&](const std::vector<double> &y, std::vector<double> &o) { o.assign(G, 0); size_t j = 0; for (size_t g = 0; g < G; g++) { double tg = g * DT; while (j + 2 < ns && tm[j + 1] < tg) j++; double t0 = tm[j], t1 = tm[j + 1], w = t1 > t0 ? (tg - t0) / (t1 - t0) : 0; w = std::max(0.0, std::min(1.0, w)); o[g] = y[j] + (y[j + 1] - y[j]) * w; } };
    std::vector<double> gb; grid(yb, gb); const int LM = 50; double frameMs = p71Median(M.fMs); if (frameMs < 5 || frameMs > 60) frameMs = 16.67;
    int unreadable = 0, flat = 0; std::vector<P71Cand> out;
    for (size_t k = 0; k < nc; k++) {
        std::vector<double> y(ns); for (size_t i = 0; i < ns; i++) { const float *d = &M.cd[(i * nc + k) * 3]; double s = M.chosen[k].mirror ? -1 : 1; y[i] = atan2(s * (double)d[0], s * (double)d[2]) * R2D; }
        bool b2; unwrap(y, &b2); if (b2) { unreadable++; continue; }
        double lo = *std::min_element(y.begin(), y.end()), hi = *std::max_element(y.begin(), y.end()); if (hi - lo < 10) { flat++; continue; }
        std::vector<double> gc; grid(y, gc); double rl[2 * LM + 1], best = -2; int bl = 0;
        for (int L = -LM; L <= LM; L++) {
            double sa = 0, sb = 0, saa = 0, sbb = 0, sab = 0; int n = 0;
            for (int i = 0; i < (int)G; i++) { int j = i + L; if (j < 0 || j >= (int)G) continue; double a = gb[i], b = gc[j]; sa += a; sb += b; saa += a * a; sbb += b * b; sab += a * b; n++; }
            double ca = saa - sa * sa / n, cb = sbb - sb * sb / n, cv = sab - sa * sb / n; double r = (ca > 1e-9 && cb > 1e-9) ? cv / sqrt(ca * cb) : 0; rl[L + LM] = r; if (r > best) { best = r; bl = L; }
        }
        double lagS = bl; if (bl > -LM && bl < LM) { double a = rl[bl + LM - 1], b = rl[bl + LM], c = rl[bl + LM + 1], den = a - 2 * b + c; if (fabs(den) > 1e-9) lagS = bl + 0.5 * (a - c) / den; }
        double sa = 0, sb = 0, saa = 0, sab = 0; int n = 0; for (int i = 0; i < (int)G; i++) { int j = i + bl; if (j < 0 || j >= (int)G) continue; sa += gb[i]; sb += gc[j]; saa += gb[i] * gb[i]; sab += gb[i] * gc[j]; n++; }
        double va = saa - sa * sa / n, cv = sab - sa * sb / n; P71Cand c = M.chosen[k]; c.r = best; c.slope = va > 1e-9 ? cv / va : 0; c.lagMs = lagS * DT; c.yawRange = hi - lo; out.push_back(c);
    }
    std::sort(out.begin(), out.end(), [](const P71Cand &a, const P71Cand &b) { return a.r > b.r; });
    int good = 0; for (auto &c : out) if (c.r >= .95 && c.slope > .8 && c.slope < 1.25) good++;
    logf("p7cam: %zu candidates followed: %d follow the camera (correlation 0.95+, slope near 1), %d never turned, %d could not be read; frame gap in the game %.1f ms", nc, good, flat, unreadable, frameMs);
    char kb[96]; int shown = 0; float body[3]; bool haveBody = plPosRead(body);
    std::vector<uintptr_t> seenPg; int collapsed = 0;   // 7-1B: copies in the same 4 KB page are one finding; say how many were left out
    for (auto &c : out) {
        if (shown >= 10 || c.r < .8) break;
        uintptr_t pg = c.addr >> 12; if (std::find(seenPg.begin(), seenPg.end(), pg) != seenPg.end()) { collapsed++; continue; } seenPg.push_back(pg);
        shown++; p71ObjectOf(c);
        logf("p7cam: candidate %c at %llx (%s): correlation %.4f, slope %.3f, turned %.0f degrees%s; it %s the camera in the player object by %.1f ms = %.2f frames", 'A' + shown - 1, (unsigned long long)c.addr, p71Kind(c.addr, kb, sizeof kb), c.r, c.slope, c.yawRange, c.mirror ? ", mirrored (minus the direction)" : "",
             c.lagMs < 0 ? "LEADS" : "lags", fabs(c.lagMs), fabs(c.lagMs) / frameMs);
        logf("p7cam:   its object: %s; the direction sits at +0x%llx; a position %.2f units from the camera position follows at %+d bytes: (%.2f, %.2f, %.2f)", c.objStart ? "starts at a class table" : "no class table found just before it", c.objStart ? (unsigned long long)(c.addr - c.objStart) : 0ull, c.posDist, c.posOff, c.pos[0], c.pos[1], c.pos[2]);
        if (c.vt) logf("p7cam:   class +0x%llx (object %llx)", (unsigned long long)(c.vt - g_p71i.base), (unsigned long long)c.objStart);
        if (shown <= 3) { float cp[3]; if (p71Rd(g_pl.obj + 0x60, cp, 12) && haveBody)
            logf("p7cam: origin: +0x60 is %.2f above Snake's body, candidate %c's position is %.2f above it (%.2f units from +0x60: dx %.2f dy %.2f dz %.2f); the marker aims at the body plus 1.8", cp[1] - body[1], 'A' + shown - 1, c.pos[1] - body[1], c.posDist, c.pos[0] - cp[0], c.pos[1] - cp[1], c.pos[2] - cp[2]); }
    }
    if (collapsed) logf("p7cam: %d more candidates in the same memory pages as the ones above (left out)", collapsed);
    if (!shown) logf("p7cam: NO candidate follows the camera: the render camera is not a plain copy of the direction (it may keep a matrix or a quaternion)");
    g_p71camFound = shown > 0 && out[0].r >= .95; if (g_p71camFound) snprintf(g_p71camText, sizeof g_p71camText, "r %.3f %s%.0f ms", out[0].r, out[0].lagMs < 0 ? "-" : "+", fabs(out[0].lagMs)); else snprintf(g_p71camText, sizeof g_p71camText, "NONE");
}

// ---- the routine ----
enum { P71_HOLD, P71_PAN, P71_STAND0, P71_CROUCH, P71_UP1, P71_CRAWL, P71_UP2, P71_WALK, P71_RUN, P71_AIM, P71_STAND1, P71_N };
static const struct P71StepDef { const char *head, *sub; int secs, pose; } kP71[P71_N] = {
    { "HOLD STILL", "no mouse, no keys: reading memory", 0, -1 }, { "TURN THE CAMERA", "slowly: left and right, then up and down", 12, -1 },
    { "STAND STILL", "no keys: the clock is read now", 5, 0 }, { "CROUCH", "hold crouch", 4, 1 }, { "STAND UP", "let go of crouch", 3, -1 }, { "CRAWL", "lie down and stay", 4, 2 },
    { "STAND UP", "get up", 4, -1 }, { "WALK", "walk slowly, straight ahead", 4, 3 }, { "RUN", "run, straight ahead", 4, 4 }, { "AIM", "hold aim, move the mouse a little", 5, 5 }, { "STAND STILL", "last look: no keys", 4, 6 } };
static const char *kP71Pose[7] = { "stand", "crouch", "crawl", "walk", "run", "aim", "stand again" };
struct P71Run { bool on = false, paused = false, scanStarted = false, dirWait = false, waitObj = false; int step = -1; ULONGLONG activeMs = 0, lastTick = 0, startedAt = 0, scanAt = 0; int clockSnaps = 0; };
static P71Run g_p71r;
struct P71Pose { std::vector<uint32_t> w; int n = 0; };
static P71Pose g_p71p[7];
struct P71Aim { double yc, pc, yf; bool hasF; int step; };
static std::vector<P71Aim> g_p71aim;
static char g_p71res[8][24]; static int g_p71tone[8]; static ULONGLONG g_p71resAt = 0; static bool g_p71haveRes = false;
static void p71SetRes(int i, int tone, const char *fmt, ...) { va_list ap; va_start(ap, fmt); vsnprintf(g_p71res[i], 24, fmt, ap); va_end(ap); g_p71tone[i] = tone; }

// ---- pose watch ----
static void p71PoseAnalyse() {
    const int W = SC_WORDS, NP = 7; int fieldsEnum = 0, fieldsSpeed = 0;
    for (int p = 0; p < NP; p++) if (g_p71p[p].n < 5) { logf("p7pose: not enough samples for %s (%d): the pose watch is incomplete", kP71Pose[p], g_p71p[p].n); p71SetRes(2, HT_DIM, "INCOMPLETE"); return; }
    struct Fld { int w; uint32_t mode[NP]; int stable; int differ; }; std::vector<Fld> fl;
    std::vector<double> mean[NP]; for (int p = 0; p < NP; p++) mean[p].assign(W, 0);
    for (int w = 0; w < W; w++) {
        Fld f; f.w = w; f.stable = 0; f.differ = 0;
        for (int p = 0; p < NP; p++) {
            const P71Pose &P = g_p71p[p]; uint32_t bestV = 0; int bestN = 0; double sum = 0; int fin = 0;
            for (int i = 0; i < P.n; i++) { uint32_t v = P.w[(size_t)i * W + w]; int c = 0; for (int j = 0; j < P.n; j++) if (P.w[(size_t)j * W + w] == v) c++; if (c > bestN) { bestN = c; bestV = v; }
                float fv; memcpy(&fv, &v, 4); if (std::isfinite(fv) && fabsf(fv) < 1e6f) { sum += fv; fin++; } }
            f.mode[p] = bestV; if (bestN * 10 >= P.n * 8) f.stable++; mean[p][w] = fin ? sum / fin : 0;
        }
        fl.push_back(f);
    }
    std::vector<std::pair<int, int>> rank;   // (how many poses differ from the first stand, offset)
    for (auto &f : fl) {
        if (f.mode[0] != f.mode[6] || f.stable < 5) continue;   // a stance field comes back to its value on standing, and holds steady in most poses
        int d = 0; for (int p = 1; p < 6; p++) if (f.mode[p] != f.mode[0]) d++; if (d) rank.push_back({ d, f.w });
    }
    std::sort(rank.begin(), rank.end(), [](auto &a, auto &b) { return a.first != b.first ? a.first > b.first : a.second < b.second; });
    fieldsEnum = (int)rank.size();
    logf("p7pose: %d numbers in the player object hold a steady value per pose and come back on standing (first lines: the ones that change in the most poses)", fieldsEnum);
    for (size_t i = 0; i < rank.size() && i < 40; i++) { const Fld &f = fl[rank[i].second];
        logf("p7pose: +0x%x: stand %x, crouch %x, crawl %x, walk %x, run %x, aim %x, stand again %x  (%d poses differ)", f.w * 4, f.mode[0], f.mode[1], f.mode[2], f.mode[3], f.mode[4], f.mode[5], f.mode[6], rank[i].first); }
    for (int w = 0; w < W && fieldsSpeed < 12; w++) {   // numbers that grow with speed: zero standing, more walking, more running
        double s0 = mean[0][w], s6 = mean[6][w], wk = mean[3][w], rn = mean[4][w];
        if (fabs(s0) < .02 && fabs(s6) < .02 && wk > .2 && wk < 100 && rn > wk * 1.15 && rn < 400) { fieldsSpeed++; logf("p7pose: +0x%x looks like speed: stand %.2f, crouch %.2f, crawl %.2f, walk %.2f, run %.2f, aim %.2f", w * 4, s0, mean[1][w], mean[2][w], wk, rn, mean[5][w]); } }
    p71SetRes(2, fieldsEnum ? HT_WHITE : HT_DIM, "%d STANCE · %d SPEED", fieldsEnum, fieldsSpeed);
}
static void p71AimReport() {
    for (int pass = 0; pass < 2; pass++) {
        int want = pass == 0 ? P71_PAN : P71_AIM; std::vector<P71Aim> v; for (auto &a : g_p71aim) if (a.step == want) v.push_back(a);
        if (v.size() < 10) { logf("p7aim: %s: only %zu samples", pass ? "aim step" : "pan", v.size()); continue; }
        auto unwrap = [&](bool face) { double prev = 0; std::vector<double> o; for (size_t i = 0; i < v.size(); i++) { double y = face ? v[i].yf : v[i].yc; if (i) { while (y - prev > 180) y -= 360; while (y - prev < -180) y += 360; } prev = y; o.push_back(y); } return o; };
        std::vector<double> yc = unwrap(false), yf = unwrap(true); double c0 = *std::min_element(yc.begin(), yc.end()), c1 = *std::max_element(yc.begin(), yc.end()), f0 = *std::min_element(yf.begin(), yf.end()), f1 = *std::max_element(yf.begin(), yf.end());
        double p0 = 1e9, p1 = -1e9; for (auto &a : v) { p0 = std::min(p0, a.pc); p1 = std::max(p1, a.pc); }
        bool hasF = v[0].hasF; double r = 0;
        if (hasF) { double sa = 0, sb = 0, saa = 0, sbb = 0, sab = 0; size_t n = v.size(); for (size_t i = 0; i < n; i++) { sa += yc[i]; sb += yf[i]; saa += yc[i] * yc[i]; sbb += yf[i] * yf[i]; sab += yc[i] * yf[i]; } double ca = saa - sa * sa / n, cb = sbb - sb * sb / n; if (ca > 1e-6 && cb > 1e-6) r = (sab - sa * sb / n) / sqrt(ca * cb); }
        logf("p7aim: %s (%zu samples at 10 Hz): camera yaw moved %.0f degrees, camera pitch %.0f to %.0f; body facing %s moved %.0f degrees%s", pass ? "aiming" : "panning", v.size(), c1 - c0, p0, p1, hasF ? "" : "(not known)", hasF ? f1 - f0 : 0.0,
             hasF ? (r > .9 ? "; the body follows the camera's yaw" : r < .3 ? "; the body does NOT follow the camera's yaw" : "; the body follows the camera only partly") : "");
    }
}

// ---- clock hunt: numbers in the exe's data that grow steadily while the tester stands still ----
struct P71Snap { std::vector<uint8_t> b; std::vector<uint32_t> rva, len; ULONGLONG at = 0; };
static P71Snap g_p71c3[3];
static bool p71SnapRead(P71Snap &o) {
    o.b.clear(); o.rva.clear(); o.len.clear(); auto *nt = p6Nt(); if (!nt) return false; uintptr_t base = (uintptr_t)p6Base(); IMAGE_SECTION_HEADER *sec = IMAGE_FIRST_SECTION(nt);
    for (unsigned i = 0; i < nt->FileHeader.NumberOfSections; i++) {
        char nm[9]; p6SecName(sec[i], nm); if (strncmp(nm, ".data", 5) || !(sec[i].Characteristics & IMAGE_SCN_MEM_WRITE)) continue;
        uintptr_t a = base + sec[i].VirtualAddress, end = a + (sec[i].Misc.VirtualSize ? sec[i].Misc.VirtualSize : sec[i].SizeOfRawData);
        while (a < end && o.b.size() < (24u << 20)) {
            MEMORY_BASIC_INFORMATION mi; if (!VirtualQuery((void *)a, &mi, sizeof mi)) break; uintptr_t rEnd = std::min<uintptr_t>((uintptr_t)mi.BaseAddress + mi.RegionSize, end);
            if (mi.State == MEM_COMMIT && p6Readable(mi.Protect) && rEnd > a) { size_t n = (rEnd - a) & ~(size_t)3; size_t at = o.b.size(); o.b.resize(at + n); if (p71Rd(a, &o.b[at], n)) { o.rva.push_back((uint32_t)(a - base)); o.len.push_back((uint32_t)n); } else o.b.resize(at); }
            a = rEnd;
        }
    }
    o.at = GetTickCount64(); return !o.b.empty();
}
static void p71ClockAnalyse() {
    P71Snap *s = g_p71c3; if (s[0].b.size() != s[1].b.size() || s[1].b.size() != s[2].b.size() || s[0].b.empty()) { logf("p7time: clock hunt: the readable data changed shape between looks: nothing to compare"); p71SetRes(3, HT_DIM, "NONE"); return; }
    double dt1 = (s[1].at - s[0].at) / 1000.0, dt2 = (s[2].at - s[1].at) / 1000.0; const uint32_t *A = (const uint32_t *)s[0].b.data(), *B = (const uint32_t *)s[1].b.data(), *C = (const uint32_t *)s[2].b.data();
    struct Hit { uint32_t rva; double rate; bool fl; double score; }; std::vector<Hit> hits; size_t o = 0; static const double ref[] = { 1, 30, 59.94, 60, 120, 1000 };
    for (size_t seg = 0; seg < s[0].rva.size(); seg++) for (size_t w = 0; w < s[0].len[seg] / 4; w++, o += 4) {
        size_t k = o / 4; uint32_t a = A[k], b = B[k], c = C[k]; if (a == b && b == c) continue; uint32_t rva = s[0].rva[seg] + (uint32_t)(w * 4);
        if (b > a && c > b && (b - a) < 100000 && (c - b) < 400000) { double r1 = (b - a) / dt1, r2 = (c - b) / dt2; if (r1 >= .5 && r1 <= 5000 && fabs(r2 - r1) < .08 * r1 + 2.5 / dt2) { double sc = 1e9; for (double q : ref) sc = std::min(sc, fabs(log(r1 / q))); hits.push_back({ rva, r1, false, sc }); } continue; }
        float fa, fb, fc; memcpy(&fa, &a, 4); memcpy(&fb, &b, 4); memcpy(&fc, &c, 4);
        if (std::isfinite(fa) && std::isfinite(fb) && std::isfinite(fc) && fa >= 0 && fb > fa && fc > fb && fc < 1e9f) { double r1 = (fb - fa) / dt1, r2 = (fc - fb) / dt2; if (r1 >= .5 && r1 <= 3000 && fabs(r2 - r1) < .05 * r1 + 1e-3 / dt2) { double sc = 1e9; for (double q : ref) sc = std::min(sc, fabs(log(r1 / q))); hits.push_back({ rva, r1, true, sc }); } }
    }
    std::sort(hits.begin(), hits.end(), [](const Hit &a, const Hit &b) { return a.score < b.score; });
    logf("p7time: clock hunt (%.1f s and %.1f s apart, %zu KB of the exe's data): %zu numbers grow at a steady rate while standing still", dt1, dt2, s[0].b.size() / 1024, hits.size());
    for (size_t i = 0; i < hits.size() && i < 25; i++) logf("p7time: clock: +0x%x as %s grows %.2f a second%s", hits[i].rva, hits[i].fl ? "a decimal number" : "a whole number", hits[i].rate, hits[i].score < .08 ? "  <- close to a round rate (1, 30, 60, 120 or 1000 a second)" : "");
    int close = 0; for (auto &h : hits) if (h.score < .08) close++; p71SetRes(3, close ? HT_WHITE : HT_DIM, close ? "%d CANDIDATES" : "NONE", close);
    for (int i = 0; i < 3; i++) { s[i].b.clear(); s[i].b.shrink_to_fit(); }
}

// ---- frame times, from the game's own rhythm counter timed by the sampler ----
static void p71FrameReport() {
    P71Samp &M = g_p71m; size_t n = M.fMs.size(); if (!n) { logf("p7time: frames: no frame gaps timed (%s)", M.rh ? "the game asked for the controller too rarely" : M.fcAddr ? "the frame counter did not change" : "no frame source: [p7] frames=0"); p71SetRes(4, HT_DIM, "NONE"); return; }
    std::vector<float> v = M.fMs; std::sort(v.begin(), v.end()); double sum = 0; for (float x : v) sum += x; double avg = sum / n; int o25 = 0, o33 = 0, o50 = 0, o100 = 0; for (float x : v) { if (x > 25) o25++; if (x > 33.4f) o33++; if (x > 50) o50++; if (x > 100) o100++; }
    logf("p7time: frames (%s): %zu timed gaps: average %.2f ms (%.1f a second), middle %.2f, 95%% under %.2f, 99%% under %.2f, longest %.1f; over 25 ms: %d, over 33 ms: %d, over 50 ms: %d, over 100 ms: %d", M.rh ? "controller stand-in" : "exe frame counter", n, avg, 1000 / avg, v[n / 2], v[n * 95 / 100], v[n * 99 / 100], v.back(), o25, o33, o50, o100);
    std::vector<std::pair<float, size_t>> big; for (size_t i = 0; i < n; i++) if (M.fMs[i] > 33.4f) big.push_back({ M.fMs[i], i }); std::sort(big.begin(), big.end(), [](auto &a, auto &b) { return a.first > b.first; });
    for (size_t i = 0; i < big.size() && i < 6; i++) { double at = (M.fAt[big[i].second] - M.qStart) * 1.0 / M.qf; int st = -1; for (auto &s : M.stepAt) if (M.fAt[big[i].second] >= s.first) st = s.second; logf("p7time: long gap %.1f ms at %.1f s into the routine (step %s)", big[i].first, at, st >= 0 ? kP71[st].head : "before the steps"); }
    for (size_t k = 0; k < M.stepAt.size(); k++) { int64_t a = M.stepAt[k].first, b = k + 1 < M.stepAt.size() ? M.stepAt[k + 1].first : INT64_MAX; double s = 0, mx = 0; int c = 0;
        for (size_t i = 0; i < n; i++) if (M.fAt[i] >= a && M.fAt[i] < b) { s += M.fMs[i]; c++; mx = std::max(mx, (double)M.fMs[i]); }
        if (c) logf("p7time: step %d %s: %d frames, average %.2f ms, longest %.1f", M.stepAt[k].second + 1, kP71[M.stepAt[k].second].head, c, s / c, mx); }
    p71SetRes(4, o100 ? HT_AMBER : HT_WHITE, "%.1f MS · %d OVER 33", avg, o33);
}

// ---- the environment: Wine/Proton, the graphics API, the picture, how our panels stack on the game ----
static HWND g_p71hud[11];   // our panels' windows (set by the HUD thread)
#ifdef JO_HOST_TEST
static void p71Env(const char *) {}
#else
static void p71Env(const char *why) {
    if (!g_p71c.env) return;
    HMODULE nt = GetModuleHandleW(L"ntdll.dll"); typedef const char *(CDECL *WV)(); typedef void (CDECL *WH)(const char **, const char **);
    WV wv = nt ? (WV)GetProcAddress(nt, "wine_get_version") : nullptr; WH wh = nt ? (WH)GetProcAddress(nt, "wine_get_host_version") : nullptr;
    if (wv) { const char *sys = "?", *rel = "?"; if (wh) wh(&sys, &rel); logf("p7env: (%s) running under Wine %s on %s %s", why, wv(), sys, rel); } else logf("p7env: (%s) running on Windows (no Wine)", why);
    const wchar_t *apis[] = { L"d3d9.dll", L"d3d11.dll", L"d3d12.dll", L"dxgi.dll", L"vulkan-1.dll", L"dxvk_d3d11.dll", L"vkd3d-proton.dll", L"d3d12core.dll" }; char line[300]; int m = snprintf(line, sizeof line, "p7env: graphics libraries loaded:");
    for (const wchar_t *a : apis) if (GetModuleHandleW(a)) { char nb[40]; snprintf(nb, sizeof nb, "%ls", a); m = p71Cat(line, sizeof line, m, " %s", nb); }
    logf("%s", line);
    HWND g = gameWindow(); p7Screen(g, true);
    logf("p7env: picture model: focal length %.1f%s, field of view across the width %.1f degrees; aspect %.3f; the marker uses %s", g_mk.focal, g_mk.focalOk ? "" : " (not read)", jpHFovDeg(g_mk.focal), g_mk.aspect, g_mk.useFocal ? "the game's focal length" : "the manual angle");
    int vis = 0, top = 0, above = 0, total = 0;
    for (HWND h : g_p71hud) { if (!h) continue; total++; if (IsWindowVisible(h)) vis++; if (GetWindowLongW(h, GWL_EXSTYLE) & WS_EX_TOPMOST) top++;
        if (g && IsWindowVisible(h)) { HWND w = h; int guard = 0; bool found = false; while ((w = GetWindow(w, GW_HWNDNEXT)) && guard++ < 400) if (w == g) { found = true; break; } if (found) above++; } }
    logf("p7env: overlay windows: %d made, %d visible now, %d topmost, %d above the game window in the stacking order; hide mode: %s", total, vis, top, above, "see [hud] hide_mode");
    logf("p7env: the game window is %s; foreground window class: %s", g && IsWindow(g) ? "there" : "not found", [] { char cn[64] = "?"; HWND f = GetForegroundWindow(); if (f) GetClassNameA(f, cn, sizeof cn); static char out[64]; snprintf(out, sizeof out, "%s", cn); return out; }());
}
#endif

// ---- the area: the data block the game's own "current location / mission" functions read ----
struct P71Area { bool init = false, ok = false; uintptr_t block[2] = {}; uint32_t last[2][16] = {}; ULONGLONG at = 0; int lines = 0; };
static P71Area g_p71a;
#ifdef JO_HOST_TEST
static void p71AreaTick(ULONGLONG) {}
#else
// 7-1B: follow a getter that returns an object: 'mov rax,[global]; ret', or 'call inner' followed by 'mov rax,[rax+disp]', up to three calls deep
static bool p71Getter(uintptr_t at, int depth, uintptr_t base, uintptr_t *out, uintptr_t *glob, char *trace, size_t tn, int *tl) {
    uint8_t b[24] = {}; if (depth > 3 || !p71Rd(at, b, 24)) return false;
    *tl = p71Cat(trace, tn, *tl, " [+0x%llx:", (unsigned long long)(at - base)); for (int i = 0; i < 12; i++) *tl = p71Cat(trace, tn, *tl, "%02x", b[i]); *tl = p71Cat(trace, tn, *tl, "]");
    int o = 0; if (b[0] == 0x48 && b[1] == 0x83 && b[2] == 0xec) o = 4;
    if (b[o] == 0x48 && b[o + 1] == 0x8b && b[o + 2] == 0x05) { int32_t d; memcpy(&d, b + o + 3, 4); uintptr_t g = at + o + 7 + d; if (glob) *glob = g; return p71Rd(g, out, 8) && *out; }
    if (b[o] == 0xe8) { int32_t rel; memcpy(&rel, b + o + 1, 4); uintptr_t v = 0; if (!p71Getter(at + o + 5 + rel, depth + 1, base, &v, glob, trace, tn, tl) || !v) return false;
        const uint8_t *a = b + o + 5;
        if (a[0] == 0x48 && a[1] == 0x8b && a[2] == 0x40) return p71Rd(v + a[3], out, 8) && *out;
        if (a[0] == 0x48 && a[1] == 0x8b && a[2] == 0x80) { int32_t d; memcpy(&d, a + 3, 4); return p71Rd(v + (uintptr_t)(intptr_t)d, out, 8) && *out; }
        *out = v; return true; }
    return false;
}
static void p71AreaTick(ULONGLONG now) {
    if (!g_p71c.area || now - g_p71a.at < 1000) return;
    g_p71a.at = now; p71ImgInit();
    if (!g_p71a.init && g_pl.obj) {
        g_p71a.init = true; uintptr_t base = g_p71i.base; static const struct { const char *n; uint32_t rva; } fn[2] = { { "GetCurrentLocationId", 0x9111d0 }, { "GetCurrentMissionId", 0x911210 } };
        for (int k = 0; k < 2; k++) {
            uint8_t b[48] = {}; if (!p71Rd(base + fn[k].rva, b, 48)) continue;
            char hx[160]; int m = 0; for (int i = 0; i < 48; i++) m = p71Cat(hx, sizeof hx, m, "%02x", b[i]); logf("p7area: %s +0x%x code: %s", fn[k].n, fn[k].rva, hx);
            if (!(b[0] == 0x48 && b[1] == 0x83 && b[2] == 0xec && b[3] == 0x28 && b[4] == 0xe8)) continue;   // sub rsp,28; call getter
            int32_t rel; memcpy(&rel, b + 5, 4); uintptr_t g = base + fn[k].rva + 9 + rel; uintptr_t obj = 0, glob = 0, blk = 0; char tr[200]; int tl = 0; tr[0] = 0;
            if (!p71Getter(g, 0, base, &obj, &glob, tr, sizeof tr, &tl)) { logf("p7area: %s: the getter chain gave no object:%s", fn[k].n, tr); continue; }
            logf("p7area: %s: the getter chain:%s -> object %llx", fn[k].n, tr, (unsigned long long)obj);
            uint32_t off = 0; if (b[9] == 0x48 && b[10] == 0x8b && b[11] == 0x88) memcpy(&off, b + 12, 4); else { logf("p7area: %s: no 'mov rcx,[rax+off]' after the call", fn[k].n); continue; }
            if (!p71Rd(obj + off, &blk, 8) || !blk) { logf("p7area: %s: the pointer at +0x%x is empty", fn[k].n, off); continue; }
            g_p71a.block[k] = blk; g_p71a.ok = true; p71Rd(blk, g_p71a.last[k], 64); char vh[240]; int v = 0; for (int i = 0; i < 16; i++) v = p71Cat(vh, sizeof vh, v, " %x", g_p71a.last[k][i]);
            logf("p7area: %s reads a block at %llx (global +0x%llx, field +0x%x); first 16 numbers:%s", fn[k].n, (unsigned long long)blk, (unsigned long long)(glob ? glob - base : 0), off, vh);
        }
    }
    if (g_p71a.ok) for (int k = 0; k < 2; k++) if (g_p71a.block[k]) { uint32_t cur[16]; if (!p71Rd(g_p71a.block[k], cur, 64)) continue;
        for (int i = 0; i < 16; i++) if (cur[i] != g_p71a.last[k][i] && g_p71a.lines < 60) { g_p71a.lines++; logf("p7area: %s block +0x%x: %x -> %x", k ? "mission" : "location", i * 4, g_p71a.last[k][i], cur[i]); g_p71a.last[k][i] = cur[i]; } }
}
#endif

// ---- starting a scan, the routine, and its end ----
static bool p71ScanStart(bool cam, bool inst, bool *needTurn) {
    P71Scan &S = g_p71s; if (needTurn) *needTurn = false; if (S.state == 1) return false;
    if (!g_pl.obj || g_pl.lostAt) { static ULONGLONG said = 0; ULONGLONG nw = GetTickCount64(); if (nw - said > 5000) { said = nw; logf("p7: no scan: the game has no player object right now"); } return false; }   // 7-1B: said once, not each time if (S.th) { WaitForSingleObject(S.th, 100); CloseHandle(S.th); S.th = nullptr; }
    p71ImgInit(); S.cands.clear(); S.dirOnly.clear(); S.inst.clear(); S.inObj.clear(); S.census.clear(); S.sample.clear(); S.wantCam = cam && g_p71c.camera; S.wantInst = inst && g_p71c.inst; S.obj = g_pl.obj; S.vtable = 0; S.reported = false; S.moved = 0; S.restarts = 0; S.pct = 0; S.bytes = S.total = 0; S.ms = 0; S.matches = 0;
    if (!S.wantCam && !S.wantInst) return false;
    if (S.wantCam) { if (!p71ReadCam(S.obj, S.d0, S.p0)) return false; if (!p71DirOk(S.d0)) { if (needTurn) *needTurn = true; return false; } }
    if (S.wantInst) { uintptr_t v = 0; if (p71Rd(S.obj, &v, 8) && p71IsVtable(v)) S.vtable = v; else logf("p7inst: the player object does not start with a class table (first word %llx): its own class cannot be counted, the census still runs", (unsigned long long)v); }
    S.state = 1; S.th = CreateThread(nullptr, 0, p71ScanThread, nullptr, 0, nullptr); if (!S.th) { S.state = 3; return false; }
    logf("p7: heap scan started (camera %s, classes %s), direction %.3f %.3f %.3f, camera position %.1f %.1f %.1f", S.wantCam ? "yes" : "no", S.wantInst ? "yes" : "no", S.d0[0], S.d0[1], S.d0[2], S.p0[0], S.p0[1], S.p0[2]); return true;
}
static void p71Stop(const char *why, bool good);
static void p71Begin() {
    g_p71r.step = P71_HOLD; g_p71r.startedAt = g_p71r.lastTick = GetTickCount64(); g_p71haveRes = false; for (int i = 0; i < 8; i++) { g_p71res[i][0] = 0; g_p71tone[i] = HT_DIM; }
    for (auto &p : g_p71p) { p.w.clear(); p.n = 0; } g_p71aim.clear(); g_p71camFound = false; snprintf(g_p71camText, sizeof g_p71camText, "NONE");
    for (auto &x : g_p71c3) { x.b.clear(); } p71SampStart(g_pl.obj, std::vector<P71Cand>());
    { LARGE_INTEGER q; QueryPerformanceCounter(&q); g_p71m.stepAt.push_back({ q.QuadPart, 0 }); }
    logf("p7: 7-1A routine started (loader %s, plan scale %d%%)", JO_VERSION, g_p71c.scale); p71Env("routine start"); hudEvent(HT_WHITE, "7-1A routine started"); play(jo_snd_step);
}
static void p71Start(DWORD tick) {
    if (g_p71r.on) return;
    if (g_p71s.state == 1) { notice("SCAN RUNNING", "wait for the class census to finish", tick); sound(3); return; }
    g_p71r = P71Run(); g_p71r.on = true; g_p71r.step = P71_HOLD; g_p71r.startedAt = g_p71r.lastTick = GetTickCount64();
    if (!g_pl.obj || g_pl.lostAt || !plValid()) {   // 7-1B: no player object yet: wait for it, say so on the screen, and write one line
        g_p71r.waitObj = true; logf("p7: 7-1A routine: waiting for the player object (up to 60 s)"); hudEvent(HT_AMBER, "Waiting for the player object"); play(jo_snd_step); return; }
    p71Begin();
}
static void p71Advance() {
    P71Run &R = g_p71r; P71Samp &M = g_p71m; LARGE_INTEGER q;
    if (R.step == P71_PAN) { InterlockedExchange(&M.pan, 0); Sleep(40); p71Analyse(); }
    if (R.step == P71_STAND0 && g_p71c.clock) { if (R.clockSnaps >= 3) p71ClockAnalyse(); else { logf("p7time: clock hunt: only %d looks were taken", R.clockSnaps); p71SetRes(3, HT_DIM, "NONE"); } }
    R.step++; R.activeMs = 0; if (R.step == P71_PAN && !(g_p71c.camera && !g_p71s.cands.empty())) { logf("p7cam: pan skipped: %s", g_p71c.camera ? "no candidates to follow" : "camera hunt switched off"); R.step++; }
    if (R.step == P71_STAND0 && !g_p71c.pose && !g_p71c.clock) { }
    if (R.step < P71_N) {
        QueryPerformanceCounter(&q); M.stepAt.push_back({ q.QuadPart, R.step }); logf("p7: step %d of %d: %s (%s)", R.step + 1, P71_N, kP71[R.step].head, kP71[R.step].sub); hudEvent(HT_AMBER, "Step %d: %s", R.step + 1, kP71[R.step].head); play(jo_snd_step);
        if (R.step == P71_PAN) { P71Scan &S = g_p71s; std::vector<P71Cand> ch; for (auto &c : S.cands) { if (ch.size() >= 96) break; ch.push_back(c); } for (auto &c : S.dirOnly) { if (ch.size() >= 112) break; ch.push_back(c); } M.chosen = ch; InterlockedExchange(&M.pan, 1); }
    }
}
static void p71Finish(bool good, const char *why) {
    P71Run &R = g_p71r; InterlockedExchange(&g_p71m.pan, 0); p71SampStop(); R.on = false;
    if (good) { if (g_p71c.pose) p71PoseAnalyse(); p71AimReport(); if (g_p71c.frames) p71FrameReport(); }
    P71Scan &S = g_p71s; if (S.wantInst && S.state == 2) { int own = S.vtable ? S.census[S.vtable] : 0; p71SetRes(1, HT_WHITE, "%zu CLASSES · %d OF OURS", S.census.size(), own); } else p71SetRes(1, HT_DIM, "NOT RUN");
    p71SetRes(0, g_p71camFound ? HT_WHITE : HT_DIM, "%s", g_p71camText); p71SetRes(5, HT_WHITE, "%.0f S", (GetTickCount64() - R.startedAt) / 1000.0);
    g_p71haveRes = true; g_p71resAt = GetTickCount64();
    logf("p7: 7-1A routine %s after %.0f s (%s)", good ? "complete" : "stopped", (GetTickCount64() - R.startedAt) / 1000.0, why); play(good ? jo_snd_complete : jo_snd_failed);
    hudEvent(good ? HT_GREEN : HT_AMBER, good ? "7-1A done \xC2\xB7 send the report" : "7-1A stopped: %s", why);
}
static void p71Stop(const char *why, bool good) { if (g_p71r.on) p71Finish(good, why); }
static void p71Census(DWORD tick) {
    if (g_p71r.on || g_p71s.state == 1) { notice("BUSY", "the routine or a scan is running", tick); sound(3); return; }
    if (!g_pl.obj || g_pl.lostAt) { notice("NO PLAYER OBJECT", "load into the game first", tick); sound(3); return; }
    if (p71ScanStart(false, true, nullptr)) { logf("p7inst: class census started (Ctrl+Alt+C)"); hudEvent(HT_WHITE, "Class census started"); } else logf("p7inst: class census not started");
}
static void p71Run(bool front, ULONGLONG now, DWORD tick) {
    P71Run &R = g_p71r; ULONGLONG dt = now - R.lastTick; R.lastTick = now; if (dt > 400) dt = 400;
    if (R.waitObj) {
        if (g_pl.obj && !g_pl.lostAt && plValid()) { R.waitObj = false; p71Begin(); }
        else if (now - R.startedAt > 60000) p71Stop("no player object in 60 s: load into the game, wait 15 s and try again", false);
        return; }
    if (!g_pl.obj || g_pl.lostAt || g_pl.obj != g_p71s.obj) { p71Stop("the player object is gone (a load?)", false); return; }
    R.paused = !front; if (!front) return;
    if (R.step == P71_HOLD) {
        if (!R.scanStarted) { bool turn = false; if (p71ScanStart(true, true, &turn)) { R.scanStarted = true; R.scanAt = now; R.dirWait = false; } else { R.dirWait = turn; if (!turn && g_p71s.state != 1) { logf("p7: no scan this time (switched off or the camera could not be read)"); p71Advance(); } } }
        else if (g_p71s.state == 2) { p71Advance(); }
        else if (g_p71s.state == 3 || now - R.scanAt > 240000) { p71Stop(g_p71s.state == 3 ? "the scan stopped" : "the scan took too long", false); }
        return;
    }
    R.activeMs += dt; const P71StepDef &sd = kP71[R.step];
    if (sd.pose >= 0 && g_p71c.pose && R.activeMs >= 1000 && g_p71p[sd.pose].n < 80) { uint32_t b[SC_WORDS]; if (plRead(g_pl.obj, b, sizeof b)) { P71Pose &P = g_p71p[sd.pose]; P.w.insert(P.w.end(), b, b + SC_WORDS); P.n++; } }
    if (R.step == P71_PAN || R.step == P71_AIM) { float d[3], f[3], deg = 0, fv[3]; if (plRead(g_pl.obj + 0x50, d, 12)) { P71Aim a; a.yc = atan2((double)d[0], (double)d[2]) * 57.29578; a.pc = asin(std::max(-1.f, std::min(1.f, d[1]))) * 57.29578; a.hasF = plFacing(&deg, fv); a.yf = deg; a.step = R.step; g_p71aim.push_back(a); (void)f; } }
    if (R.step == P71_STAND0 && g_p71c.clock) { static const int at[3] = { 300, 1300, 3300 }; if (R.clockSnaps < 3 && R.activeMs >= (ULONGLONG)at[R.clockSnaps]) { if (p71SnapRead(g_p71c3[R.clockSnaps])) R.clockSnaps++; else R.clockSnaps = 9; } }
    if (R.activeMs >= (ULONGLONG)sd.secs * 10u * g_p71c.scale) { p71Advance(); if (R.step >= P71_N) p71Finish(true, "all steps done"); }
    (void)tick;
}

// ---- what the HUD shows ----
static bool p71Active() { return g_p71r.on; }
static bool p71View(char *h, size_t hn, char *d, size_t dn, float *pr, long *left, int *idx, int *n, int *tone) {
    P71Run &R = g_p71r; if (!R.on) return false; *idx = R.step; *n = P71_N; *left = 0;
    if (R.waitObj) { *pr = 0; *tone = HT_AMBER; snprintf(h, hn, "WAITING FOR THE GAME"); snprintf(d, dn, "no player object yet \xC2\xB7 load in and wait, nothing to press"); return true; }
    if (R.step == P71_HOLD) {
        *pr = R.scanStarted ? g_p71s.pct / 100.f : 0; *tone = HT_AMBER;
        if (R.dirWait) { snprintf(h, hn, "TURN THE CAMERA A LITTLE"); snprintf(d, dn, "look slightly up, down or sideways, then hold still"); }
        else { snprintf(h, hn, "%s", R.paused ? "PAUSED" : "HOLD STILL"); snprintf(d, dn, R.paused ? "back to the game to go on" : "no mouse, no keys \xC2\xB7 memory scan %d%%%s", (int)g_p71s.pct, g_p71s.moved ? " \xC2\xB7 restarted: you moved" : ""); }
        return true;
    }
    const P71StepDef &sd = kP71[R.step]; long total = (long)sd.secs * g_p71c.scale / 100; long used = (long)(R.activeMs / 1000); *left = total > used ? total - used : 0;
    *pr = total ? std::min(1.f, (float)R.activeMs / (total * 1000.f)) : 0; *tone = (R.step == P71_PAN || R.step == P71_WALK || R.step == P71_RUN) ? HT_GREEN : HT_AMBER;
    snprintf(h, hn, "%s", R.paused ? "PAUSED" : sd.head); snprintf(d, dn, "%s", R.paused ? "back to the game to go on" : sd.sub); return true;
}
static bool p71Rows(HudLeft &l, ULONGLONG now) {
    P71Run &R = g_p71r;
    if (R.on) {   // 7-1B: one named row for each action, then the results as they come in
        static const char *nm[P71_N] = { "SCAN", "PAN", "STILL", "CROUCH", "STAND UP 1", "CRAWL", "STAND UP 2", "WALK", "RUN", "AIM", "FINAL STILL" };
        snprintf(l.tab, sizeof l.tab, "7-1A ROUTINE"); int n = 0;
        for (int i = 0; i < P71_N; i++) { HudRow &r = l.rows[n++]; r = HudRow(); snprintf(r.k, sizeof r.k, "%02d %s", i + 1, nm[i]);
            if (i < R.step) { snprintf(r.v, sizeof r.v, "DONE"); r.tone = HT_WHITE; } else if (i == R.step) { snprintf(r.v, sizeof r.v, R.paused ? "PAUSED" : "NOW"); r.tone = HT_AMBER; r.kind = HR_SEL; } else { snprintf(r.v, sizeof r.v, "--"); r.tone = HT_DIM; } }
        { HudRow &h = l.rows[n++]; h = HudRow(); h.kind = HR_HEAD; snprintf(h.k, sizeof h.k, "RESULTS"); }
        static const char *rn[6] = { "CAMERA", "CLASSES", "POSES", "CLOCK", "FRAMES", "TIME" };
        for (int i = 0; i < 6; i++) { HudRow &r = l.rows[n++]; r = HudRow(); snprintf(r.k, sizeof r.k, "%s", rn[i]); snprintf(r.v, sizeof r.v, "%s", g_p71res[i][0] ? g_p71res[i] : "--"); r.tone = g_p71res[i][0] ? g_p71tone[i] : HT_DIM; }
        l.nrows = n; return true;
    }
    if (g_p71haveRes && now - g_p71resAt < 60000) {
        snprintf(l.tab, sizeof l.tab, "RESULTS"); static const char *nm[6] = { "CAMERA", "CLASSES", "POSES", "CLOCK", "FRAMES", "TIME" }; l.nrows = 6;
        for (int i = 0; i < 6; i++) { HudRow &r = l.rows[i]; r = HudRow(); snprintf(r.k, sizeof r.k, "%s", nm[i]); snprintf(r.v, sizeof r.v, "%s", g_p71res[i][0] ? g_p71res[i] : "--"); r.tone = g_p71tone[i]; float age = (now - g_p71resAt) / 1000.f - .9f - i * .12f; r.flash = age >= 0 && age < .7f ? age : -1; }
        return true;
    }
    return false;
}

// ---- keys, and everything else that runs once per loop ----
static void p71Tick(bool front, const wchar_t *dir, DWORD tick) {
    (void)dir; ULONGLONG now = GetTickCount64(); p71ImgInit();
    static bool rw = false, cw = false; bool ca = front && (GetAsyncKeyState(VK_CONTROL) & 0x8000) && (GetAsyncKeyState(VK_MENU) & 0x8000);
    bool kr = ca && (GetAsyncKeyState('R') & 0x8000), kc = ca && (GetAsyncKeyState('C') & 0x8000);
    if (kr && !rw) { if (g_p71r.on) p71Stop("stopped by the tester", false); else p71Start(tick); }
    if (kc && !cw) p71Census(tick);
    rw = kr; cw = kc;
    P71Scan &S = g_p71s;
    if (S.state == 2 && !S.reported) { p71ReportScan(S.wantCam); if (!g_p71r.on) { hudEvent(HT_GREEN, "Class census done \xC2\xB7 %zu classes", S.census.size()); play(jo_snd_complete); } }
    if (S.state == 3 && !S.reported) { S.reported = true; logf("p7inst: the scan stopped (the player object changed or was lost)"); }
    p71AreaTick(now);
    static ULONGLONG envAt = 0; if (!envAt && g_pl.obj && !g_pl.lostAt) envAt = now; if (envAt && envAt != 1 && now - envAt > 20000) { envAt = 1; p71Env("20 s after the player object"); }
    if (g_p71r.on) p71Run(front, now, tick); else { InterlockedExchange(&g_p71m.pan, 0); }
}
