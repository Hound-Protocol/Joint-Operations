// SPDX-License-Identifier: GPL-3.0-only WITH LicenseRef-JO-Steamworks-MGSV-exception
// Copyright (C) 2026 Hound Protocol and contributors
// Probe 6-2A "who writes here": once the F11 routine has found the position, the processor's own watch (debug
// register 0) is set on the position's first float in every game thread: 10 s for writes, then 10 s for reads and
// writes. Each time the game touches that float the processor stops the thread for a moment; the loader counts the
// instruction that did it (as a place in the exe) and lets the game go on. Nothing in the game's memory is changed
// and no game code is called. A busy-guard stops the watch if the game touches the field too often to stay smooth.
// Written from scratch (HP-POL-003).
#pragma once

struct WwHit { volatile uintptr_t rip; volatile LONG n; };
static const int WW_MAX = 96;
static WwHit g_wwHits[WW_MAX];
static volatile LONG g_wwUsed = 0, g_wwTotal = 0, g_wwOverflow = 0, g_wwOwn = 0;
static volatile LONG g_wwEver = 0;              // set once the watch was armed: from then on single steps are ours
static uintptr_t g_selfLo = 0, g_selfHi = 0;    // this DLL, so its own reads (the live view) are not counted

struct WwState { int phase = 0, phases = 2, secs = 10; bool codeOnly = false, quiet = false; uintptr_t addr = 0, code = 0; ULONGLONG phaseAt = 0, lastArm = 0, lastTotal = 0; int threads = 0, taken = 0; bool busy = false; };
static WwState g_ww;
static const int WW_SECS = 10;

// 6-2B: copies of the registers at the watched game code (four float lanes of xmm0-xmm3 each)
struct WcSnap { DWORD64 r[16]; float x[16]; ULONGLONG at; DWORD tid; volatile LONG ok; };
static const int WC_SNAPS = 6;
static WcSnap g_wcSnap[WC_SNAPS];
static volatile LONG g_wcSnapN = 0;
static void plFromSnaps(const WcSnap *sn, int n);   // jo_player.h (6-2C)

// E3m: the manager watch (jo_mgrwatch_win.h) shares this one handler. It only handles debug registers 0, 2 and 3 while g_mwOn is set.
static volatile LONG g_mwOn = 0;
static LONG mwTrap(EXCEPTION_POINTERS *ep);

static LONG CALLBACK wwHandler(EXCEPTION_POINTERS *ep) {
    if (ep->ExceptionRecord->ExceptionCode != EXCEPTION_SINGLE_STEP) return EXCEPTION_CONTINUE_SEARCH;
    CONTEXT *c = ep->ContextRecord;
    if (g_mwOn && (c->Dr6 & 0xD)) { LONG r = mwTrap(ep); if (r != EXCEPTION_CONTINUE_SEARCH) return r; }
    if ((c->Dr6 & 2) && g_wwEver) {
        // 6-2B code watch (debug register 1, "execute"): the thread stops before running the watched instruction. Keep a
        // few copies of its registers, then let it run that instruction (the resume flag) and go on.
        c->Dr6 = 0; c->EFlags |= 0x10000;
        InterlockedIncrement(&g_wwTotal);
        LONG k = InterlockedIncrement(&g_wcSnapN) - 1;
        if (k < WC_SNAPS) {
            WcSnap &w = g_wcSnap[k];
            const DWORD64 r[16] = { c->Rax, c->Rbx, c->Rcx, c->Rdx, c->Rsi, c->Rdi, c->Rbp, c->Rsp, c->R8, c->R9, c->R10, c->R11, c->R12, c->R13, c->R14, c->R15 };
            memcpy(w.r, r, sizeof r);
            const M128A *x = &c->Xmm0; for (int i = 0; i < 4; i++) memcpy(&w.x[i * 4], &x[i], 16);
            w.at = GetTickCount64(); w.tid = GetCurrentThreadId(); w.ok = 1;
        }
        return EXCEPTION_CONTINUE_EXECUTION;
    }
    if (!(c->Dr6 & 1) && !g_wwEver) return EXCEPTION_CONTINUE_SEARCH;
    // a data watch stops the thread after the instruction: the address is the next instruction
    uintptr_t rip = (uintptr_t)ep->ExceptionRecord->ExceptionAddress;
    c->Dr6 = 0;
    if (rip >= g_selfLo && rip < g_selfHi) { InterlockedIncrement(&g_wwOwn); return EXCEPTION_CONTINUE_EXECUTION; }
    InterlockedIncrement(&g_wwTotal);
    LONG used = g_wwUsed < WW_MAX ? g_wwUsed : WW_MAX;
    for (LONG i = 0; i < used; i++) if (g_wwHits[i].rip == rip) { InterlockedIncrement(&g_wwHits[i].n); return EXCEPTION_CONTINUE_EXECUTION; }
    LONG slot = InterlockedIncrement(&g_wwUsed) - 1;
    if (slot < WW_MAX) { g_wwHits[slot].rip = rip; InterlockedIncrement(&g_wwHits[slot].n); }
    else InterlockedIncrement(&g_wwOverflow);
    return EXCEPTION_CONTINUE_EXECUTION;
}

