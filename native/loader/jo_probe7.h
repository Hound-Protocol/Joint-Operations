// SPDX-License-Identifier: GPL-3.0-only WITH LicenseRef-JO-Steamworks-MGSV-exception
// Copyright (C) 2026 Hound Protocol and contributors
// Probe 7: read-only observation for the player track. Nothing here writes into the game or calls its code.
//  - address check: do the addresses we know for build 1.0.15.4 (from our own Ghidra notes in research/exe-analysis.md and the
//    public address lists, facts only) start where a function starts? Logs the first bytes; for pointers in the exe's data, the
//    value and the first words of what they point to. Run when the player object is found and again after loads.
//  - Ctrl+Alt+K: "diff mark". First press stores the exe's data sections; change one thing in the game (place a marker, crouch, open a
//    menu, change area); second press compares and writes the numbers that changed and stayed changed to jointops-diff.log.
//  - a scan for a view-matrix-like block (three unit vectors at right angles) in the exe's data sections, the player object and its children,
//    and whether one of its rows or columns equals the camera's direction (+0x50): the true render camera if it exists.
//  - screen facts (window, monitor, borderless or not), the loaded modules, object pointer changes with their time, and the cost of our
//    own per-frame work. Every scan runs once, from the worker's loop, with VirtualQuery before every read.
// Written from scratch (HP-POL-003): the addresses are facts, no code from other projects.
#pragma once
#include <vector>

static ULONGLONG g_p7T0 = GetTickCount64();
static ULONGLONG p7Secs() { return (GetTickCount64() - g_p7T0) / 1000; }

// ---- address check ----
struct P7Addr { const char *name; uint64_t va; bool data; };
static const P7Addr kP7Addr[] = {
    // code: the Lua session library and its registration (our Ghidra notes), and functions named in public address lists for 1.0.15.4
    { "Lua session library registration", 0x140a1b2e0, false }, { "SessionEnableAccept", 0x140a1b5b0, false }, { "IsSessionConnect", 0x140a1b280, false },
    { "IsHost", 0x140a1b1e0, false }, { "GetSessionMemberCount", 0x140a1b0a0, false }, { "CloseSession", 0x140a1a710, false },
    { "GetLocalPlayerIndex/PlayerInfo", 0x140554b80, false },
    { "lua_pcall", 0x141a116c0, false }, { "luaL_loadstring", 0x141a17b30, false }, { "luaL_loadbuffer", 0x141a178e0, false }, { "lua_getfield", 0x140bf2a80, false },
    { "GetCurrentLocationId", 0x1409111d0, false }, { "GetCurrentMissionId", 0x140911210, false }, { "IsDeviceOpend (iDroid)", 0x14094a1a0, false },
    { "GetPauseMenuType", 0x14085fdc0, false }, { "Player2UtilityImpl IsLoading", 0x1409d6590, false }, { "Session GetMainSession", 0x140313780, false },
    { "LuaAutoPtr constructor", 0x14006a590, false },
    // data: pointers kept in the exe (value, then what they point to)
    { "player2System", 0x142a82c28, true }, { "s_pSession", 0x142b9dfb0, true }, { "s_idleSession", 0x142b9e000, true },
    { "ServerManager instance", 0x142befc00, true }, { "NetworkInfo instance", 0x142bef840, true }, { "local player index global", 0x142b49330, true },
    { "camera global 1", 0x142ba1670, true }, { "camera global 2", 0x142ba17a8, true }, { "camera global 3", 0x142ba17e0, true }, { "camera global 4", 0x142ba1918, true },
};
static void p7AddrCheck(const char *why) {
    uintptr_t base = (uintptr_t)p6Base(); int ok = 0, bad = 0;
    logf("p7: address check (%s): %zu addresses, exe loaded at %llx", why, sizeof kP7Addr / sizeof kP7Addr[0], (unsigned long long)base);
    for (const P7Addr &a : kP7Addr) {
        uintptr_t at = base + (uintptr_t)(a.va - 0x140000000ull); uint8_t b[16] = {};
        if (!plRead(at, b, a.data ? 8 : 16)) { logf("p7: addr %s +0x%llx: not readable", a.name, (unsigned long long)(a.va - 0x140000000ull)); bad++; continue; }
        if (!a.data) {
            // a function start often has a push, a sub rsp, or a mov of an argument; 0xCC (int3) or zeros mean it is padding, not a start
            bool pad = b[0] == 0xCC || b[0] == 0x00; pad ? bad++ : ok++;
            logf("p7: addr %s +0x%llx: %02x %02x %02x %02x %02x %02x %02x %02x %02x %02x %02x %02x %02x %02x %02x %02x%s", a.name, (unsigned long long)(a.va - 0x140000000ull), b[0], b[1], b[2], b[3], b[4], b[5], b[6], b[7], b[8], b[9], b[10], b[11], b[12], b[13], b[14], b[15], pad ? "  (padding: not a function start)" : "");
        } else {
            uintptr_t v; memcpy(&v, b, 8); char tail[300] = ""; uintptr_t w[8];
            if (v > 0x10000 && v < 0x7fffffffffffull && !(v & 7) && plRead(v, w, sizeof w)) {
                int m = 0; for (int k = 0; k < 8 && m < (int)sizeof tail - 24; k++) { int n = snprintf(tail + m, sizeof tail - m, " %llx", (unsigned long long)w[k]); if (n > 0) m += n; }
                logf("p7: addr %s +0x%llx = %llx -> first words:%s", a.name, (unsigned long long)(a.va - 0x140000000ull), (unsigned long long)v, tail);
            } else logf("p7: addr %s +0x%llx = %llx (%s)", a.name, (unsigned long long)(a.va - 0x140000000ull), (unsigned long long)v, v ? "not a readable pointer: a number or a float pair" : "empty");
        }
    }
    logf("p7: address check done: %d look like function starts or readable pointers, %d do not", ok, bad);
}

