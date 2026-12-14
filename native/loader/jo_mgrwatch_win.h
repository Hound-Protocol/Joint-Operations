// SPDX-License-Identifier: GPL-3.0-only WITH LicenseRef-JO-Steamworks-MGSV-exception
// Copyright (C) 2026 Hound Protocol and contributors
// E3m, manager watch (Windows part). See jo_mgrwatch.h for what it does and its rules. It uses the processor's debug registers
// 0, 2 and 3 (register 1 stays free for the older code watch) and never writes into the game's memory.
// Off unless [bronze] manager_watch=1. It looks ten times a second, from 20 s after start, and opens one window of 25 s each time
// it sees a new Player2 manager (a new setup). Output: JointOps\manager-watch.log (and one summary line per window in the main log).
#pragma once
#include "jo_mgrwatch.h"
#include <set>

static MwTable g_mwTab;
static MwTarget g_mwTarget[MW_FIELDS];
static uint64_t g_mwBase = 0, g_mwSize = 0, g_mwT0 = 0;
typedef LONG (NTAPI *MwNtQit)(HANDLE, ULONG, PVOID, ULONG, PULONG);
static MwNtQit g_mwNtQit = nullptr;                 // looked up once at the start, so the trap handler does not have to
// Where the calling thread started (game code offset), or 0 when that is not known or not in the game image.
static uint32_t mwThreadStart() {
    if (!g_mwNtQit) return 0;
    PVOID a = nullptr; ULONG got = 0;
    if (g_mwNtQit(GetCurrentThread(), 9, &a, sizeof a, &got) != 0) return 0;      // 9 = the start address the thread was created with
    uint64_t v = (uint64_t)(uintptr_t)a;
    return (v >= g_mwBase && v < g_mwBase + g_mwSize) ? (uint32_t)(v - g_mwBase) : 0;
}
static const int MW_DREG[MW_FIELDS] = { 2, 3, 0 };    // which debug register watches which field
static int g_mwSet = 1;                               // 1 = E3m fields, 2 = E3n fields ([bronze] manager_watch=1 or 2)

static void mwLog(const char *fmt, ...) {
    char txt[3072]; va_list ap; va_start(ap, fmt); int n = vsnprintf(txt, sizeof txt, fmt, ap); va_end(ap);
    if (n < 0) return;
    if ((size_t)n >= sizeof txt) n = (int)sizeof txt - 1;
    wchar_t p[MAX_PATH]; swprintf(p, MAX_PATH, L"%ls\\manager-watch.log", g_dir);
    HANDLE h = CreateFileW(p, FILE_APPEND_DATA, FILE_SHARE_READ, nullptr, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE) return;
    DWORD w = 0; WriteFile(h, txt, (DWORD)n, &w, nullptr); WriteFile(h, "\n", 1, &w, nullptr); CloseHandle(h);
}