// Set (mode 1 writes, 2 reads and writes) or clear (mode 0) debug register 0 in every thread but this one.
// One thread at a time is held, and nothing is allocated or logged while it is held.
// 6-2B: mode 3 = execute, on debug register 1 (reg), so it never clashes with the data watch on register 0
static void wwSetAll(uintptr_t addr, int mode, int *threads, int *taken, int reg = 0) {
    *threads = *taken = 0;
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD, 0); if (snap == INVALID_HANDLE_VALUE) return;
    DWORD pid = GetCurrentProcessId(), me = GetCurrentThreadId();
    THREADENTRY32 te; te.dwSize = sizeof te;
    for (BOOL ok = Thread32First(snap, &te); ok; ok = Thread32Next(snap, &te)) {
        if (te.th32OwnerProcessID != pid || te.th32ThreadID == me) continue;
        HANDLE h = OpenThread(THREAD_GET_CONTEXT | THREAD_SET_CONTEXT | THREAD_SUSPEND_RESUME | THREAD_QUERY_INFORMATION, FALSE, te.th32ThreadID);
        if (!h) continue;
        (*threads)++;
        if (SuspendThread(h) != (DWORD)-1) {
            CONTEXT c; memset(&c, 0, sizeof c); c.ContextFlags = CONTEXT_DEBUG_REGISTERS;
            if (GetThreadContext(h, &c)) {
                const DWORD64 mask = (3ULL << (2 * reg)) | (0xFULL << (16 + 4 * reg));    // Ln/Gn, RWn and LENn
                DWORD64 &dr = reg ? c.Dr1 : c.Dr0;
                c.Dr7 &= ~mask; dr = 0;
                if (mode == 3) { dr = addr; c.Dr7 |= 1ULL << (2 * reg); }                                  // local, execute, length 1
                else if (mode) { dr = addr; c.Dr7 |= (1ULL << (2 * reg)) | (((mode == 1 ? 1ULL : 3ULL) | (3ULL << 2)) << (16 + 4 * reg)); }   // write or rw, 4 bytes
                c.Dr6 = 0;
                if (SetThreadContext(h, &c)) {
                    CONTEXT r; memset(&r, 0, sizeof r); r.ContextFlags = CONTEXT_DEBUG_REGISTERS;
                    if (GetThreadContext(h, &r) && (reg ? r.Dr1 : r.Dr0) == dr && (r.Dr7 & mask) == (c.Dr7 & mask)) (*taken)++;
                }
            }
            ResumeThread(h);
        }
        CloseHandle(h);
    }
    CloseHandle(snap);
}

static void wwReset() { memset((void *)g_wcSnap, 0, sizeof g_wcSnap); g_wcSnapN = 0; memset((void *)g_wwHits, 0, sizeof g_wwHits); g_wwUsed = g_wwTotal = g_wwOverflow = g_wwOwn = 0; g_ww.lastTotal = 0; g_ww.busy = false; }