// ---- view-matrix-like blocks ----
// three rows of a 4-wide matrix (stride 4 floats) that are unit vectors at right angles
static bool p7Ortho(const float *m, float *dotFwd, const float fwd[3]) {
    for (int r = 0; r < 3; r++) for (int k = 0; k < 3; k++) if (!std::isfinite(m[r * 4 + k]) || fabsf(m[r * 4 + k]) > 1.001f) return false;
    float ln[3]; for (int r = 0; r < 3; r++) { const float *v = m + r * 4; ln[r] = sqrtf(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]); if (ln[r] < .97f || ln[r] > 1.03f) return false; }
    for (int a = 0; a < 3; a++) for (int b = a + 1; b < 3; b++) { const float *u = m + a * 4, *v = m + b * 4; if (fabsf(u[0] * v[0] + u[1] * v[1] + u[2] * v[2]) > .03f) return false; }
    // not the identity (every object starts as one)
    if (m[0] > .999f && m[5] > .999f && m[10] > .999f) return false;
    float best = 0;
    for (int r = 0; r < 3; r++) { const float *v = m + r * 4; float d = fabsf(v[0] * fwd[0] + v[1] * fwd[1] + v[2] * fwd[2]); if (d > best) best = d; }
    for (int c = 0; c < 3; c++) { float d = fabsf(m[c] * fwd[0] + m[4 + c] * fwd[1] + m[8 + c] * fwd[2]); if (d > best) best = d; }   // as columns
    *dotFwd = best; return true;
}
static int p7ScanBuf(const float *f, size_t nf, uintptr_t addr, const char *what, const float fwd[3], int *aligned, int budget) {
    int found = 0;
    for (size_t i = 0; i + 11 < nf; i++) {
        float d; if (!p7Ortho(f + i, &d, fwd)) continue;
        found++;
        if (d > .98f && *aligned < budget) { (*aligned)++; const float *m = f + i;
            logf("p7: matrix: %s +0x%llx (%s): rows (%.3f %.3f %.3f | %.3f %.3f %.3f | %.3f %.3f %.3f), last column %.2f %.2f %.2f, one of them equals the camera direction (%.3f)", what, (unsigned long long)(addr + i * 4), (i & 3) ? "4-byte aligned" : "16-byte aligned",
                 m[0], m[1], m[2], m[4], m[5], m[6], m[8], m[9], m[10], m[3], m[7], m[11], d); }
    }
    return found;
}
static void p7MatrixScan(const char *why) {
    if (!g_pl.obj || g_pl.lostAt) { logf("p7: matrix scan (%s): no player object yet", why); return; }
    float fwd[3]; if (!plRead(g_pl.obj + 0x50, fwd, 12)) return;
    float fl = sqrtf(fwd[0] * fwd[0] + fwd[1] * fwd[1] + fwd[2] * fwd[2]); if (!(fl > .9f && fl < 1.1f)) { logf("p7: matrix scan (%s): the camera direction is not a unit vector now", why); return; }
    for (int k = 0; k < 3; k++) fwd[k] /= fl;
    ULONGLONG t0 = GetTickCount64(); int aligned = 0, total = 0; uintptr_t base = (uintptr_t)p6Base(); auto *nt = p6Nt(); if (!nt) return;
    IMAGE_SECTION_HEADER *sec = IMAGE_FIRST_SECTION(nt);
    for (unsigned i = 0; i < nt->FileHeader.NumberOfSections; i++) {
        char nm[9]; p6SecName(sec[i], nm); if (strncmp(nm, ".data", 5) || !(sec[i].Characteristics & IMAGE_SCN_MEM_WRITE)) continue;
        uintptr_t a = base + sec[i].VirtualAddress, end = a + (sec[i].Misc.VirtualSize ? sec[i].Misc.VirtualSize : sec[i].SizeOfRawData);
        while (a < end) {
            MEMORY_BASIC_INFORMATION mi; if (!VirtualQuery((void *)a, &mi, sizeof mi)) break;
            uintptr_t rEnd = (uintptr_t)mi.BaseAddress + mi.RegionSize; if (rEnd > end) rEnd = end;
            if (mi.State == MEM_COMMIT && p6Readable(mi.Protect) && rEnd > a) total += p7ScanBuf((const float *)a, (rEnd - a) / 4, a - base, nm, fwd, &aligned, 16);
            a = rEnd;
        }
    }
    float ob[SC_WORDS]; if (plRead(g_pl.obj, ob, sizeof ob)) total += p7ScanBuf(ob, SC_WORDS, g_pl.obj, "player object", fwd, &aligned, 24);
    for (int k = 0; k < g_chN; k++) { float cb[CH_W]; if (plRead(g_chPtr[k], cb, sizeof cb)) total += p7ScanBuf(cb, CH_W, g_chPtr[k], "child object", fwd, &aligned, 32); }
    logf("p7: matrix scan (%s): %d blocks of three unit vectors at right angles, %d of them hold the camera direction (%llu ms)", why, total, aligned, (unsigned long long)(GetTickCount64() - t0));
}