// Called by the shared handler (jo_watch.h) on a trap of debug register 0, 2 or 3. The thread has just run the instruction that
// wrote the field; the reported address is the next instruction, so the game code is "the code just before this offset".
static LONG mwTrap(EXCEPTION_POINTERS *ep) {
    CONTEXT *c = ep->ContextRecord; DWORD64 d6 = c->Dr6;
    uintptr_t rip = (uintptr_t)ep->ExceptionRecord->ExceptionAddress;
    c->Dr6 = 0;
    if (rip >= g_selfLo && rip < g_selfHi) return EXCEPTION_CONTINUE_EXECUTION;                  // our own read of the field
    uint32_t tMs = (uint32_t)(GetTickCount64() - g_mwT0);
    for (int k = 0; k < MW_FIELDS; k++) {
        if (!(d6 & (1ULL << MW_DREG[k]))) continue;
        uint32_t val = 0; SIZE_T got = 0;
        ReadProcessMemory(GetCurrentProcess(), (LPCVOID)(uintptr_t)g_mwTarget[k].addr, &val, (SIZE_T)g_mwTarget[k].len, &got);
        uint32_t rva = (rip >= g_mwBase && rip < g_mwBase + g_mwSize) ? (uint32_t)(rip - g_mwBase) : 0xFFFFFFFFu;   // outside the game image
        bool isNew = false; int slot = mwRecord(g_mwTab, k, rva, val, tMs, &isNew, (uint32_t)GetCurrentThreadId());
        if (isNew && slot >= 0) {                                                              // first time at this place: registers, thread start, callers on the stack
            char regs[200]; size_t o = 0; regs[0] = 0;
            const struct { const char *n; DWORD64 v; } R[] = { {"rax", c->Rax}, {"rcx", c->Rcx}, {"rdx", c->Rdx}, {"rbx", c->Rbx}, {"rsi", c->Rsi}, {"rdi", c->Rdi}, {"r8", c->R8}, {"r9", c->R9}, {"r10", c->R10}, {"r11", c->R11}, {"r12", c->R12}, {"r13", c->R13}, {"r14", c->R14}, {"r15", c->R15} };
            for (const auto &r : R) { char w[24]; mwClassify(r.v, g_mwBase, g_mwSize, w, sizeof w); int m = snprintf(regs + o, sizeof regs - o, "%s%s=%s", o ? " " : "", r.n, w); if (m < 0 || (size_t)m >= sizeof regs - o) break; o += (size_t)m; }
            mwSetInfo(g_mwTab, k, slot, mwThreadStart(), regs);
            uint64_t q[48]; SIZE_T g2 = 0;
            if (ReadProcessMemory(GetCurrentProcess(), (LPCVOID)(uintptr_t)c->Rsp, q, sizeof q, &g2) && g2 == sizeof q) {
                for (int i = 0; i < 48 && g_mwTab.h[k][slot].nHint < MW_HINTS; i++) {
                    if (q[i] < g_mwBase + 0x1000 || q[i] >= g_mwBase + g_mwSize) continue;
                    uint8_t pre[8]; SIZE_T g3 = 0;
                    if (ReadProcessMemory(GetCurrentProcess(), (LPCVOID)(uintptr_t)(q[i] - 8), pre, 8, &g3) && g3 == 8 && mwLooksLikeReturn(pre)) mwAddHint(g_mwTab, k, slot, (uint32_t)(q[i] - g_mwBase));
                }
            }
        }
    }
    return EXCEPTION_CONTINUE_EXECUTION;
}

// Sets (on) or clears (off) the three watches in every game thread but this one. One thread at a time is held; nothing is allocated or logged
// while it is held. Returns in *taken how many threads took all three.
static long g_mwRearms, g_mwLostEvents, g_mwLostRearms, g_mwFreshSum;   // per window: re-arms, threads found without the watch, re-arms that found any, new threads
static std::set<DWORD> g_mwArmed;                     // threads that have been armed in this window (to see which are new at a re-arm)
static void mwSetAll(bool on, int *threads, int *taken, int *fresh = nullptr, int *lost = nullptr) {
    *threads = *taken = 0; if (fresh) *fresh = 0; if (lost) *lost = 0;
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD, 0); if (snap == INVALID_HANDLE_VALUE) return;
    DWORD pid = GetCurrentProcessId(), me = GetCurrentThreadId();
    THREADENTRY32 te; te.dwSize = sizeof te;
    for (BOOL ok = Thread32First(snap, &te); ok; ok = Thread32Next(snap, &te)) {
        if (te.th32OwnerProcessID != pid || te.th32ThreadID == me) continue;
        HANDLE h = OpenThread(THREAD_GET_CONTEXT | THREAD_SET_CONTEXT | THREAD_SUSPEND_RESUME | THREAD_QUERY_INFORMATION, FALSE, te.th32ThreadID);
        if (!h) continue;
        (*threads)++;
        bool isNew = false, wasArmed = false;
        if (on) { isNew = g_mwArmed.insert(te.th32ThreadID).second; wasArmed = !isNew; }
        if (fresh && isNew) (*fresh)++;
        if (SuspendThread(h) != (DWORD)-1) {
            CONTEXT c; memset(&c, 0, sizeof c); c.ContextFlags = CONTEXT_DEBUG_REGISTERS;
            if (GetThreadContext(h, &c)) {
                DWORD64 *dr[4] = { &c.Dr0, &c.Dr1, &c.Dr2, &c.Dr3 };
                DWORD64 want7 = 0;
                bool intact = true;                                                  // was our watch still in this thread, as we set it?
                for (int k = 0; k < MW_FIELDS; k++) { int n = MW_DREG[k]; if (*dr[n] != g_mwTarget[k].addr || !(c.Dr7 & (1ULL << (2 * n)))) intact = false; }
                if (lost && on && wasArmed && !intact) (*lost)++;
                for (int k = 0; k < MW_FIELDS; k++) {
                    int n = MW_DREG[k];
                    const DWORD64 mask = (3ULL << (2 * n)) | (0xFULL << (16 + 4 * n));
                    c.Dr7 &= ~mask; *dr[n] = 0;
                    if (on) { *dr[n] = g_mwTarget[k].addr; c.Dr7 |= (1ULL << (2 * n)) | (((1ULL) | ((g_mwTarget[k].len == 4 ? 3ULL : 1ULL) << 2)) << (16 + 4 * n)); }   // local enable, write, length 4 or 2
                    want7 |= c.Dr7 & mask;
                }
                c.Dr6 = 0;
                if (SetThreadContext(h, &c)) {
                    CONTEXT r; memset(&r, 0, sizeof r); r.ContextFlags = CONTEXT_DEBUG_REGISTERS;
                    DWORD64 *rd[4] = { &r.Dr0, &r.Dr1, &r.Dr2, &r.Dr3 };
                    bool all = GetThreadContext(h, &r);
                    for (int k = 0; all && k < MW_FIELDS; k++) { int n = MW_DREG[k]; if (*rd[n] != (on ? g_mwTarget[k].addr : 0)) all = false; }
                    if (all) (*taken)++;
                }
            }
            ResumeThread(h);
        }
        CloseHandle(h);
    }
    CloseHandle(snap);
}