// arm (or re-arm) the current phase in every thread: phases 1-2 watch the position on register 0, phase 3 the code on 1
static void wwArm(int *threads, int *taken) {
    if (g_ww.phase == 3) wwSetAll(g_ww.code, 3, threads, taken, 1); else wwSetAll(g_ww.addr, g_ww.phase, threads, taken, 0);
}
static void wwClearAll() { int th, tk; wwSetAll(0, 0, &th, &tk, 0); wwSetAll(0, 0, &th, &tk, 1); }
static void wwInstall() {
    if (!g_selfLo) {
        HMODULE m = nullptr; MODULEINFO mi = {};
        if (GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, (LPCWSTR)&wwHandler, &m) && GetModuleInformation(GetCurrentProcess(), m, &mi, sizeof mi)) {
            g_selfLo = (uintptr_t)mi.lpBaseOfDll; g_selfHi = g_selfLo + mi.SizeOfImage;
        }
        AddVectoredExceptionHandler(1, wwHandler);      // first in line, ahead of the crash watcher
    }
}
// 6-2B phase 3: the game code that wrote the position on SHAK's PC (test run 16). Does it run on this PC, how often,
// and do its registers point at the position this PC found?
static void wwStartCode(bool only, bool quiet = false) {
    if (!g_p6Plan.codeRva) return;
    if (only) { g_ww = WwState(); wwInstall(); InterlockedExchange(&g_wwEver, 1); g_ww.codeOnly = true; g_ww.phases = 1; }
    wwReset();
    g_ww.quiet = quiet; g_ww.secs = quiet ? 2 : WW_SECS;
    g_ww.code = (uintptr_t)p6Base() + g_p6Plan.codeRva; g_ww.phase = 3; g_ww.phaseAt = g_ww.lastArm = GetTickCount64();
    wwArm(&g_ww.threads, &g_ww.taken);
    logf("probe6: watch: the game code at +0x%x%s, processor watch set in %d of %d threads", g_p6Plan.codeRva, quiet ? " (2 s, to find the player object)" : "", g_ww.taken, g_ww.threads);
}
// 6-2C: find (or find again) the player object without a prompt: 2 s on the position code
static void wwStartQuiet() { wwStartCode(true, true); }
static void wwStart(uintptr_t addr) {
    wwInstall();
    if (addr & 3) { logf("probe6: watch: position not on a 4-byte boundary, no watch"); return; }
    g_ww = WwState(); g_ww.addr = addr; g_ww.phases = g_p6Plan.codeRva ? 3 : 2; wwReset();
    InterlockedExchange(&g_wwEver, 1);
    g_ww.phase = 1; g_ww.phaseAt = g_ww.lastArm = GetTickCount64();
    wwArm(&g_ww.threads, &g_ww.taken);
    char w[MAX_PATH + 40]; where((void *)addr, w, sizeof w);
    logf("probe6: watch: writes to %s, processor watch set in %d of %d threads", w, g_ww.taken, g_ww.threads);
}

static volatile LONG g_wwPhaseHits = 0, g_wwPhasePlaces = 0;   // the last finished phase, for the HUD (0.6.0)
static void wwReport(const char *what, ULONGLONG ms) {
    LONG used = g_wwUsed < WW_MAX ? g_wwUsed : WW_MAX;
    // merge duplicate slots (two threads can claim one place at the same moment), then sort by count
    std::vector<std::pair<LONG, uintptr_t>> v;
    for (LONG i = 0; i < used; i++) {
        bool merged = false; for (auto &p : v) if (p.second == g_wwHits[i].rip) { p.first += g_wwHits[i].n; merged = true; }
        if (!merged && g_wwHits[i].rip) v.push_back({ g_wwHits[i].n, g_wwHits[i].rip });
    }
    std::sort(v.begin(), v.end(), [](const std::pair<LONG, uintptr_t> &a, const std::pair<LONG, uintptr_t> &b) { return a.first > b.first; });
    g_wwPhaseHits = g_wwTotal; g_wwPhasePlaces = (LONG)v.size();
    logf("probe6: verdict %s: %ld hits in %.1f s from %zu places%s%s (own live view %ld)", what, g_wwTotal, ms / 1000.0, v.size(),
         g_wwOverflow ? ", more places than counted" : "", g_ww.busy ? ", stopped early: too busy" : "", g_wwOwn);
    for (size_t i = 0; i < v.size() && i < 16; i++) {
        char w[MAX_PATH + 40]; where((void *)v[i].second, w, sizeof w);
        logf("probe6: verdict %s %zu: after %s, %ld times (%.1f a second)", what, i + 1, w, v[i].first, v[i].first * 1000.0 / (ms ? ms : 1));
    }
    if (!g_wwTotal && g_ww.taken == 0) logf("probe6: verdict %s: the processor watch was not taken by any thread (this system may not allow it)", what);
    else if (!g_wwTotal) logf("probe6: verdict %s: the watch was set but nothing touched the field", what);
}