// ---- Ctrl+Alt+K: diff mark of the exe's data sections ----
struct P7Diff { std::vector<uint8_t> a, b; std::vector<uint32_t> rva; std::vector<uint32_t> len; ULONGLONG pendingAt = 0; int marks = 0; };
static P7Diff g_p7d;
static bool p7DiffRead(std::vector<uint8_t> &out) {
    out.clear(); g_p7d.rva.clear(); g_p7d.len.clear(); auto *nt = p6Nt(); if (!nt) return false; uintptr_t base = (uintptr_t)p6Base(); IMAGE_SECTION_HEADER *sec = IMAGE_FIRST_SECTION(nt);
    for (unsigned i = 0; i < nt->FileHeader.NumberOfSections; i++) {
        char nm[9]; p6SecName(sec[i], nm); if (strncmp(nm, ".data", 5) || !(sec[i].Characteristics & IMAGE_SCN_MEM_WRITE)) continue;
        uintptr_t a = base + sec[i].VirtualAddress, end = a + (sec[i].Misc.VirtualSize ? sec[i].Misc.VirtualSize : sec[i].SizeOfRawData);
        while (a < end && out.size() < (24u << 20)) {
            MEMORY_BASIC_INFORMATION mi; if (!VirtualQuery((void *)a, &mi, sizeof mi)) break;
            uintptr_t rEnd = (uintptr_t)mi.BaseAddress + mi.RegionSize; if (rEnd > end) rEnd = end;
            if (mi.State == MEM_COMMIT && p6Readable(mi.Protect) && rEnd > a) { size_t n = (rEnd - a) & ~(size_t)3; g_p7d.rva.push_back((uint32_t)(a - base)); g_p7d.len.push_back((uint32_t)n); size_t o = out.size(); out.resize(o + n); memcpy(&out[o], (void *)a, n); }
            a = rEnd;
        }
    }
    return !out.empty();
}
static void p7DiffKey(const wchar_t *dir) {
    ULONGLONG now = GetTickCount64(); (void)dir;
    if (g_p7d.a.empty()) { if (!p7DiffRead(g_p7d.a)) { logf("p7: diff: could not read the exe's data sections"); return; } g_p7d.marks = 1;
        logf("p7: diff mark 1 stored (%zu KB). Change ONE thing in the game, wait 2 seconds, press Ctrl+Alt+K again", g_p7d.a.size() / 1024); p7MatrixScan("diff mark 1"); return; }
    if (!p7DiffRead(g_p7d.b)) return;
    g_p7d.pendingAt = now + 400; g_p7d.marks++;   // the third look, 0.4 s later, tells the numbers that keep changing (noise) from the ones that stayed
}
static void p7DiffFinish(const wchar_t *dir) {
    std::vector<uint8_t> c; if (!p7DiffRead(c)) return;
    if (c.size() != g_p7d.a.size() || c.size() != g_p7d.b.size()) { logf("p7: diff: the readable memory changed shape between looks; stored the new state as mark 1 again"); g_p7d.a = c; g_p7d.b.clear(); return; }
    wchar_t path[MAX_PATH]; swprintf(path, MAX_PATH, L"%ls\\jointops-diff.log", dir); FILE *f = _wfopen(path, L"ab"); if (!f) return;
    SYSTEMTIME t; GetLocalTime(&t); int shown = 0, noisy = 0, same = 0; size_t o = 0; const uint32_t *A = (const uint32_t *)g_p7d.a.data(), *B = (const uint32_t *)g_p7d.b.data(), *C = (const uint32_t *)c.data();
    fprintf(f, "# diff %02u:%02u:%02u.%03u focal %.1f: +RVA old -> new (as floats), only numbers that changed between the marks and kept the new value 0.4 s later\n", t.wHour, t.wMinute, t.wSecond, t.wMilliseconds, g_mk.focal);
    for (size_t seg = 0; seg < g_p7d.rva.size(); seg++) {   // use the segment table of the third look (same as the second when the memory has the same shape)
        size_t words = g_p7d.len[seg] / 4;
        for (size_t w = 0; w < words; w++, o += 4) { size_t k = o / 4; if (A[k] == B[k]) { same++; continue; } if (B[k] != C[k]) { noisy++; continue; }
            if (shown < 400) { float fa, fb; memcpy(&fa, &A[k], 4); memcpy(&fb, &B[k], 4); fprintf(f, "+%x %x -> %x (%g -> %g)\n", g_p7d.rva[seg] + (uint32_t)(w * 4), A[k], B[k], std::isfinite(fa) ? fa : 0.f, std::isfinite(fb) ? fb : 0.f); }
            shown++; }
    }
    fprintf(f, "# %d stable changes (%d shown), %d that kept changing (noise), %d unchanged\n", shown, shown < 400 ? shown : 400, noisy, same); fclose(f);
    logf("p7: diff mark %d: %d numbers changed and stayed changed (first 400 in jointops-diff.log), %d kept changing (noise)", g_p7d.marks, shown, noisy);
    p7MatrixScan("diff mark");
    g_p7d.a = c; g_p7d.b.clear();   // the new state is mark 1 for the next press
}

