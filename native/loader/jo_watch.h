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

struct WwState { int phase = 0; uintptr_t addr = 0; ULONGLONG phaseAt = 0, lastArm = 0, lastTotal = 0; int threads = 0, taken = 0; bool busy = false; };
static WwState g_ww;
static const int WW_SECS = 10;

static LONG CALLBACK wwHandler(EXCEPTION_POINTERS *ep) {
    if (ep->ExceptionRecord->ExceptionCode != EXCEPTION_SINGLE_STEP) return EXCEPTION_CONTINUE_SEARCH;
    CONTEXT *c = ep->ContextRecord;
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
static void wwSetAll(uintptr_t addr, int mode, int *threads, int *taken) {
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
                const DWORD64 mask = 3ULL | (0xFULL << 16);    // L0/G0, RW0 and LEN0
                c.Dr7 &= ~mask; c.Dr0 = 0;
                if (mode) { c.Dr0 = addr; c.Dr7 |= 1ULL | ((mode == 1 ? 1ULL : 3ULL) << 16) | (3ULL << 18); }   // local, write or rw, 4 bytes
                c.Dr6 = 0;
                if (SetThreadContext(h, &c)) {
                    CONTEXT r; memset(&r, 0, sizeof r); r.ContextFlags = CONTEXT_DEBUG_REGISTERS;
                    if (GetThreadContext(h, &r) && r.Dr0 == c.Dr0 && (r.Dr7 & mask) == (c.Dr7 & mask)) (*taken)++;
                }
            }
            ResumeThread(h);
        }
        CloseHandle(h);
    }
    CloseHandle(snap);
}

static void wwReset() { memset((void *)g_wwHits, 0, sizeof g_wwHits); g_wwUsed = g_wwTotal = g_wwOverflow = g_wwOwn = 0; g_ww.lastTotal = 0; g_ww.busy = false; }

static void wwStart(uintptr_t addr) {
    if (!g_selfLo) {
        HMODULE m = nullptr; MODULEINFO mi = {};
        if (GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, (LPCWSTR)&wwHandler, &m) && GetModuleInformation(GetCurrentProcess(), m, &mi, sizeof mi)) {
            g_selfLo = (uintptr_t)mi.lpBaseOfDll; g_selfHi = g_selfLo + mi.SizeOfImage;
        }
        AddVectoredExceptionHandler(1, wwHandler);      // first in line, ahead of the crash watcher
    }
    if (addr & 3) { logf("probe6: watch: position not on a 4-byte boundary, no watch"); return; }
    g_ww = WwState(); g_ww.addr = addr; wwReset();
    InterlockedExchange(&g_wwEver, 1);
    g_ww.phase = 1; g_ww.phaseAt = g_ww.lastArm = GetTickCount64();
    wwSetAll(addr, 1, &g_ww.threads, &g_ww.taken);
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

// F6 (0.6.1): stop the watch at once and take the processor's watch off every thread
static void wwStop() {
    if (!g_ww.phase) return;
    int th, tk; wwSetAll(0, 0, &th, &tk);
    g_ww.phase = 0; g_ww.busy = false; logf("probe6: watch: stopped (reset)");
}
// Every 100 ms from the worker. Returns true while the watch runs.
static bool wwTick() {
    if (!g_ww.phase) return false;
    ULONGLONG now = GetTickCount64(), ms = now - g_ww.phaseAt;
    LONG tot = g_wwTotal;
    if (tot - (LONG)g_ww.lastTotal > 3000 || tot > 60000) g_ww.busy = true;   // 30,000 a second, or too many in all
    g_ww.lastTotal = tot;
    if (!g_ww.busy && now - g_ww.lastArm >= 2000) { int th, tk; wwSetAll(g_ww.addr, g_ww.phase, &th, &tk); g_ww.lastArm = now; if (tk > g_ww.taken) g_ww.taken = tk; if (th > g_ww.threads) g_ww.threads = th; }
    if (!g_ww.busy && ms < (ULONGLONG)WW_SECS * 1000) return true;
    int th, tk; wwSetAll(0, 0, &th, &tk);
    wwReport(g_ww.phase == 1 ? "writer" : "reader", ms);
    if (g_ww.phase == 1) {
        wwReset(); g_ww.phase = 2; g_ww.phaseAt = g_ww.lastArm = now;
        wwSetAll(g_ww.addr, 2, &g_ww.threads, &g_ww.taken);
        logf("probe6: watch: reads and writes, processor watch set in %d of %d threads", g_ww.taken, g_ww.threads);
        return true;
    }
    g_ww.phase = 0; logf("probe6: watch: done");
    return false;
}

static bool wwView(char *head, size_t hn, char *detail, size_t dn, float *progress) {
    if (!g_ww.phase) return false;
    long left = WW_SECS - (long)((GetTickCount64() - g_ww.phaseAt) / 1000); if (left < 0) left = 0;
    snprintf(head, hn, "KEEP WALKING AROUND");
    snprintf(detail, dn, "%ld s \xC2\xB7 watch %d/2 \xC2\xB7 %s", left, g_ww.phase, g_ww.phase == 1 ? "who writes the position" : "who reads it");
    *progress = ((g_ww.phase - 1) * WW_SECS * 1000.f + (GetTickCount64() - g_ww.phaseAt)) / (2 * WW_SECS * 1000.f);
    return true;
}