static void wcReport(ULONGLONG ms) {
    g_wwPhaseHits = g_wwTotal; g_wwPhasePlaces = g_wwTotal ? 1 : 0;
    logf("probe6: verdict code watch%s (+0x%x): %ld runs in %.1f s (%.1f a second)%s, processor watch taken by %d of %d threads",
         g_ww.quiet ? " quiet" : "", g_p6Plan.codeRva, g_wwTotal, ms / 1000.0, g_wwTotal * 1000.0 / (ms ? ms : 1), g_ww.busy ? ", stopped early: too busy" : "", g_ww.taken, g_ww.threads);
    if (!g_wwTotal) { logf("probe6: verdict code watch: %s", g_ww.taken ? "the code did not run while watched (walk around during the watch)" : "the processor watch was not taken (this system may not allow it)"); return; }
    static const char *nm[16] = { "rax", "rbx", "rcx", "rdx", "rsi", "rdi", "rbp", "rsp", "r8", "r9", "r10", "r11", "r12", "r13", "r14", "r15" };
    uintptr_t pos = g_pvLiveN ? g_pvLive[0][0] : 0, base = (uintptr_t)p6Base();
    int nearPos = 0, sameVal = 0;
    LONG n = g_wcSnapN < WC_SNAPS ? g_wcSnapN : WC_SNAPS;
    for (LONG i = 0; i < n && !g_ww.quiet; i++) {
        WcSnap &w = g_wcSnap[i]; if (!w.ok) continue;
        std::string regs, links;
        for (int k = 0; k < 16; k++) {
            char b[64]; uintptr_t v = (uintptr_t)w.r[k];
            if (v >= base && v < base + 0x10000000) snprintf(b, sizeof b, " %s=+0x%llx", nm[k], (unsigned long long)(v - base));
            else snprintf(b, sizeof b, " %s=%llx", nm[k], (unsigned long long)v);
            regs += b;
            if (pos && pos >= v && pos - v < 0x400) { snprintf(b, sizeof b, " %s+0x%llx", nm[k], (unsigned long long)(pos - v)); links += b; nearPos++; }
        }
        char x[200]; snprintf(x, sizeof x, " xmm0 (%.3f %.3f %.3f %.3f) xmm1 (%.3f %.3f %.3f %.3f)", w.x[0], w.x[1], w.x[2], w.x[3], w.x[4], w.x[5], w.x[6], w.x[7]);
        logf("probe6: verdict code watch hit %ld (thread %lu):%s%s", i + 1, w.tid, regs.c_str(), x);
        if (pos) {
            float p[3]; bool rd = pvLiveReadRaw(0, p);
            for (int l = 0; l < 16 && rd; l++) for (int k = 0; k < 3; k++) if (w.x[l] != 0 && fabsf(w.x[l] - p[k]) < 0.5f) sameVal++;
            logf("probe6: verdict code watch hit %ld: the found position is %s", i + 1, links.empty() ? "not near any register (this code may write another object)" : (std::string("at") + links).c_str());
        }
    }
    if (pos && !g_ww.quiet) logf("probe6: verdict code watch: %s", nearPos ? "this code works on the position this PC found" : "this code does not point at the position this PC found");
    plFromSnaps((const WcSnap *)g_wcSnap, (int)n);   // 6-2C: the player object, from the registers
}

// F6 (0.6.1): stop the watch at once and take the processor's watch off every thread
static void wwStop() {
    if (!g_ww.phase) return;
    wwClearAll();
    g_ww.phase = 0; g_ww.busy = false; logf("probe6: watch: stopped (reset)");
}
// Every 100 ms from the worker. Returns true while the watch runs.
static bool wwTick() {
    if (!g_ww.phase) return false;
    ULONGLONG now = GetTickCount64(), ms = now - g_ww.phaseAt;
    LONG tot = g_wwTotal;
    if (tot - (LONG)g_ww.lastTotal > 3000 || tot > 60000) g_ww.busy = true;   // 30,000 a second, or too many in all
    g_ww.lastTotal = tot;
    if (!g_ww.busy && now - g_ww.lastArm >= 2000) { int th, tk; wwArm(&th, &tk); g_ww.lastArm = now; if (tk > g_ww.taken) g_ww.taken = tk; if (th > g_ww.threads) g_ww.threads = th; }
    if (!g_ww.busy && ms < (ULONGLONG)g_ww.secs * 1000) return true;
    wwClearAll();
    if (g_ww.phase == 3) wcReport(ms); else wwReport(g_ww.phase == 1 ? "writer" : "reader", ms);
    if (g_ww.phase == 1) {
        wwReset(); g_ww.phase = 2; g_ww.phaseAt = g_ww.lastArm = now;
        wwArm(&g_ww.threads, &g_ww.taken);
        logf("probe6: watch: reads and writes, processor watch set in %d of %d threads", g_ww.taken, g_ww.threads);
        return true;
    }
    if (g_ww.phase == 2 && g_p6Plan.codeRva && !g_ww.busy) { wwStartCode(false); return true; }
    g_ww.phase = 0; logf("probe6: watch: done");
    return false;
}

static bool wwView(char *head, size_t hn, char *detail, size_t dn, float *progress) {
    if (!g_ww.phase || g_ww.quiet) return false;
    long left = g_ww.secs - (long)((GetTickCount64() - g_ww.phaseAt) / 1000); if (left < 0) left = 0;
    snprintf(head, hn, "KEEP WALKING AROUND");
    int idx = g_ww.codeOnly ? 1 : g_ww.phase;
    snprintf(detail, dn, "%ld s \xC2\xB7 watch %d/%d \xC2\xB7 %s", left, idx, g_ww.phases, g_ww.phase == 1 ? "who writes the position" : g_ww.phase == 2 ? "who reads it" : "the game's position code");
    *progress = ((idx - 1) * WW_SECS * 1000.f + (GetTickCount64() - g_ww.phaseAt)) / (g_ww.phases * WW_SECS * 1000.f);
    return true;
}