// ---- screen facts, modules, object timeline, overhead ----
static void p7Screen(HWND g, bool force) {
    static RECT lastC = {}, lastW = {}; static LONG lastStyle = 0; static ULONGLONG at = 0; ULONGLONG now = GetTickCount64();
    if (!force && now - at < 5000) return;
    at = now;
    if (!g) return;
    RECT c, w; if (!GetClientRect(g, &c) || !GetWindowRect(g, &w)) return;
    LONG st = GetWindowLongW(g, GWL_STYLE);
    if (!force && !memcmp(&c, &lastC, sizeof c) && !memcmp(&w, &lastW, sizeof w) && st == lastStyle) return;
    lastC = c; lastW = w; lastStyle = st;
    HMONITOR mon = MonitorFromWindow(g, MONITOR_DEFAULTTONEAREST); MONITORINFO mi = {}; mi.cbSize = sizeof mi; bool mok = mon && GetMonitorInfoW(mon, &mi);
    int mw = mok ? mi.rcMonitor.right - mi.rcMonitor.left : 0, mh = mok ? mi.rcMonitor.bottom - mi.rcMonitor.top : 0, ww = w.right - w.left, wh = w.bottom - w.top;
    bool frame = (st & WS_CAPTION) != 0, full = mok && ww >= mw && wh >= mh;
    logf("p7: screen: picture %ldx%ld (aspect %.3f), window %dx%d at %ld,%ld, monitor %dx%d, %s", c.right, c.bottom, c.bottom ? (float)c.right / c.bottom : 0.f, ww, wh, w.left, w.top, mw, mh, full ? (frame ? "fills the monitor, with a frame" : "fills the monitor, no frame (fullscreen or borderless)") : (frame ? "a normal window" : "a window without a frame"));
}
static void p7Modules(const char *why) {
    HMODULE m[512]; DWORD need = 0; if (!EnumProcessModules(GetCurrentProcess(), m, sizeof m, &need)) return;
    int n = (int)(need / sizeof(HMODULE)); if (n > 512) n = 512; char line[900]; int len = 0, shown = 0;
    len = snprintf(line, sizeof line, "p7: modules (%s): %d loaded; outside the Windows folder:", why, n);
    wchar_t sysdir[MAX_PATH]; UINT sl = GetSystemDirectoryW(sysdir, MAX_PATH), wl = 0; wchar_t windir[MAX_PATH]; wl = GetWindowsDirectoryW(windir, MAX_PATH); (void)sl;
    for (int i = 0; i < n; i++) {
        wchar_t p[MAX_PATH]; if (!GetModuleFileNameW(m[i], p, MAX_PATH)) continue;
        if (wl && !_wcsnicmp(p, windir, wl)) continue;
        const wchar_t *b = wcsrchr(p, L'\\'); b = b ? b + 1 : p; char nb[80]; snprintf(nb, sizeof nb, "%ls", b);
        if (len > (int)sizeof line - 100) { logf("%s", line); len = snprintf(line, sizeof line, "p7: modules (more):"); }
        int k = snprintf(line + len, sizeof line - len, " %s", nb); if (k > 0) len += k; shown++;
    }
    logf("%s (%d)", line, shown);
}
struct P7Over { ULONGLONG logAt = 0; double sumUs = 0, maxUs = 0; long n = 0; };
static P7Over g_p7o;
static void p7OverheadNote(double us) {
    g_p7o.sumUs += us; g_p7o.n++; if (us > g_p7o.maxUs) g_p7o.maxUs = us; ULONGLONG now = GetTickCount64();
    if (now - g_p7o.logAt > 60000) { if (g_p7o.logAt && g_p7o.n) logf("p7: our own work per loop of the worker (60 s): average %.0f microseconds, longest %.0f, %ld loops", g_p7o.sumUs / g_p7o.n, g_p7o.maxUs, g_p7o.n); g_p7o.logAt = now; g_p7o.sumUs = g_p7o.maxUs = 0; g_p7o.n = 0; }
}