static DWORD WINAPI mgrWatchThread(LPVOID) {
    Sleep(20000);
    auto *nt = p6Nt();
    if (!nt) { mwLog("exe headers not readable: nothing watched"); return 0; }
    wwInstall();                                            // the shared handler (jo_watch.h) is put in place once
    { HMODULE nt0 = GetModuleHandleA("ntdll.dll"); if (nt0) g_mwNtQit = (MwNtQit)GetProcAddress(nt0, "NtQueryInformationThread"); }
    MgrEnv e; e.base = g_mwBase = (uint64_t)(uintptr_t)p6Base(); e.imageSize = g_mwSize = nt->OptionalHeader.SizeOfImage; e.rd = mpWinRead;
    MwState st; MgrResult last; bool haveLast = false;
    ULONGLONG endAll = GetTickCount64() + 30ull * 60 * 1000;
    mwLog("manager watch started (loader %s); read only: debug registers 0, 2 and 3 only, nothing in the game is changed", JO_VERSION);
    while (GetTickCount64() < endAll) {
        MgrResult r; mgrProbe(e, r);
        ULONGLONG now = GetTickCount64();
        bool busy = false; { long tot = 0; for (int k = 0; k < MW_FIELDS; k++) tot += g_mwTab.total[k]; busy = st.active && tot > MW_BUSY_TOTAL; }
        MwAct act = mwNext(st, r, now, busy, g_mwSet);
        if (act == MW_END) {
            InterlockedExchange(&g_mwOn, 0);
            int th, tk; mwSetAll(false, &th, &tk);
            std::string rep = mwReport(g_mwTab, st.windows, (now - st.startMs) / 1000.0, busy, g_mwSet);
            mwLog("%s", rep.c_str());
            mwLog("  re-arm summary: %ld re-arms; threads found without the watch: %ld (in %ld re-arms); new threads seen: %ld", g_mwRearms, g_mwLostEvents, g_mwLostRearms, g_mwFreshSum);
            long tot = 0; for (int k = 0; k < MW_FIELDS; k++) tot += g_mwTab.total[k];
            logf("manager watch: window %d finished, %ld write(s) seen (details in manager-watch.log)", st.windows, tot);
            st.active = false; act = mwNext(st, r, now, false, g_mwSet);
        }
        if (act == MW_ARM) {
            MwTarget t[MW_FIELDS];
            st.have = true; mwObjects(r, g_mwSet, &st.mgr, &st.info);                        // handled once, even if the targets turn out unreadable
            if (!mwTargets(e, r, g_mwSet, t)) { mwLog("new manager seen but a watched field is not reachable or not aligned: no watch for it"); }
            else {
                for (int k = 0; k < MW_FIELDS; k++) g_mwTarget[k] = t[k];
                mwClear(g_mwTab); g_mwArmed.clear(); g_mwRearms = g_mwLostEvents = g_mwLostRearms = g_mwFreshSum = 0; g_mwT0 = now; st.startMs = st.lastArmMs = now; st.windows++; st.active = true;
                InterlockedExchange(&g_mwOn, 1);
                int th, tk, fr; mwSetAll(true, &th, &tk, &fr);
                mwLog("window %d: new %s seen, watch set in %d of %d threads. At the start: mask 0x%X, flags 0x%X, wanted %u, total %u, realized %u, extra slots %u, slot states %u %u", st.windows, g_mwSet == 2 ? "block controller" : "manager", tk, th, r.m170, r.flags, (unsigned)r.rzWanted, r.total, r.realized, r.ctrlExtra, r.slotState[0], r.slotState[1]);
                logf("manager watch: window %d open, processor watch set in %d of %d threads", st.windows, tk, th);
                haveLast = false;
            }
        } else if (act == MW_REARM) {
            int th, tk, fr, ls; mwSetAll(true, &th, &tk, &fr, &ls); st.lastArmMs = now;
            g_mwRearms++; g_mwFreshSum += fr; g_mwLostEvents += ls; if (ls > 0) g_mwLostRearms++;
            if ((ls > 0 && g_mwLostRearms <= 40) || tk < th) mwLog("  +%.1f s: re-arm: %d of %d threads took the watch, %d of them had lost it since the last arm, %d new threads", (now - st.startMs) / 1000.0, tk, th, ls, fr);
        }
        if (st.active) {                                  // timeline: when do the values change, so writes can be matched to them
            if (haveLast && (r.manager == 1 || g_mwSet == 2) && (r.ctrlExtra != last.ctrlExtra || r.slotState[0] != last.slotState[0] || r.slotState[1] != last.slotState[1] || r.m170 != last.m170 || r.flags != last.flags || r.rzWanted != last.rzWanted || r.total != last.total || r.realized != last.realized || r.nRzIds != last.nRzIds))
                mwLog("  +%.1f s: mask 0x%X -> 0x%X, flags 0x%X -> 0x%X, wanted %u -> %u, total %u -> %u, realized %u -> %u, extra slots %u -> %u, slot 0 state %u -> %u, slot 1 state %u -> %u", (now - st.startMs) / 1000.0,
                      last.m170, r.m170, last.flags, r.flags, (unsigned)last.rzWanted, (unsigned)r.rzWanted, last.total, r.total, last.realized, r.realized, last.ctrlExtra, r.ctrlExtra, last.slotState[0], r.slotState[0], last.slotState[1], r.slotState[1]);
            last = r; haveLast = true;
        }
        Sleep(100);
    }
    if (st.active) { InterlockedExchange(&g_mwOn, 0); int th, tk; mwSetAll(false, &th, &tk); }
    logf("manager watch: finished");
    return 0;
}

// Called once at start-up. Starts the thread only when [bronze] manager_watch=1.
static void mgrWatchStart(const wchar_t *ini) {
    g_mwSet = GetPrivateProfileIntW(L"bronze", L"manager_watch", 0, ini) == 2 ? 2 : 1;
    if (!GetPrivateProfileIntW(L"bronze", L"manager_watch", 0, ini)) { logf("manager watch: off ([bronze] manager_watch=0); no processor watch was set for it"); return; }
    logf("manager watch: on (set %d: %s); from 20 s after start it looks ten times a second and, for each new %s, watches three of its fields (25 s, 60 s for set 2) and logs which game code writes them to manager-watch.log (read only)", g_mwSet, g_mwSet == 2 ? "the block controller's extra-slot count and slot states" : "the manager's mask, flag word and wanted count", g_mwSet == 2 ? "block controller" : "Player2 manager");
    HANDLE t = CreateThread(nullptr, 0, mgrWatchThread, nullptr, 0, nullptr);
    if (t) CloseHandle(t);
}