static HWND gameWindow();
static void p7Tick(bool front, const wchar_t *dir) {
    static uintptr_t lastObj = 0; static int lastChildren = -1, addrRuns = 0; static ULONGLONG objAt = 0, startLog = 0; ULONGLONG now = GetTickCount64();
    static HWND g = nullptr; static ULONGLONG winAt = 0; if (now - winAt > 5000) { winAt = now; g = gameWindow(); }   // the game window, looked up every 5 s
    if (!startLog) { startLog = now; logf("p7: probe 7 observation on (loader %s); exe build check follows when the player object is found", JO_VERSION); }
    p7Screen(g, false);
    static bool mods1 = false, mods2 = false; if (!mods1 && p7Secs() > 20) { mods1 = true; p7Modules("20 s after start"); }
    if (g_pl.obj && !g_pl.lostAt && g_pl.obj != lastObj) {
        logf("p7: player object %llx (was %llx), t+%llu s, %d children traced", (unsigned long long)g_pl.obj, (unsigned long long)lastObj, (unsigned long long)p7Secs(), g_chN); lastObj = g_pl.obj; objAt = now; lastChildren = g_chN; if (!mods2) { mods2 = true; p7Modules("player object found"); } }
    if (g_pl.obj && g_chN != lastChildren && lastChildren >= 0) { logf("p7: the player object now points to %d traced heap objects (was %d), t+%llu s", g_chN, lastChildren, (unsigned long long)p7Secs()); lastChildren = g_chN; }
    if (objAt && now - objAt > 5000 && addrRuns < 4) { addrRuns++; objAt = 0; p7AddrCheck(addrRuns == 1 ? "player object found" : "after a load"); p7Screen(g, true); }
    static ULONGLONG matAt = 0; static uintptr_t matObj = 0; if (g_pl.obj && !g_pl.lostAt && g_pl.obj != matObj && lastObj == g_pl.obj && now - matAt > 20000 && objAt == 0 && addrRuns >= 1) { matObj = g_pl.obj; matAt = now; p7MatrixScan("after the address check"); }
    // the focal lengths the marker has seen, once a minute (21 play, 22 aim, 36 iDroid in 6-2J; what are binoculars, hiding, CQC?)
    static ULONGLONG fhAt = 0; if (now - fhAt > 60000) { if (fhAt && g_mk.fn) { char l[400]; int m = snprintf(l, sizeof l, "p7: focal lengths seen so far (value x looks):");
            for (int i = 0; i < g_mk.fn && m < (int)sizeof l - 30; i++) { int k = snprintf(l + m, sizeof l - m, " %.1f x%u", g_mk.fvals[i] / 10.f, g_mk.fcnt[i]); if (k > 0) m += k; }
            logf("marker: %s", l + 4); }   // starts with "marker" so it also reaches jointops-joint.log
        fhAt = now; }
    // Ctrl+Alt+K
    static bool mw = false; bool km = front && (GetAsyncKeyState(VK_CONTROL) & 0x8000) && (GetAsyncKeyState(VK_MENU) & 0x8000) && (GetAsyncKeyState('K') & 0x8000);
    if (km && !mw) p7DiffKey(dir);
    mw = km;
    if (g_p7d.pendingAt && now >= g_p7d.pendingAt) { g_p7d.pendingAt = 0; p7DiffFinish(dir); }
}
