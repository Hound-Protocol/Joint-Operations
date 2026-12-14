// SPDX-License-Identifier: GPL-3.0-only WITH LicenseRef-JO-Steamworks-MGSV-exception
// Copyright (C) 2026 Hound Protocol and contributors
// Joint Operations loader, first stage (contracts C04/C05, research R2/R3).
// A dinput8.dll proxy: Windows loads it from the game folder at process start.
// It forwards every DirectInput call to the real system dinput8.dll and, on its
// own thread, writes JointOps\jointops.log with what Phase 1 needs to know:
//   - the game executable's path, size, file version and SHA-256
//   - whether that matches the pinned build (JointOps\jointops.ini, [game] sha256=)
//   - when steam_api64.dll appears and which Steam exports it offers (R13)
// Written from scratch (HP-POL-003): Windows API only, no game files, no other mods' code.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <bcrypt.h>
#include <dbghelp.h>
#include <psapi.h>
#include <tlhelp32.h>
#include <winsock2.h>
#include <ws2tcpip.h>
#include <iphlpapi.h>
#include <vector>
#include <algorithm>
// Steam networking declarations from Valve's open-source GameNetworkingSockets (BSD-3, third_party/gns),
// which mirror Steam's own interfaces. Declarations only: no Steamworks files, no Steam DLL shipped.
// The link test itself is shared with the Workbench's connection test (jo_link.h).
#include "jo_link.h"
#include "jo_hud.h"
#include <mmsystem.h>
#include <string>
#include <cstdio>
#include <cstdarg>
#include <cwchar>
#include <cmath>
#include <new>

#define JO_VERSION "0.20.0"
#define JO_PROBE "7-1A"   // the probe this loader serves; probe-plan.ini [plan] probe= can say otherwise

static HMODULE g_self = nullptr, g_real = nullptr;
static wchar_t g_dir[MAX_PATH];     // JointOps folder next to the executable
static CRITICAL_SECTION g_logLock;
static FILE *g_log = nullptr;
static FILE *g_logJ = nullptr;                      // 6-2J: jointops-joint.log, appended across sessions: only the link, marker, compass and state lines
static long long g_logJBytes = 0;

static volatile LONG g_logCapped = 0;
static volatile int g_hudHideMode = 0;           // 7-1A: 0 = an empty panel goes transparent (default), 1 = its window is hidden ([hud] hide_mode=hide)
static volatile ULONGLONG g_hudHideAt = 0; static volatile LONG g_hudHideCount = 0;   // when a panel last went empty, and how many times one really changed from shown to empty (7-1B: not calls)
static volatile ULONGLONG g_comboAt = 0; static volatile int g_comboFn = 0;   // 7-1B: when Ctrl+Alt+F<n> was last held with the game in front (Linux switches virtual terminals on it)
static volatile int g_gameFront = 1;            // 6-2J: 1 while the game window is the one in front (set by the activity monitor)
static long long g_logBytes = 0;
static const long long LOG_CAP = 50LL << 20;   // 50 MB: a normal hour is about 60 KB
static void logf(const char *fmt, ...) {
    if (!g_log || g_logCapped) return;
    EnterCriticalSection(&g_logLock);
    if (g_logBytes > LOG_CAP) { fprintf(g_log, "log: 50 MB reached, nothing more is written this session\n"); fflush(g_log); g_logCapped = 1; LeaveCriticalSection(&g_logLock); return; }
    g_logBytes += 160;                              // about one line; exact size does not matter for a cap
    SYSTEMTIME t; GetLocalTime(&t);
    fprintf(g_log, "%04u-%02u-%02u %02u:%02u:%02u.%03u  ", t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute, t.wSecond, t.wMilliseconds);
    char lb[1024]; va_list a; va_start(a, fmt); vsnprintf(lb, sizeof lb, fmt, a); va_end(a);
    fprintf(g_log, "%s\n", lb); fflush(g_log);
    if (g_logJ && g_logJBytes < (1500LL << 10) && (!strncmp(lb, "link:", 5) || !strncmp(lb, "marker", 6) || !strncmp(lb, "compass:", 8) || !strncmp(lb, "state:", 6) || !strncmp(lb, "focus:", 6))) {
        g_logJBytes += (long long)strlen(lb) + 24;
        fprintf(g_logJ, "%04u-%02u-%02u %02u:%02u:%02u.%03u  %s\n", t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute, t.wSecond, t.wMilliseconds, lb); fflush(g_logJ);
    }
    LeaveCriticalSection(&g_logLock);
}

// ---- the real dinput8.dll, loaded on first use from the system folder ----
static FARPROC real(const char *name) {
    if (!g_real) {
        wchar_t p[MAX_PATH]; UINT n = GetSystemDirectoryW(p, MAX_PATH);
        if (!n || n > MAX_PATH - 16) return nullptr;
        wcscat(p, L"\\dinput8.dll");
        g_real = LoadLibraryW(p);
        if (!g_real) { logf("ERROR could not load the system dinput8.dll (error %lu)", GetLastError()); return nullptr; }
    }
    return GetProcAddress(g_real, name);
}
extern "C" {
HRESULT WINAPI JO_DirectInput8Create(HINSTANCE h, DWORD v, REFIID r, LPVOID *o, void * u) {
    typedef HRESULT (WINAPI *F)(HINSTANCE, DWORD, REFIID, LPVOID *, void *);
    static bool once = false; if (!once) { once = true; logf("game called DirectInput8Create: forwarding to the system dinput8.dll"); }
    F f = (F)real("DirectInput8Create"); return f ? f(h, v, r, o, u) : E_FAIL;
}
HRESULT WINAPI JO_DllCanUnloadNow() { typedef HRESULT (WINAPI *F)(); F f = (F)real("DllCanUnloadNow"); return f ? f() : S_FALSE; }
HRESULT WINAPI JO_DllGetClassObject(REFCLSID c, REFIID r, LPVOID *o) { typedef HRESULT (WINAPI *F)(REFCLSID, REFIID, LPVOID *); F f = (F)real("DllGetClassObject"); return f ? f(c, r, o) : E_FAIL; }
HRESULT WINAPI JO_DllRegisterServer() { typedef HRESULT (WINAPI *F)(); F f = (F)real("DllRegisterServer"); return f ? f() : E_FAIL; }
HRESULT WINAPI JO_DllUnregisterServer() { typedef HRESULT (WINAPI *F)(); F f = (F)real("DllUnregisterServer"); return f ? f() : E_FAIL; }
LPCVOID WINAPI JO_GetdfDIJoystick() { typedef LPCVOID (WINAPI *F)(); F f = (F)real("GetdfDIJoystick"); return f ? f() : nullptr; }
}

// ---- facts about the game executable ----
static bool sha256File(const wchar_t *path, char out[65], unsigned long long *size) {
    HANDLE h = CreateFileW(path, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING, FILE_FLAG_SEQUENTIAL_SCAN, nullptr);
    if (h == INVALID_HANDLE_VALUE) return false;
    BCRYPT_ALG_HANDLE alg = nullptr; BCRYPT_HASH_HANDLE hh = nullptr; bool ok = false;
    static unsigned char buf[1 << 20]; unsigned char dg[32]; DWORD got = 0; *size = 0;
    if (BCryptOpenAlgorithmProvider(&alg, BCRYPT_SHA256_ALGORITHM, nullptr, 0) == 0 && BCryptCreateHash(alg, &hh, nullptr, 0, nullptr, 0, 0) == 0) {
        ok = true;
        while (ReadFile(h, buf, sizeof buf, &got, nullptr) && got) { *size += got; if (BCryptHashData(hh, buf, got, 0) != 0) { ok = false; break; } }
        if (ok && BCryptFinishHash(hh, dg, sizeof dg, 0) == 0) for (int i = 0; i < 32; i++) sprintf(out + 2 * i, "%02x", dg[i]); else ok = false;
    }
    if (hh) BCryptDestroyHash(hh);
    if (alg) BCryptCloseAlgorithmProvider(alg, 0);
    CloseHandle(h);
    return ok;
}
static void fileVersion(const wchar_t *path, char *out, size_t n) {
    snprintf(out, n, "none");
    DWORD z = 0, len = GetFileVersionInfoSizeW(path, &z); if (!len) return;
    void *b = HeapAlloc(GetProcessHeap(), 0, len); if (!b) return;
    VS_FIXEDFILEINFO *fi = nullptr; UINT fl = 0;
    if (GetFileVersionInfoW(path, 0, len, b) && VerQueryValueW(b, L"\\", (void **)&fi, &fl) && fi)
        snprintf(out, n, "%u.%u.%u.%u", HIWORD(fi->dwFileVersionMS), LOWORD(fi->dwFileVersionMS), HIWORD(fi->dwFileVersionLS), LOWORD(fi->dwFileVersionLS));
    HeapFree(GetProcessHeap(), 0, b);
}

// ---- crash and debug watch (stage 2): observe, never change ----
// A vectored exception handler sees every exception in the process before the game's own handlers.
// 1. OutputDebugString: Windows raises DBG_PRINTEXCEPTION when no debugger is attached, so the game's own
//    debug messages arrive here. They go to jointops-debug.log (capped), unchanged.
// 2. Faults (access violation, illegal instruction, stack overflow, divide by zero): the first five are written
//    to the log with the module and offset, registers and a stack walk, and the first one also as a minidump
//    (JointOps\crash-<time>.dmp) that a debugger can open. The handler then lets the game carry on as it would.
static FILE *g_dbg = nullptr;
static volatile LONG g_dbgLines = 0, g_faults = 0;
static const LONG DBG_MAX = 20000;
static void where(void *addr, char *out, size_t n) {
    HMODULE m = nullptr; wchar_t name[MAX_PATH] = L"?";
    if (GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, (LPCWSTR)addr, &m) && m) {
        GetModuleFileNameW(m, name, MAX_PATH);
        const wchar_t *b = wcsrchr(name, L'\\'); b = b ? b + 1 : name;
        snprintf(out, n, "%ls+0x%llx", b, (unsigned long long)((char *)addr - (char *)m));
    } else snprintf(out, n, "0x%p (no module)", addr);
}
// Dumps are written by a standby thread of ours, never by the thread that crashed: that is the reliable way (the
// crashed thread may hold locks or have no stack left), and it also covers stack overflows. Only the newest 5 dumps
// are kept.
static HANDLE g_dumpReq = nullptr, g_dumpDone = nullptr;
static EXCEPTION_POINTERS *g_dumpEp = nullptr; static DWORD g_dumpTid = 0; static const wchar_t *g_dumpKind = L"fault";
static void writeDumpNow() {
    SYSTEMTIME s; GetLocalTime(&s);
    wchar_t p[MAX_PATH]; swprintf(p, MAX_PATH, L"%ls\\%ls-%04u%02u%02u-%02u%02u%02u.dmp", g_dir, g_dumpKind, s.wYear, s.wMonth, s.wDay, s.wHour, s.wMinute, s.wSecond);
    HANDLE f = CreateFileW(p, GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (f == INVALID_HANDLE_VALUE) { logf("crash: could not create the dump file (error %lu)", GetLastError()); return; }
    MINIDUMP_EXCEPTION_INFORMATION mi; mi.ThreadId = g_dumpTid; mi.ExceptionPointers = g_dumpEp; mi.ClientPointers = FALSE;
    BOOL ok = MiniDumpWriteDump(GetCurrentProcess(), GetCurrentProcessId(), f, (MINIDUMP_TYPE)(MiniDumpWithThreadInfo | MiniDumpWithIndirectlyReferencedMemory | MiniDumpScanMemory), &mi, nullptr, nullptr);
    CloseHandle(f);
    logf("crash: minidump %s: %ls", ok ? "written" : "FAILED", p);
}
static DWORD WINAPI dumpThread(LPVOID) {
    for (;;) { WaitForSingleObject(g_dumpReq, INFINITE); writeDumpNow(); SetEvent(g_dumpDone); }
}
static void writeDump(EXCEPTION_POINTERS *ep, const wchar_t *kind) {
    static volatile LONG busy = 0;
    if (!g_dumpReq || InterlockedExchange(&busy, 1)) return;
    g_dumpEp = ep; g_dumpTid = GetCurrentThreadId(); g_dumpKind = kind;
    ResetEvent(g_dumpDone); SetEvent(g_dumpReq);
    WaitForSingleObject(g_dumpDone, 30000);                 // the crashed thread waits here while the dump is taken
    InterlockedExchange(&busy, 0);
}
static void pruneDumps(int keep) {
    struct D { FILETIME t; wchar_t n[MAX_PATH]; }; std::vector<D> d;
    wchar_t q[MAX_PATH]; swprintf(q, MAX_PATH, L"%ls\\*.dmp", g_dir);
    WIN32_FIND_DATAW fd; HANDLE h = FindFirstFileW(q, &fd);
    if (h == INVALID_HANDLE_VALUE) return;
    do { D x; x.t = fd.ftLastWriteTime; swprintf(x.n, MAX_PATH, L"%ls\\%ls", g_dir, fd.cFileName); d.push_back(x); } while (FindNextFileW(h, &fd));
    FindClose(h);
    if ((int)d.size() <= keep) return;
    std::sort(d.begin(), d.end(), [](const D &a, const D &b) { return CompareFileTime(&a.t, &b.t) > 0; });
    for (size_t i = keep; i < d.size(); i++) DeleteFileW(d[i].n);
    logf("crash: deleted %zu old crash dumps (the newest %d are kept)", d.size() - keep, keep);
}
// Stack walk from Windows' own unwind tables: no symbol loading, so nothing slow runs while the game is in trouble
static void stackWalk(CONTEXT *ctx) {
    CONTEXT c = *ctx;
    for (int i = 0; i < 32 && c.Rip; i++) {
        char w[MAX_PATH + 40]; where((void *)c.Rip, w, sizeof w);
        logf("crash:   #%02d %s", i, w);
        DWORD64 base = 0; PRUNTIME_FUNCTION fn = RtlLookupFunctionEntry(c.Rip, &base, nullptr);
        if (fn) { PVOID hd = nullptr; DWORD64 est = 0; RtlVirtualUnwind(UNW_FLAG_NHANDLER, base, c.Rip, fn, &c, &hd, &est, nullptr); }
        else {                                              // a leaf function: the return address is on top of the stack
            DWORD64 ret = 0; SIZE_T got = 0;
            if (!ReadProcessMemory(GetCurrentProcess(), (LPCVOID)c.Rsp, &ret, sizeof ret, &got) || got != sizeof ret) break;
            c.Rip = ret; c.Rsp += 8;
        }
    }
}
static LONG CALLBACK watch(EXCEPTION_POINTERS *ep) {
    DWORD code = ep->ExceptionRecord->ExceptionCode;
    if (code == 0x406D1388 && ep->ExceptionRecord->NumberParameters >= 3 && ep->ExceptionRecord->ExceptionInformation[0] == 0x1000) {
        // The Visual C++ thread-naming convention: a program names a thread by raising this exception for a
        // debugger. Read the name safely (ReadProcessMemory fails instead of faulting on a bad pointer).
        static volatile LONG named = 0;
        if (InterlockedIncrement(&named) <= 400) {
            char nm[64] = {0}; SIZE_T got = 0;
            ReadProcessMemory(GetCurrentProcess(), (LPCVOID)ep->ExceptionRecord->ExceptionInformation[1], nm, sizeof nm - 1, &got);
            nm[got < sizeof nm ? got : sizeof nm - 1] = 0;
            for (char *c = nm; *c; c++) if ((unsigned char)*c < 32) *c = '?';
            DWORD tid = (DWORD)ep->ExceptionRecord->ExceptionInformation[2];
            logf("thread name (naming exception): '%s' for thread %lu", nm, tid == 0xFFFFFFFF ? GetCurrentThreadId() : tid);
        }
        return EXCEPTION_CONTINUE_SEARCH;
    }
    if (code == 0x40010006 || code == 0x4001000A) {           // DBG_PRINTEXCEPTION_C / _WIDE_C: OutputDebugString
        if (!g_dbg || InterlockedIncrement(&g_dbgLines) > DBG_MAX) return EXCEPTION_CONTINUE_SEARCH;
        ULONG_PTR len = ep->ExceptionRecord->ExceptionInformation[0], ptr = ep->ExceptionRecord->ExceptionInformation[1];
        if (ptr && len && len < 4096) {
            EnterCriticalSection(&g_logLock);
            static long long dbgBytes = 0; dbgBytes += (long long)len * (code == 0x40010006 ? 1 : 2);
            if (dbgBytes > (20LL << 20)) { LeaveCriticalSection(&g_logLock); return EXCEPTION_CONTINUE_SEARCH; }   // 20 MB cap
            if (code == 0x40010006) fprintf(g_dbg, "%.*s", (int)len, (const char *)ptr);
            else fprintf(g_dbg, "%ls", (const wchar_t *)ptr);
            fflush(g_dbg); LeaveCriticalSection(&g_logLock);
        }
        return EXCEPTION_CONTINUE_SEARCH;
    }
    bool fatal = code == EXCEPTION_ACCESS_VIOLATION || code == EXCEPTION_ILLEGAL_INSTRUCTION || code == EXCEPTION_STACK_OVERFLOW ||
                 code == EXCEPTION_INT_DIVIDE_BY_ZERO || code == EXCEPTION_PRIV_INSTRUCTION || code == EXCEPTION_IN_PAGE_ERROR;
    if (!fatal) return EXCEPTION_CONTINUE_SEARCH;
    LONG n = InterlockedIncrement(&g_faults);
    if (n > 5) return EXCEPTION_CONTINUE_SEARCH;
    if (code == EXCEPTION_STACK_OVERFLOW) {                     // almost no stack left: only hand over to the dump thread
        if (n == 1) writeDump(ep, L"stackoverflow");
        return EXCEPTION_CONTINUE_SEARCH;
    }
    char w[MAX_PATH + 40]; where(ep->ExceptionRecord->ExceptionAddress, w, sizeof w);
    CONTEXT *c = ep->ContextRecord;
    logf("crash: fault %ld: code 0x%08lx at %s, thread %lu (first chance: the game may still handle it)", n, code, w, GetCurrentThreadId());
    if (code == EXCEPTION_ACCESS_VIOLATION && ep->ExceptionRecord->NumberParameters >= 2)
        logf("crash:   %s address 0x%llx", ep->ExceptionRecord->ExceptionInformation[0] == 0 ? "reading" : ep->ExceptionRecord->ExceptionInformation[0] == 1 ? "writing" : "executing", (unsigned long long)ep->ExceptionRecord->ExceptionInformation[1]);
    logf("crash:   rax=%llx rbx=%llx rcx=%llx rdx=%llx rsi=%llx rdi=%llx", c->Rax, c->Rbx, c->Rcx, c->Rdx, c->Rsi, c->Rdi);
    logf("crash:   r8=%llx r9=%llx rsp=%llx rbp=%llx rip=%llx", c->R8, c->R9, c->Rsp, c->Rbp, c->Rip);
    stackWalk(c);
    if (n == 1) writeDump(ep, L"fault");                   // first chance: the game may still handle it
    return EXCEPTION_CONTINUE_SEARCH;                            // the game handles it (or crashes) exactly as before
}
// Called only when nothing in the game handled the exception: the game is about to close. Chains to any
// filter the game installed before ours, so its own crash handling still runs.
static LPTOP_LEVEL_EXCEPTION_FILTER g_prevFilter = nullptr;
static LONG WINAPI unhandled(EXCEPTION_POINTERS *ep) {
    char w[MAX_PATH + 40]; where(ep->ExceptionRecord->ExceptionAddress, w, sizeof w);
    logf("crash: UNHANDLED exception 0x%08lx at %s, thread %lu: the game is closing because of it", ep->ExceptionRecord->ExceptionCode, w, GetCurrentThreadId());
    if (ep->ExceptionRecord->ExceptionCode != EXCEPTION_STACK_OVERFLOW) stackWalk(ep->ContextRecord);
    writeDump(ep, L"crash");
    return g_prevFilter ? g_prevFilter(ep) : EXCEPTION_CONTINUE_SEARCH;
}

static void logModules() {
    HMODULE mods[512]; DWORD need = 0;
    if (!EnumProcessModules(GetCurrentProcess(), mods, sizeof mods, &need)) return;
    for (DWORD i = 0; i < need / sizeof(HMODULE) && i < 512; i++) {
        MODULEINFO mi; wchar_t nm[MAX_PATH];
        if (GetModuleInformation(GetCurrentProcess(), mods[i], &mi, sizeof mi) && GetModuleFileNameW(mods[i], nm, MAX_PATH))
            logf("module: %p %8lu KB %ls", mi.lpBaseOfDll, (unsigned long)(mi.SizeOfImage / 1024), nm);
    }
}

// ---- mapping (Probe 4): passive observation of how the game is built and how it behaves over time ----
// Reads only: the exe's own headers in memory, the thread and module lists Windows keeps, memory counters, the
// keyboard state for the tester's marker, and Steam interface lookups. No hooks, nothing in the game is changed.

// The exe's layout: sections, TLS callbacks and every imported function (Windows and Steam API names, not game code)
static void logPeMap() {
    BYTE *base = (BYTE *)GetModuleHandleW(nullptr);
    IMAGE_DOS_HEADER *dos = (IMAGE_DOS_HEADER *)base;
    if (dos->e_magic != IMAGE_DOS_SIGNATURE) { logf("map: no DOS header"); return; }
    IMAGE_NT_HEADERS64 *nt = (IMAGE_NT_HEADERS64 *)(base + dos->e_lfanew);
    if (nt->Signature != IMAGE_NT_SIGNATURE) { logf("map: no PE header"); return; }
    DWORD size = nt->OptionalHeader.SizeOfImage;
    logf("map: image base %p, entry +0x%lx, %lu KB, linked 0x%08lx, %u sections", base, nt->OptionalHeader.AddressOfEntryPoint,
         size / 1024, nt->FileHeader.TimeDateStamp, nt->FileHeader.NumberOfSections);
    IMAGE_SECTION_HEADER *s = IMAGE_FIRST_SECTION(nt);
    for (unsigned i = 0; i < nt->FileHeader.NumberOfSections; i++) {
        char nm[9] = {0}; memcpy(nm, s[i].Name, 8); DWORD c = s[i].Characteristics;
        logf("map: section %-8s +0x%08lx %8lu KB %c%c%c", nm, s[i].VirtualAddress, s[i].Misc.VirtualSize / 1024,
             c & IMAGE_SCN_MEM_READ ? 'r' : '-', c & IMAGE_SCN_MEM_WRITE ? 'w' : '-', c & IMAGE_SCN_MEM_EXECUTE ? 'x' : '-');
    }
    auto &tls = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_TLS];
    logf("map: TLS callbacks: %s", tls.Size ? "present" : "none");
    auto &im = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];
    if (!im.VirtualAddress || im.VirtualAddress >= size) { logf("map: no import table"); return; }
    unsigned dlls = 0, funcs = 0;
    for (IMAGE_IMPORT_DESCRIPTOR *d = (IMAGE_IMPORT_DESCRIPTOR *)(base + im.VirtualAddress); d->Name && d->Name < size && dlls < 256; d++, dlls++) {
        DWORD thunkRva = d->OriginalFirstThunk ? d->OriginalFirstThunk : d->FirstThunk;
        if (!thunkRva || thunkRva >= size) continue;
        char line[900]; int n = 0, count = 0; line[0] = 0;
        for (IMAGE_THUNK_DATA64 *th = (IMAGE_THUNK_DATA64 *)(base + thunkRva); th->u1.AddressOfData && count < 4096; th++, count++) {
            char item[96];
            if (IMAGE_SNAP_BY_ORDINAL64(th->u1.Ordinal)) snprintf(item, sizeof item, "#%llu", (unsigned long long)IMAGE_ORDINAL64(th->u1.Ordinal));
            else if (th->u1.AddressOfData < size) snprintf(item, sizeof item, "%s", ((IMAGE_IMPORT_BY_NAME *)(base + th->u1.AddressOfData))->Name);
            else snprintf(item, sizeof item, "?");
            int len = (int)strlen(item);
            if (n + len + 2 >= (int)sizeof line) { logf("map: import %s: %s", (char *)(base + d->Name), line); n = 0; line[0] = 0; }
            n += snprintf(line + n, sizeof line - n, "%s%s", n ? " " : "", item);
        }
        if (n) logf("map: import %s: %s", (char *)(base + d->Name), line);
        logf("map: import %s total %d", (char *)(base + d->Name), count);
        funcs += count;
    }
    logf("map: %u imported DLLs, %u functions", dlls, funcs);
}

// Threads: new ones grouped by where they start (module+offset), ended ones counted
typedef LONG (NTAPI *NtQIT)(HANDLE, int, PVOID, ULONG, PULONG);
static std::vector<DWORD> g_threads;
static void threadCensus(const char *why) {
    static NtQIT q = (NtQIT)GetProcAddress(GetModuleHandleW(L"ntdll.dll"), "NtQueryInformationThread");
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD, 0);
    if (snap == INVALID_HANDLE_VALUE) return;
    DWORD pid = GetCurrentProcessId();
    std::vector<DWORD> now; std::vector<std::pair<ULONG_PTR, int>> born;
    THREADENTRY32 te; te.dwSize = sizeof te;
    for (BOOL ok = Thread32First(snap, &te); ok; ok = Thread32Next(snap, &te)) {
        if (te.th32OwnerProcessID != pid) continue;
        now.push_back(te.th32ThreadID);
        bool known = false; for (DWORD id : g_threads) if (id == te.th32ThreadID) { known = true; break; }
        if (known) continue;
        ULONG_PTR start = 0;
        HANDLE h = OpenThread(THREAD_QUERY_INFORMATION, FALSE, te.th32ThreadID);
        if (h) { if (q) q(h, 9 /* ThreadQuerySetWin32StartAddress */, &start, sizeof start, nullptr); CloseHandle(h); }
        bool grouped = false;
        for (auto &b : born) if (b.first == start) { b.second++; grouped = true; break; }
        if (!grouped) born.push_back({start, 1});
    }
    CloseHandle(snap);
    int ended = 0;
    for (DWORD id : g_threads) { bool alive = false; for (DWORD n : now) if (n == id) { alive = true; break; } if (!alive) ended++; }
    int added = 0; for (auto &b : born) added += b.second;
    if (added || ended) {
        char line[1400]; int n = snprintf(line, sizeof line, "threads (%s): %zu running, +%d, -%d:", why, now.size(), added, ended);
        for (auto &b : born) {
            char w[MAX_PATH + 40]; if (b.first) where((void *)b.first, w, sizeof w); else snprintf(w, sizeof w, "unknown start");
            if (n < (int)sizeof line - 80) n += snprintf(line + n, sizeof line - n, " %s x%d,", w, b.second);
        }
        if (n && line[n - 1] == ',') line[n - 1] = 0;
        logf("%s", line);
    }
    g_threads = now;
}

// Thread names set with SetThreadDescription (Windows 10+). Each named thread is logged once, with its start.
static std::vector<DWORD> g_named;
static void nameSweep(const char *why) {
    typedef HRESULT (WINAPI *GTD)(HANDLE, PWSTR *);
    static GTD gtd = (GTD)GetProcAddress(GetModuleHandleW(L"kernel32.dll"), "GetThreadDescription");
    static NtQIT q = (NtQIT)GetProcAddress(GetModuleHandleW(L"ntdll.dll"), "NtQueryInformationThread");
    if (!gtd) return;
    for (DWORD id : g_threads) {
        bool done = false; for (DWORD n : g_named) if (n == id) { done = true; break; }
        if (done) continue;
        HANDLE h = OpenThread(THREAD_QUERY_LIMITED_INFORMATION | THREAD_QUERY_INFORMATION, FALSE, id);
        if (!h) continue;
        PWSTR d = nullptr;
        if (SUCCEEDED(gtd(h, &d)) && d && d[0]) {
            ULONG_PTR start = 0; if (q) q(h, 9, &start, sizeof start, nullptr);
            char w[MAX_PATH + 40]; if (start) where((void *)start, w, sizeof w); else snprintf(w, sizeof w, "unknown start");
            logf("thread name (%s): '%.60ls' thread %lu, starts at %s", why, d, id, w);
            g_named.push_back(id);
        }
        if (d) LocalFree(d);
        CloseHandle(h);
    }
}

// Network shape from Windows' own connection tables, for this process only. Remote addresses are reduced to a
// category (loopback, private, link-local, public): no player's IP address is ever written down.
static const char *cat4(DWORD be) {
    DWORD a = ntohl(be);
    if ((a >> 24) == 127) return "loopback";
    if ((a >> 24) == 10 || (a >> 20) == 0xAC1 || (a >> 16) == 0xC0A8) return "private";
    if ((a >> 16) == 0xA9FE) return "link-local";
    if ((a >> 22) == (0x64400000u >> 22)) return "carrier-nat";
    return "public";
}
static const char *cat6(const UCHAR *b) {
    static const UCHAR lo[16] = {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1};
    if (!memcmp(b, lo, 16)) return "loopback";
    if (b[0] == 0xfe && (b[1] & 0xc0) == 0x80) return "link-local";
    if ((b[0] & 0xfe) == 0xfc) return "private";
    return "public";
}
static const char *tcpState(DWORD s) {
    switch (s) { case MIB_TCP_STATE_LISTEN: return "listen"; case MIB_TCP_STATE_ESTAB: return "out"; case MIB_TCP_STATE_SYN_SENT: return "connecting";
                 case MIB_TCP_STATE_CLOSE_WAIT: case MIB_TCP_STATE_FIN_WAIT1: case MIB_TCP_STATE_FIN_WAIT2: case MIB_TCP_STATE_TIME_WAIT: case MIB_TCP_STATE_LAST_ACK: return "closing";
                 default: return "other"; }
}
static std::string g_net;
static void netShape(const char *why) {
    DWORD pid = GetCurrentProcessId();
    std::vector<std::string> items;
    auto add = [&](const std::string &s) { for (auto &x : items) if (x == s) return; items.push_back(s); };
    char buf[96];
    for (ULONG af : {AF_INET, AF_INET6}) {
        DWORD size = 0;
        GetExtendedTcpTable(nullptr, &size, FALSE, af, TCP_TABLE_OWNER_PID_ALL, 0);
        std::vector<BYTE> mem(size + 1024); size = (DWORD)mem.size();
        if (GetExtendedTcpTable(mem.data(), &size, FALSE, af, TCP_TABLE_OWNER_PID_ALL, 0) == NO_ERROR) {
            if (af == AF_INET) {
                auto *tb = (MIB_TCPTABLE_OWNER_PID *)mem.data();
                for (DWORD i = 0; i < tb->dwNumEntries; i++) { auto &r = tb->table[i]; if (r.dwOwningPid != pid) continue;
                    const char *st = tcpState(r.dwState);
                    if (r.dwState == MIB_TCP_STATE_LISTEN) snprintf(buf, sizeof buf, "tcp listen :%u", ntohs((u_short)r.dwLocalPort));
                    else snprintf(buf, sizeof buf, "tcp %s %s:%u", st, cat4(r.dwRemoteAddr), ntohs((u_short)r.dwRemotePort));
                    add(buf); }
            } else {
                auto *tb = (MIB_TCP6TABLE_OWNER_PID *)mem.data();
                for (DWORD i = 0; i < tb->dwNumEntries; i++) { auto &r = tb->table[i]; if (r.dwOwningPid != pid) continue;
                    if (r.dwState == MIB_TCP_STATE_LISTEN) snprintf(buf, sizeof buf, "tcp6 listen :%u", ntohs((u_short)r.dwLocalPort));
                    else snprintf(buf, sizeof buf, "tcp6 %s %s:%u", tcpState(r.dwState), cat6(r.ucRemoteAddr), ntohs((u_short)r.dwRemotePort));
                    add(buf); }
            }
        }
        size = 0;
        GetExtendedUdpTable(nullptr, &size, FALSE, af, UDP_TABLE_OWNER_PID, 0);
        std::vector<BYTE> um(size + 1024); size = (DWORD)um.size();
        if (GetExtendedUdpTable(um.data(), &size, FALSE, af, UDP_TABLE_OWNER_PID, 0) == NO_ERROR) {
            if (af == AF_INET) { auto *tb = (MIB_UDPTABLE_OWNER_PID *)um.data();
                for (DWORD i = 0; i < tb->dwNumEntries; i++) if (tb->table[i].dwOwningPid == pid) { snprintf(buf, sizeof buf, "udp :%u", ntohs((u_short)tb->table[i].dwLocalPort)); add(buf); } }
            else { auto *tb = (MIB_UDP6TABLE_OWNER_PID *)um.data();
                for (DWORD i = 0; i < tb->dwNumEntries; i++) if (tb->table[i].dwOwningPid == pid) { snprintf(buf, sizeof buf, "udp6 :%u", ntohs((u_short)tb->table[i].dwLocalPort)); add(buf); } }
        }
    }
    // collapse repeats: "tcp out public:443 x3"
    std::vector<std::pair<std::string, int>> grouped;
    std::string s;
    for (auto &x : items) { bool f = false; for (auto &g : grouped) if (g.first == x) { g.second++; f = true; } if (!f) grouped.push_back({x, 1}); }
    for (auto &g : grouped) { if (!s.empty()) s += ", "; s += g.first; }
    if (s.empty()) s = "no sockets";
    if (s != g_net) { logf("net (%s): %s", why, s.c_str()); g_net = s; }
}

// Modules loaded or unloaded since the last look (for example audio, network or overlay DLLs at a mission start)
static std::vector<HMODULE> g_mods;
static void moduleDiff(const char *why) {
    HMODULE mods[1024]; DWORD need = 0;
    if (!EnumProcessModules(GetCurrentProcess(), mods, sizeof mods, &need)) return;
    std::vector<HMODULE> now(mods, mods + (need / sizeof(HMODULE) < 1024 ? need / sizeof(HMODULE) : 1024));
    if (!g_mods.empty()) {
        for (HMODULE m : now) {
            bool known = false; for (HMODULE o : g_mods) if (o == m) { known = true; break; }
            if (!known) { wchar_t nm[MAX_PATH] = L"?"; GetModuleFileNameW(m, nm, MAX_PATH); logf("modules (%s): + %ls", why, nm); }
        }
        for (HMODULE o : g_mods) {
            bool still = false; for (HMODULE m : now) if (m == o) { still = true; break; }
            if (!still) logf("modules (%s): - module at %p unloaded", why, (void *)o);
        }
    }
    g_mods = now;
}

static void memoryLine(const char *why) {
    PROCESS_MEMORY_COUNTERS_EX pm; pm.cb = sizeof pm; DWORD handles = 0;
    GetProcessMemoryInfo(GetCurrentProcess(), (PROCESS_MEMORY_COUNTERS *)&pm, sizeof pm);
    GetProcessHandleCount(GetCurrentProcess(), &handles);
    logf("memory (%s): working set %llu MB, private %llu MB, peak %llu MB, %lu handles, %zu threads", why,
         (unsigned long long)pm.WorkingSetSize >> 20, (unsigned long long)pm.PrivateUsage >> 20, (unsigned long long)pm.PeakWorkingSetSize >> 20, handles, g_threads.size());
}

#include "jo_rhythm.h"
#include "jo_probe6.h"
#include "jo_prove.h"
#include "jo_watch.h"

// ---- automatic markers (Probe 5): loads, memory steps and focus, from Windows' own counters ----
// Probe 5-0A saw no LOAD at all: the game maps its files into memory, so loads show as page faults and memory growth
// more than as file reads. 0.0.9 also counts page faults, uses lower thresholds, and logs the peaks of busy 10 s
// windows so the thresholds can be tuned from real runs.
static int g_loads = 0;
static void autoMarkers(DWORD tick) {
    static ULONGLONG lastRead = 0; static SIZE_T lastWs = 0, ws5 = 0; static DWORD lastPf = 0; static bool loading = false;
    static int hot = 0, cold = 0; static DWORD loadStart = 0; static ULONGLONG loadBytes = 0; static int focus = -1;
    static double pkRead = 0, pkGrow = 0, pkPf = 0;
    IO_COUNTERS io; PROCESS_MEMORY_COUNTERS pm; pm.cb = sizeof pm;
    if (!GetProcessIoCounters(GetCurrentProcess(), &io) || !GetProcessMemoryInfo(GetCurrentProcess(), &pm, sizeof pm)) return;
    ULONGLONG rd = lastRead ? io.ReadTransferCount - lastRead : 0; lastRead = io.ReadTransferCount;
    long long dws = lastWs ? (long long)pm.WorkingSetSize - (long long)lastWs : 0; lastWs = pm.WorkingSetSize;
    double pf = lastPf ? (double)(pm.PageFaultCount - lastPf) : 0; lastPf = pm.PageFaultCount;
    double mbRead = rd / 1048576.0, mbGrow = dws / 1048576.0;   // per second (called once a second)
    pkRead = mbRead > pkRead ? mbRead : pkRead; pkGrow = mbGrow > pkGrow ? mbGrow : pkGrow; pkPf = pf > pkPf ? pf : pkPf;
    bool busy = mbRead >= 20 || mbGrow >= 25 || pf >= 20000;      // a loading screen reads, faults in pages or fills memory
    hot = busy ? hot + 1 : 0; cold = (mbRead < 5 && mbGrow < 8 && pf < 5000) ? cold + 1 : 0;
    if (!loading && hot >= 2) { loading = true; loadStart = tick; loadBytes = 0; logf("LOAD %d start (auto)", ++g_loads); }
    if (loading) {
        loadBytes += rd;
        if (cold >= 3) { loading = false; InterlockedIncrement(&g_loadEnds);
            logf("LOAD %d end (auto): %.0f s, %llu MB read, working set %llu MB", g_loads, (tick - loadStart) / 10.0, loadBytes >> 20, (unsigned long long)pm.WorkingSetSize >> 20); }
    }
    if (tick % 100 == 0) {                                  // every 10 s: the busiest second, when anything was busy
        if (pkRead >= 5 || pkGrow >= 10 || pkPf >= 5000) logf("activity (10 s): peak read %.0f MB/s, memory growth %+.0f MB/s, page faults %.0f/s", pkRead, pkGrow, pkPf);
        pkRead = pkGrow = pkPf = 0;
    }
    if (tick % 50 == 0) {                                   // every 5 s
        if (ws5) { long long d = ((long long)pm.WorkingSetSize - (long long)ws5) >> 20; if (d >= 150 || d <= -150) logf("memory step %+lld MB in 5 s (auto)", d); }
        ws5 = pm.WorkingSetSize;
    }
    DWORD pid = 0; HWND fg = GetForegroundWindow(); if (fg) GetWindowThreadProcessId(fg, &pid);
    int f = pid == GetCurrentProcessId();
    g_gameFront = f;
    if (f != focus) {
        if (focus != -1) { char cn[64] = "?"; if (fg) GetClassNameA(fg, cn, sizeof cn); ULONGLONG ha = g_hudHideAt, nw = GetTickCount64();   // 7-1A: class name only, no title; how long after an overlay panel emptied
            char ago[40]; if (ha) snprintf(ago, sizeof ago, "%llu ms ago", (unsigned long long)(nw - ha)); else snprintf(ago, sizeof ago, "never");
            ULONGLONG ca = g_comboAt; char combo[56]; if (ca && nw - ca < 60000) snprintf(combo, sizeof combo, "Ctrl+Alt+F%d held %llu ms ago", (int)g_comboFn, (unsigned long long)(nw - ca)); else snprintf(combo, sizeof combo, "no Ctrl+Alt+F-key in the last minute");
            logf("focus: game %s (auto); %s; last overlay panel really emptied %s (%ld changes so far, mode %s); foreground window class %s", f ? "in front" : "in the background", combo, ago, (long)g_hudHideCount, g_hudHideMode ? "hide" : "transparent", cn); }
        focus = f; }
}

// ---- link test (Probe 5): F9, with a small always-on-top status window and sounds ----
// Runs only when the tester set a partner in the Workbench and presses F9; for 60 s; only our own text, only to and
// from that one partner. The status window is the loader's own: it does not draw into the game, takes no input and
// never takes focus. JointOps\jointops.ini [overlay] show=0 / sound=0 switch the window and the sounds off.
static JoLink g_link;
// 6-2B: the partner distance counts only when both PCs read the same field of the exe (a heap object never matches:
// its address differs on every PC)
static uint32_t plOwnField();   // jo_player.h
// 6-2D: this PC's field id: the player object when known (the same field on every PC), else the routine's pick
static uint32_t ownFieldId() { uint32_t f = plOwnField(); return f ? f : g_pvLiveRva; }
static bool partnerSameField() { uint32_t f = ownFieldId(); return g_link.partnerFieldKnown && f && g_link.partnerField == f; }
#include "jo_player.h"
#include "jo_marker.h"
static volatile LONG g_linkTick = 0;
static volatile bool g_linkCancel = false;   // 0.6.1: F9 or F6 while a test runs; the link's own thread ends it
static bool g_ovShow = true, g_ovSound = true, g_buildOk = true, g_autoLink = true;
// ---- the probe HUD's settings and shared state (0.6.0, Lexicon/probe-overlay.md) ----
// [overlay] in jointops.ini: show=0 hides the HUD, sound=0 mutes it, hud_motion=0 stops its animation,
// hud_opacity= the panels' backing in percent (55), hud_hide_key= the key that hides and shows it (F7).
static bool g_hudBronze = false;   // [hud] style=bronze: the Bronze HUD (S6): hint when not linked, session, SYNC and CONTROLS while linked. Off by default.
static bool g_hudMotion = true; static float g_hudBacking = .55f; static int g_hudHideVk = VK_F7; static char g_hudHideName[8] = "F7";
static volatile bool g_hudHidden = false;
static bool g_wmOn = true; static char g_wmCode[16] = "-";   // 6-2I: the faint line along the bottom, and the first 8 characters of the loader hash from workbench.txt
static void hudSettings(const wchar_t *ini) {
    g_ovShow = GetPrivateProfileIntW(L"overlay", L"show", 1, ini) != 0;
    g_ovSound = GetPrivateProfileIntW(L"overlay", L"sound", 1, ini) != 0;
    g_wmOn = GetPrivateProfileIntW(L"overlay", L"watermark", 1, ini) != 0;
    { wchar_t wp[MAX_PATH]; wcsncpy(wp, ini, MAX_PATH - 1); wp[MAX_PATH - 1] = 0; wchar_t *sl = wcsrchr(wp, L'\\'); if (sl) { *sl = 0; wcscat(wp, L"\\workbench.txt");
        FILE *f = _wfopen(wp, L"rb"); if (f) { char ln[200]; while (fgets(ln, sizeof ln, f)) if (!strncmp(ln, "loader_sha256=", 14)) { snprintf(g_wmCode, sizeof g_wmCode, "%.8s", ln + 14); break; } fclose(f); } } }
    g_hudMotion = GetPrivateProfileIntW(L"overlay", L"hud_motion", 1, ini) != 0;
    { wchar_t sty[16] = L""; GetPrivateProfileStringW(L"hud", L"style", L"probe", sty, 16, ini); g_hudBronze = !_wcsicmp(sty, L"bronze"); }
    int op = (int)GetPrivateProfileIntW(L"overlay", L"hud_opacity", 55, ini); g_hudBacking = (op < 0 ? 0 : op > 90 ? 90 : op) / 100.f;
    { wchar_t hm[16] = L""; GetPrivateProfileStringW(L"hud", L"hide_mode", L"transparent", hm, 16, ini); g_hudHideMode = !_wcsicmp(hm, L"hide") ? 1 : 0; }   // 7-1A
    wchar_t k[8] = L""; GetPrivateProfileStringW(L"overlay", L"hud_hide_key", L"F7", k, 8, ini);
    int n = (k[0] == L'F' || k[0] == L'f') ? _wtoi(k + 1) : 0;
    if (n >= 1 && n <= 12) { g_hudHideVk = VK_F1 + n - 1; snprintf(g_hudHideName, sizeof g_hudHideName, "F%d", n); }
}
// What the start-up banner shows, written by the worker: 0 not known yet
static volatile int g_bootBuild = 0;   // 1 the pinned build, 2 another build, 3 no pinned hash to check against
static volatile int g_bootSteam = 0;   // 1 loaded, 2 not loaded
static char g_dispShort[16] = "";      // WINDOWED, BORDERLESS or FULLSCREEN, once the game's window is there
// The event log under the verdicts: the newest three things that happened, each fading after 6 s
struct HudEvt { char txt[80]; int tone; ULONGLONG at; };
static HudEvt g_hudEvt[3]; static CRITICAL_SECTION g_hudLock;
static void hudEvent(int tone, const char *fmt, ...) {
    HudEvt e; va_list ap; va_start(ap, fmt); vsnprintf(e.txt, sizeof e.txt, fmt, ap); va_end(ap); e.tone = tone; e.at = GetTickCount64();
    EnterCriticalSection(&g_hudLock); g_hudEvt[2] = g_hudEvt[1]; g_hudEvt[1] = g_hudEvt[0]; g_hudEvt[0] = e; LeaveCriticalSection(&g_hudLock);
}
static uint64 partnerFromIni() {
    wchar_t ini[MAX_PATH]; swprintf(ini, MAX_PATH, L"%ls\\jointops.ini", g_dir);
    wchar_t v[40] = L""; GetPrivateProfileStringW(L"handshake", L"partner", L"", v, 40, ini);
    hudSettings(ini);
    g_autoLink = GetPrivateProfileIntW(L"link", L"auto", 1, ini) != 0;
    uint64 id = _wcstoui64(v, nullptr, 10);
    return (id > 76561190000000000ULL && id < 76561299999999999ULL) ? id : 0;
}
static void linkStatusFile() { wchar_t p[MAX_PATH]; swprintf(p, MAX_PATH, L"%ls\\link-status.txt", g_dir); g_link.writeStatus(p); }
// The link's own thread (0.1.0): pumps the test every 4 ms, so the quality updates go out at an even 25 Hz, and writes
// the Workbench's status file once a second. Idle, it only sleeps.
static DWORD WINAPI linkThread(LPVOID) {
    ULONGLONG lastFile = 0; bool was = false;
    for (;;) {
        if (g_linkCancel) {
            g_linkCancel = false;
            if (g_link.running()) { snprintf(g_link.reason, sizeof g_link.reason, "cancelled by the tester"); g_link.stop(); }
        }
        bool on = g_link.running();
        if (on) g_link.pump();
        ULONGLONG now = joMs();
        if ((on && now - lastFile >= 1000) || (was && !on)) { linkStatusFile(); lastFile = now; }
        was = on;
        Sleep(on ? 4 : 50);
    }
}

// ---- the link window and its sounds (0.0.10) ----
// A small window of our own: always on top, ignores clicks, never takes focus, never draws into the game. Its
// picture comes from ov_render.h (smooth edges, our fonts, real transparency through UpdateLayeredWindow), scaled
// for the monitor's display scaling. [overlay] in jointops.ini: show=0 hides it, sound=0 mutes it,
// corner=top-right|top-left|bottom-right|bottom-left places it.
extern "C" const unsigned char jo_font_head[], jo_font_mono[], jo_snd_connected[], jo_snd_failed[], jo_snd_marker[], jo_snd_step[], jo_snd_chat[], jo_snd_redo[],
    jo_snd_boot[], jo_snd_search[], jo_snd_shutdown[], jo_snd_warning[], jo_snd_complete[], jo_snd_done[], jo_snd_startup[], jo_logo[];
static void play(const unsigned char *w) { if (g_ovSound) PlaySoundW((LPCWSTR)w, nullptr, SND_MEMORY | SND_ASYNC | SND_NODEFAULT); }
static void sound(int kind) {
    if (!g_ovSound) return;
    const unsigned char *w = kind == 1 ? jo_snd_search : kind == 2 ? jo_snd_connected : jo_snd_failed;   // 0.6.0: the sonar ping while searching
    PlaySoundW((LPCWSTR)w, nullptr, SND_MEMORY | SND_ASYNC | SND_NODEFAULT);   // returns at once; Windows plays it
}
static HWND gameWindow() {
    struct F { static BOOL CALLBACK cb(HWND h, LPARAM l) {
        DWORD pid = 0; GetWindowThreadProcessId(h, &pid);
        if (pid != GetCurrentProcessId() || !IsWindowVisible(h) || GetWindow(h, GW_OWNER)) return TRUE;
        wchar_t cls[64]; GetClassNameW(h, cls, 64); if (!wcscmp(cls, L"JointOpsHud")) return TRUE;
        RECT r; GetWindowRect(h, &r); HWND *best = (HWND *)l;
        if (!*best) { *best = h; return TRUE; }
        RECT b; GetWindowRect(*best, &b);
        if ((r.right - r.left) * (r.bottom - r.top) > (b.right - b.left) * (b.bottom - b.top)) *best = h;
        return TRUE; } };
    HWND best = nullptr; EnumWindows(F::cb, (LPARAM)&best); return best;
}
static UINT monitorDpi(HMONITOR m) {
    typedef HRESULT (WINAPI *GD)(HMONITOR, int, UINT *, UINT *);
    static GD gd = (GD)GetProcAddress(LoadLibraryW(L"shcore.dll"), "GetDpiForMonitor");
    UINT x = 96, y = 96; if (gd && gd(m, 0, &x, &y) == S_OK && x >= 96 && x <= 480) return x; return 96;
}
static int linkViewState() {
    switch (g_link.state) {
        case JL_RELAY: return OV_PREPARING; case JL_SEARCHING: return OV_SEARCHING; case JL_FAILED: return OV_RETRY;
        case JL_CONNECTED: return OV_CONNECTED; case JL_DONE_OK: return OV_DONE_OK; case JL_DONE_FAIL: return OV_FAILED;
    }
    return OV_IDLE;
}
// A short notice in the window when F9 cannot start (0.0.12): before, the tester only heard the error sound
static char g_noticeHead[40] = "", g_noticeLine[160] = ""; static volatile LONG g_noticeUntil = 0; static volatile bool g_noticeGood = false;
static void notice(const char *head, const char *line, DWORD tick, bool good = false) {
    g_noticeGood = good;   // 0.5.0: good news is green (POSITION FOUND showed red)
    snprintf(g_noticeHead, sizeof g_noticeHead, "%s", head); snprintf(g_noticeLine, sizeof g_noticeLine, "%s", line);
    InterlockedExchange(&g_noticeUntil, (LONG)tick + 80);
    char sc[40]; snprintf(sc, sizeof sc, "%s", head); for (char *q = sc + 1; *q; q++) if (*q >= 'A' && *q <= 'Z') *q += 32;   // sentence case
    hudEvent(good ? HT_GREEN : HT_RED, "%s", sc);
}
static bool noticeOn() { return g_noticeHead[0] && g_linkTick < g_noticeUntil; }
static void linkView(OvView &v, double t) {
    v.state = linkViewState(); v.t = t;
    // 6-2A: the writer watch takes the window while it runs (green: keep walking)
    { char h[64], d[128]; float pr;
      if (wwView(h, sizeof h, d, sizeof d, &pr)) { v.state = OV_CONNECTED; v.progress = pr; snprintf(v.head, sizeof v.head, "%.39s", h); snprintf(v.detail, sizeof v.detail, "%s", d); return; } }
    if (noticeOn() && !g_link.running()) {
        v.state = g_noticeGood ? OV_DONE_OK : OV_FAILED; v.progress = -1;
        snprintf(v.head, sizeof v.head, "%s", g_noticeHead); snprintf(v.detail, sizeof v.detail, "%s", g_noticeLine);
        return;
    }
    // The 6-1A routine (F11) takes the window while it runs: amber to stand, green to move, red for "again"
    { char h[64], d[128]; float pr; bool mv;
      if (pvView(h, sizeof h, d, sizeof d, &pr, &mv)) {
          v.state = !strcmp(h, "REPEAT THE STEP") ? OV_FAILED : !strcmp(h, "PAUSED") ? OV_RETRY : mv ? OV_CONNECTED : OV_SEARCHING; v.progress = pr;
          snprintf(v.head, sizeof v.head, "%.39s", h); snprintf(v.detail, sizeof v.detail, "%s", d); return;
      } }
    // F8: the live position view
    if (g_pvLiveShow) {
        float p[3]; v.state = OV_CONNECTED; v.progress = -1;
        snprintf(v.head, sizeof v.head, "POSITION %d \xC2\xB7 LIVE", (int)g_pvLiveShow);
        if (pvLiveRead(g_pvLiveShow - 1, p)) snprintf(v.detail, sizeof v.detail, "x %.1f \xC2\xB7 y %.1f \xC2\xB7 z %.1f%s", p[0], p[1], p[2], g_pvLiveN > 1 ? " \xC2\xB7 F8 next" : "");
        else snprintf(v.detail, sizeof v.detail, "not readable now (a new area?) \xC2\xB7 F8 next");
        return;
    }
    bool soft = noticeOn();                               // a notice while a test runs keeps the test's colour and bar
    char pm[24]; joMaskId(g_link.partner, pm, sizeof pm);
    long age = (long)((joMs() - g_link.start) / 1000);
    int st = g_link.state;
    const char *via = g_link.relayed ? "relayed (" : "direct", *pop = g_link.relayed ? g_link.pop : "", *close = g_link.relayed ? ")" : "";
    bool q = g_link.quality && !g_link.partnerOld && g_link.qMaxSeq >= 0;
    if (st == JL_CONNECTED && q) snprintf(v.detail, sizeof v.detail, "%d ms \xC2\xB7 %.1f%% lost \xC2\xB7 jitter %.0f ms \xC2\xB7 %s%s%s", g_link.pingAvg(), g_link.lossPct(), g_link.qJitter, via, pop, close);
    else if (st == JL_CONNECTED) snprintf(v.detail, sizeof v.detail, "%d ms ping \xC2\xB7 %s%s%s%s", g_link.pingAvg(), via, pop, close, g_link.partnerOld ? " \xC2\xB7 partner: update" : "");
    else if (st == JL_DONE_OK && q) snprintf(v.detail, sizeof v.detail, "ping %d ms \xC2\xB7 %.1f%% lost \xC2\xB7 jitter %.0f ms", g_link.pingAvg(), g_link.lossPct(), g_link.qJitter);
    else if (st == JL_DONE_OK) snprintf(v.detail, sizeof v.detail, "ping %d ms \xC2\xB7 %s%s%s%s", g_link.pingAvg(), via, pop, close, g_link.partnerOld ? " \xC2\xB7 partner must update" : "");
    else if ((st == JL_FAILED || st == JL_DONE_FAIL) && g_link.reason[0]) snprintf(v.detail, sizeof v.detail, "%s%s", st == JL_FAILED ? "retrying \xC2\xB7 " : "", g_link.reason);
    else if (st == JL_DONE_FAIL) snprintf(v.detail, sizeof v.detail, "no answer from %s: F9 to try again", pm);
    else if (st == JL_RELAY) snprintf(v.detail, sizeof v.detail, "starting Steam relays \xC2\xB7 partner %s", pm);
    else snprintf(v.detail, sizeof v.detail, "waiting for %s \xC2\xB7 attempt %d \xC2\xB7 %ld s", pm, g_link.attempt, age);
    v.progress = g_link.running() ? g_link.progress() : -1.f;
    if (st == JL_CONNECTED && q) snprintf(v.head, sizeof v.head, "LINK \xC2\xB7 TESTING");
    // 6-2E: on a load screen the object reads (0.04, 1198.34, -1.04) (test run 19): say so instead of a distance
    auto atLoad = [](const float p[3]) { return fabsf(p[0]) < 1.5f && fabsf(p[1] - 1198.f) < 3.f && fabsf(p[2] + 1.f) < 3.f; };
    float meL[3];
    if (st == JL_CONNECTED && g_link.partnerPosAt && joMs() - g_link.partnerPosAt < 2000 && atLoad(g_link.partnerPos)) {
        snprintf(v.head, sizeof v.head, "PARTNER LOADING"); snprintf(v.detail, sizeof v.detail, "waiting for their load screen to end");
    }
    else if (st == JL_CONNECTED && g_link.partnerPosAt && joMs() - g_link.partnerPosAt < 2000 && pvLiveRead(0, meL) && atLoad(meL)) {
        snprintf(v.head, sizeof v.head, "YOU ARE LOADING"); snprintf(v.detail, sizeof v.detail, "no distance until the game is back");
    }
    else if (st == JL_CONNECTED && g_link.partnerPosAt && joMs() - g_link.partnerPosAt < 2000 && g_pvLiveN && !partnerSameField()) {
        snprintf(v.head, sizeof v.head, "PARTNER ON ANOTHER FIELD");
        snprintf(v.detail, sizeof v.detail, "%s", !g_link.partnerFieldKnown ? "partner must update the loader" : "no distance: the PCs found different fields");
    }
    else if (st == JL_CONNECTED && g_link.partnerPosAt && joMs() - g_link.partnerPosAt < 2000 && g_pvLiveN) {
        float me[3];
        if (pvLiveRead(0, me)) {
            float d = sqrtf(powf(me[0] - g_link.partnerPos[0], 2) + powf(me[1] - g_link.partnerPos[1], 2) + powf(me[2] - g_link.partnerPos[2], 2));
            snprintf(v.head, sizeof v.head, "PARTNER %.1f AWAY", d); snprintf(v.detail, sizeof v.detail, "walk to each other: same spot under 1.5");
        }
    }
    if ((st == JL_SEARCHING || st == JL_FAILED) && g_link.drops) snprintf(v.head, sizeof v.head, "LINK LOST \xC2\xB7 SEARCHING");
    if (soft) { snprintf(v.head, sizeof v.head, "%s", g_noticeHead); snprintf(v.detail, sizeof v.detail, "%s", g_noticeLine); }
}
static LRESULT CALLBACK ovProc(HWND h, UINT msg, WPARAM w, LPARAM l) {
    if (msg == WM_MOUSEACTIVATE) return MA_NOACTIVATE;
    if (msg == WM_NCHITTEST) return HTTRANSPARENT;
    return DefWindowProcW(h, msg, w, l);
}
// ---- the probe HUD's own thread (0.6.0): four small windows of our own (banner, prompt, verdicts, controls) ----
// Each is always on top, ignores clicks, never takes focus and never draws into the game; its picture comes from
// jo_hud.h. Placed on the game's window and scaled with its height (1080p = 100%). It repaints only when the picture
// changed: up to 30 times a second while something moves, 4 times a second when nothing does.
struct HudWin { HWND h = nullptr; HBITMAP dib = nullptr; void *bits = nullptr; int w = 0, ht = 0, x = 0, y = 0; bool shown = false, blank = false; uint32_t sig = 0; };
static HBITMAP g_hudBase = nullptr;   // a 1x1 picture kept selected in the memory DC, so a panel's old picture can be freed
static void hudPut(HudWin &w, HDC screen, HDC mem, const OvCanvas &c, int x, int y, bool fresh) {
    if (!w.h) return;
    if (!fresh && x == w.x && y == w.y && (w.shown || !c.w)) return;   // not painted again and not moved: nothing to do
    w.x = x; w.y = y;
    if (!c.w || !c.h) {
        if (w.shown) {   // 7-1A: hiding a topmost window may pass the foreground away on Wine/Proton and minimise the game; by default the window stays and goes fully transparent
            if (g_hudHideMode) { g_hudHideAt = GetTickCount64(); InterlockedIncrement(&g_hudHideCount); ShowWindow(w.h, SW_HIDE); w.shown = false; }
            else if (!w.blank) {
                g_hudHideAt = GetTickCount64(); InterlockedIncrement(&g_hudHideCount);   // 7-1B: counted when it really goes from shown to empty
                if (!w.dib || !w.bits) { BITMAPINFO bi = {}; bi.bmiHeader.biSize = sizeof bi.bmiHeader; bi.bmiHeader.biWidth = 1; bi.bmiHeader.biHeight = -1; bi.bmiHeader.biPlanes = 1; bi.bmiHeader.biBitCount = 32; bi.bmiHeader.biCompression = BI_RGB;
                    w.dib = CreateDIBSection(screen, &bi, DIB_RGB_COLORS, &w.bits, nullptr, 0); w.w = 1; w.ht = 1; }
                if (w.dib && w.bits) { *(uint32_t *)w.bits = 0; SelectObject(mem, w.dib); POINT pos = { x, y }; SIZE sz = { 1, 1 }; POINT zero = { 0, 0 }; BLENDFUNCTION bf = { AC_SRC_OVER, 0, 0, AC_SRC_ALPHA };
                    UpdateLayeredWindow(w.h, screen, &pos, &sz, mem, &zero, 0, &bf, ULW_ALPHA); SelectObject(mem, g_hudBase); w.blank = true; }
            }
        }
        w.sig = 0; return;
    }
    w.blank = false;
    uint32_t sig = 2166136261u ^ (uint32_t)x * 31u ^ (uint32_t)y * 131u; for (uint32_t q : c.px) sig = (sig ^ q) * 16777619u;
    if (w.shown && sig == w.sig) return;
    if (c.w != w.w || c.h != w.ht) {
        if (w.dib) { SelectObject(mem, g_hudBase); DeleteObject(w.dib); w.dib = nullptr; }
        BITMAPINFO bi = {}; bi.bmiHeader.biSize = sizeof bi.bmiHeader; bi.bmiHeader.biWidth = c.w; bi.bmiHeader.biHeight = -c.h;
        bi.bmiHeader.biPlanes = 1; bi.bmiHeader.biBitCount = 32; bi.bmiHeader.biCompression = BI_RGB;
        w.dib = CreateDIBSection(screen, &bi, DIB_RGB_COLORS, &w.bits, nullptr, 0); w.w = c.w; w.ht = c.h;
    }
    if (!w.dib || !w.bits) return;
    memcpy(w.bits, c.px.data(), c.px.size() * 4); SelectObject(mem, w.dib);
    POINT pos = { x, y }; SIZE sz = { c.w, c.h }; POINT zero = { 0, 0 }; BLENDFUNCTION bf = { AC_SRC_OVER, 0, 255, AC_SRC_ALPHA };
    UpdateLayeredWindow(w.h, screen, &pos, &sz, mem, &zero, 0, &bf, ULW_ALPHA);
    SelectObject(mem, g_hudBase);
    if (!w.shown) { ShowWindow(w.h, SW_SHOWNOACTIVATE); w.shown = true; }
    SetWindowPos(w.h, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
    w.sig = sig;
}
// A panel's life: opening when it is wanted, closing (0.32 s) when it no longer is
struct HudLife { ULONGLONG openAt = 0, closeAt = 0; bool on = false; };
static void hudLife(HudLife &l, bool want, ULONGLONG now, HudAnim &a) {
    if (want && !l.on) { l.on = true; l.openAt = now; l.closeAt = 0; }
    if (!want && l.on) { l.on = false; l.closeAt = now; }
    a.t = l.openAt ? (now - l.openAt) / 1000.f : 99; a.close = l.on ? -1 : l.closeAt ? (now - l.closeAt) / 1000.f : 99;
}
static void hudClock(char *b, size_t n, long secs) { if (secs < 0) secs = 0; snprintf(b, n, "%02ld:%02ld", secs / 60, secs % 60); }
static int hudTone(int ovState) {
    return ovState == OV_CONNECTED || ovState == OV_DONE_OK ? HT_GREEN : ovState == OV_FAILED ? HT_RED : ovState == OV_IDLE ? HT_DIM : HT_AMBER;
}
// What the prompt panel says: the writer watch, a notice, the routine, the live position or the link test
static bool p71Active();   // 7-1A: the guided routine (jo_probe71.h)
static bool p71View(char *h, size_t hn, char *d, size_t dn, float *pr, long *left, int *idx, int *n, int *tone);
static bool p71Rows(HudLeft &l, ULONGLONG now);
static bool hudPrompt(HudPrompt &p) {
    if (g_ww.phase && !g_ww.quiet) {
        // 0.8.0: phases 1-3 (writer, reader, the game's position code) or the code alone (no position found)
        ULONGLONG ms = GetTickCount64() - g_ww.phaseAt; float f = ovClamp(ms / (g_ww.secs * 1000.f));
        int idx = g_ww.codeOnly ? 1 : g_ww.phase;
        snprintf(p.tab, sizeof p.tab, "PROBE %s", g_p6Name); snprintf(p.right, sizeof p.right, "WATCH %d/%d", idx, g_ww.phases);
        snprintf(p.head, sizeof p.head, "KEEP WALKING AROUND"); p.headTone = HT_AMBER; hudClock(p.timer, sizeof p.timer, g_ww.secs - (long)(ms / 1000));
        snprintf(p.sub, sizeof p.sub, "%s", g_ww.phase == 1 ? "who writes the position" : g_ww.phase == 2 ? "who reads the position" : "the game's own position code");
        p.nbars = 2; snprintf(p.barLab[0], 8, "PHASE"); snprintf(p.barLab[1], 8, "ALL");
        p.bar[0] = f; p.bar[1] = ovClamp(((idx - 1) + f) / g_ww.phases); p.barTone[0] = HT_WHITE; p.barTone[1] = HT_AMBER;
        return true;
    }
    { char h[48], d[96]; float pr; long left;
      if (pfView(h, sizeof h, d, sizeof d, &pr, &left)) {   // 6-2C: the facing check
          snprintf(p.tab, sizeof p.tab, "PROBE %s", g_p6Name); snprintf(p.right, sizeof p.right, "FACING");
          snprintf(p.head, sizeof p.head, "%s", h); p.headTone = HT_GREEN; hudClock(p.timer, sizeof p.timer, left);
          snprintf(p.sub, sizeof p.sub, "%s", d); p.nbars = 1; snprintf(p.barLab[0], 8, "TURN"); p.bar[0] = pr; p.barTone[0] = HT_AMBER;
          return true;
      } }
    { char h[48], d[96]; float pr; long left; int idx, n, tone;   // 7-1A: the guided routine
      if (p71View(h, sizeof h, d, sizeof d, &pr, &left, &idx, &n, &tone)) {
          snprintf(p.tab, sizeof p.tab, "PROBE %s", g_p6Name); snprintf(p.right, sizeof p.right, "STEP %d/%d", idx + 1, n);
          snprintf(p.head, sizeof p.head, "%s", h); p.headTone = !strcmp(h, "PAUSED") ? HT_AMBER : tone; if (idx > 0) hudClock(p.timer, sizeof p.timer, left);
          snprintf(p.sub, sizeof p.sub, "%s", d); p.nbars = 2; snprintf(p.barLab[0], 8, "STEP"); snprintf(p.barLab[1], 8, "ALL");
          p.bar[0] = pr; p.bar[1] = ovClamp((idx + pr) / n); p.barTone[0] = HT_WHITE; p.barTone[1] = HT_AMBER;
          return true;
      } }
    bool notice = noticeOn() && !g_link.running();
    char h[64], d[128]; float pr; bool mv;
    if (!notice && pvView(h, sizeof h, d, sizeof d, &pr, &mv)) {
        int i = g_pv.step; long left = (long)pvSecs(i) - (long)(g_pv.stepActiveMs / 1000);
        snprintf(p.tab, sizeof p.tab, "PROBE %s", g_p6Name); snprintf(p.right, sizeof p.right, "STEP %d/%d", i + 1, PV_N);
        snprintf(p.head, sizeof p.head, "%.47s", h);
        p.headTone = !strcmp(h, "REPEAT THE STEP") ? HT_RED : !strcmp(h, "PAUSED") ? HT_AMBER : mv ? HT_GREEN : HT_AMBER;
        if (!strcmp(h, "PAUSED")) snprintf(p.sub, sizeof p.sub, "back to the game to go on");
        else if (!strcmp(h, "REPEAT THE STEP")) snprintf(p.sub, sizeof p.sub, "didn't catch that: %s", kPv[i].head);
        else snprintf(p.sub, sizeof p.sub, "%s", kPv[i].detail);
        hudClock(p.timer, sizeof p.timer, left);
        p.nbars = 2; snprintf(p.barLab[0], 8, "STEP"); snprintf(p.barLab[1], 8, "ALL");
        p.bar[0] = pvSecs(i) ? ovClamp(g_pv.stepActiveMs / (pvSecs(i) * 1000.f)) : 0; p.bar[1] = ovClamp(pr); p.barTone[0] = HT_WHITE; p.barTone[1] = HT_AMBER;
        return true;
    }
    OvView v; linkView(v, 0);
    const char *headline = v.head[0] ? v.head : v.state == OV_PREPARING ? "PREPARING" : v.state == OV_SEARCHING ? "SEARCHING\xE2\x80\xA6" : v.state == OV_RETRY ? "NO LINK YET" :
                           v.state == OV_CONNECTED ? "CONNECTED" : v.state == OV_DONE_OK ? "LINK CONFIRMED" : v.state == OV_FAILED ? "NO LINK" : "IDLE";
    snprintf(p.head, sizeof p.head, "%.47s", headline); p.headTone = hudTone(v.state); snprintf(p.sub, sizeof p.sub, "%.95s", v.detail);
    if (notice) snprintf(p.tab, sizeof p.tab, "JOINT OPERATIONS");
    else if (g_pvLiveShow) snprintf(p.tab, sizeof p.tab, "POSITION");
    else {
        snprintf(p.tab, sizeof p.tab, "LINK TEST");
        char pm[24]; joMaskId(g_link.partner, pm, sizeof pm); snprintf(p.right, sizeof p.right, "PARTNER %s", pm);
        if (g_link.running()) hudClock(p.timer, sizeof p.timer, (long)((joMs() - g_link.start) / 1000));
    }
    if (v.progress >= 0) { p.nbars = 1; snprintf(p.barLab[0], 8, "TEST"); p.bar[0] = ovClamp(v.progress); p.barTone[0] = p.headTone == HT_GREEN ? HT_WHITE : HT_AMBER; }
    return true;
}
// The verdict column: the routine's step groups while it runs, its verdicts after
static const char *kHudStepName[] = { "SCAN STILL", "SCAN JOG", "STILL 1", "JOG", "STILL 2", "WALK SLOW", "STILL 3", "SPRINT", "STILL 4", "WALK BACK", "STILL 5", "TURN AROUND", "CAMERA ONLY",
    "CROUCH", "LIE DOWN", "STAND UP", "iDROID OPEN", "iDROID CLOSE", "iDROID TABS", "iDROID CLOSE 2", "AIM", "WEAPON SWAP", "BINOCULARS", "WALL HIDE", "VEHICLE", "FAST TRAVEL", "RIDE" };
static_assert(sizeof kHudStepName / sizeof kHudStepName[0] == PV_N, "one name for each step of the F11 routine");
static const char *kHudVerdicts[PR_N] = { "POSITION", "FACING", "CAMERA", "STANCE", "MOVEMENT", "FRAMES", "CLOCK", "PAUSE", "AREA" };
// 7-1B: the left panel lists every action by name and number, and the verdicts under them
static bool hudLeftRows(HudLeft &l, ULONGLONG now) {
    if (p71Rows(l, now)) return true;   // 7-1A
    if (g_pv.on && g_pv.step >= 0) {
        snprintf(l.tab, sizeof l.tab, "ROUTINE"); int n = 0, cur = g_pv.step;
        for (int s = 0; s < PV_N && n < HUD_LEFT_MAX; s++) {
            HudRow &r = l.rows[n++]; r = HudRow(); snprintf(r.k, sizeof r.k, "%02d %s", s + 1, kHudStepName[s]);
            if (s < cur) { bool sk = g_pv.skipped[s]; snprintf(r.v, sizeof r.v, "%s", sk ? "SKIPPED" : "DONE"); r.tone = sk ? HT_DIM : HT_WHITE; }
            else if (s == cur) { bool redo = g_pv.redoStep == s && g_pv.redos > 0; if (redo) snprintf(r.v, sizeof r.v, "REDO %d", g_pv.redos); else snprintf(r.v, sizeof r.v, "NOW"); r.tone = redo ? HT_RED : HT_AMBER; r.kind = HR_SEL; }
            else { snprintf(r.v, sizeof r.v, "--"); r.tone = HT_DIM; }
        }
        if (n < HUD_LEFT_MAX) { HudRow &h = l.rows[n++]; h = HudRow(); h.kind = HR_HEAD; snprintf(h.k, sizeof h.k, "VERDICTS"); }
        for (int i = 0; i < PR_N && n < HUD_LEFT_MAX; i++) {
            HudRow &r = l.rows[n++]; r = HudRow(); snprintf(r.k, sizeof r.k, "%s", kHudVerdicts[i]); int v = g_pvRes[i];
            snprintf(r.v, sizeof r.v, "%s", v > 0 ? "FOUND" : v == 0 ? "NONE" : "--"); r.tone = v > 0 ? HT_WHITE : HT_DIM;
        }
        l.nrows = n; return true;
    }
    if (g_pvResAt && (g_ww.phase || now - g_pvResAt < 45000)) {
        snprintf(l.tab, sizeof l.tab, "VERDICTS"); l.nrows = PR_N;
        for (int i = 0; i < PR_N; i++) {
            HudRow &r = l.rows[i]; snprintf(r.k, sizeof r.k, "%s", kHudVerdicts[i]); int v = g_pvRes[i];
            snprintf(r.v, sizeof r.v, "%s", v > 0 ? "FOUND" : v == 0 ? "NONE" : "SKIPPED"); r.tone = v > 0 ? HT_WHITE : HT_DIM;
            float age = (now - g_pvResAt) / 1000.f - .9f - i * .12f; r.flash = age >= 0 && age < .7f ? age : -1;   // the verdicts land one by one
        }
        return true;
    }
    return false;
}
#include "jo_probe7.h"   // 7: read-only observation for the player track (address check, diff mark, matrix scan, screen, modules)
#include "jo_probe71.h"  // 7-1A: the guided routine (camera hunt, class census, pose watch, clock, frame times, environment, area)
#include "jo_chat.h"
#include "jo_route.h"
#include "jo_mgrprobe_win.h"
#include "jo_mgrwatch_win.h"
#include "jo_hook_win.h"      // ADR 0034: pass-through observer hooks, default off ([hooks] observe=1)   // S5b: read-only Player2 manager probe, default off
#include "jo_hudbronze.h"   // S6: what the Bronze HUD shows (pure, host-tested)
#include "jo_pkglue.h"   // S4: Packline movement lane and the smoothed partner position   // S5a: Bronze route scan, read only, off unless [bronze] route_scan=1

// S6: what the loader knows right now, for the Bronze HUD (jo_hudbronze.h turns it into panels). Read only.
static ULONGLONG g_bzLinkAt = 0, g_bzOkAt = 0; static int g_bzNameCached = 0;
static void bzSnapNow(BzSnap &s, ULONGLONG now) {
    s.linking = g_link.running(); s.partnerSet = g_link.partner != 0;
    // the partner's Steam name arrives with the link; it is kept in jointops.ini [names] (by masked ID, nothing else) so the hint can show it before the next link
    static char cached[24] = ""; static uint64 cachedFor = 0;
    if (s.partnerSet && cachedFor != g_link.partner) { cachedFor = g_link.partner; cached[0] = 0; wchar_t ini[MAX_PATH], key[24], val[40] = L""; char mk[24]; joMaskId(g_link.partner, mk, sizeof mk); swprintf(key, 24, L"%hs", mk);
        swprintf(ini, MAX_PATH, L"%ls\\jointops.ini", g_dir); GetPrivateProfileStringW(L"names", key, L"", val, 40, ini); snprintf(cached, sizeof cached, "%ls", val); g_bzNameCached = 0; }
    if (g_chat.partnerName[0] && !g_bzNameCached && s.partnerSet) { g_bzNameCached = 1; wchar_t ini[MAX_PATH], key[24], val[40]; char mk[24]; joMaskId(g_link.partner, mk, sizeof mk); swprintf(key, 24, L"%hs", mk); swprintf(val, 40, L"%hs", g_chat.partnerName);
        swprintf(ini, MAX_PATH, L"%ls\\jointops.ini", g_dir); WritePrivateProfileStringW(L"names", key, val, ini); snprintf(cached, sizeof cached, "%s", g_chat.partnerName); }
    if (g_chat.partnerName[0]) snprintf(s.partner, sizeof s.partner, "%s", g_chat.partnerName);
    else if (cached[0]) snprintf(s.partner, sizeof s.partner, "%s", cached);
    else if (s.partnerSet) joMaskId(g_link.partner, s.partner, sizeof s.partner);   // no name known yet: the masked ID
    if (!s.linking) { g_bzLinkAt = 0; return; }
    if (!g_bzLinkAt) { g_bzLinkAt = now; g_bzOkAt = now; }
    s.sessSec = (now - g_bzLinkAt) / 1000.0; s.protoMine = pk::kProtocol;
    if (g_pkOn) {
        EnterCriticalSection(&g_pkLock);
        pk::SState st = g_pkNode.sess.state(); bool on = g_pkNode.sess.started(); s.host = g_pkNode.sess.isHost(); s.slot = g_pkNode.sess.slot(); s.rtt = g_pkNode.sess.rtt();
        pk::Health h = g_pkNode.sess.health(joMs()); s.snapshots = g_pkTrack.received(); s.checksOk = g_pkDesync.ok(); s.mismatches = g_pkDesync.mismatches();
        s.firstBadSec = g_pkDesync.firstMismatchSecond(); s.firstBadTick = g_pkDesync.firstMismatchTick();
        snprintf(s.refuse, sizeof s.refuse, "%.60s", g_pkNode.sess.refuseReason().c_str());
        LeaveCriticalSection(&g_pkLock);
        s.sess = !on ? 0 : st == pk::SState::Joined ? 2 : st == pk::SState::Handshake ? 1 : st == pk::SState::Refused ? 3 : st == pk::SState::Legacy ? 4 : 0;
        s.health = h == pk::Health::Dropped ? 2 : h == pk::Health::Trouble ? 1 : 0;
    } else { s.sess = g_link.state == JL_CONNECTED ? 4 : 0; s.slot = 0; }
    s.relayed = g_link.relayed; s.players = s.sess == 2 || s.sess == 4 ? 2 : 1;
    if (g_link.state == JL_CONNECTED) { if (s.rtt < 0) s.rtt = g_link.pingAvg(); double lp = g_link.lossPct(); s.loss = lp < 0 ? -1.f : (float)lp; s.jitter = (int)(g_link.qJitter + .5); }
    if (s.health == 0) g_bzOkAt = now;
    s.silentSec = (now - g_bzOkAt) / 1000.0;
}
static const ULONGLONG Q_PANEL_MS = JoLink::Q_MS + 15000;
static DWORD WINAPI overlayThread(LPVOID) {
    // Real pixels on scaled displays: this thread only, so the game's own windows are not affected (Windows 10 1607+)
    typedef HANDLE (WINAPI *STDAC)(HANDLE);
    STDAC stdac = (STDAC)GetProcAddress(GetModuleHandleW(L"user32.dll"), "SetThreadDpiAwarenessContext");
    if (stdac) stdac((HANDLE)(intptr_t)-4);
    OvFont head, mono; ovFontInit(head, jo_font_head); ovFontInit(mono, jo_font_mono);
    HudLogo logo; memcpy(&logo.w, jo_logo, 4); memcpy(&logo.h, jo_logo + 4, 4); logo.ga = jo_logo + 8;
    WNDCLASSW wc = {}; wc.lpfnWndProc = ovProc; wc.hInstance = g_self; wc.lpszClassName = L"JointOpsHud";
    RegisterClassW(&wc);
    HudWin win[14];   // banner, prompt, verdicts, controls, splash, chat (0.8.0), partner marker and test marker (0.12.1), partner's pin (6-2I)
    for (auto &w : win) w.h = CreateWindowExW(WS_EX_TOPMOST | WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE, wc.lpszClassName,
                                              L"Joint Operations HUD", WS_POPUP, 0, 0, 10, 10, nullptr, nullptr, g_self, nullptr);
    for (int i = 0; i < 11; i++) g_p71hud[i] = win[i].h;   // 7-1A: for the stacking check
    if (!win[0].h) logf("hud: windows could not be created (error %lu); sounds only", GetLastError());
    else logf("hud: style %s", g_hudBronze ? "bronze" : "probe");
    if (win[0].h) logf("hud: ready (%s; motion %s, backing %d%%, %s hides it)", stdac ? "scaled with the game's height" : "no per-monitor pixels on this Windows",
              g_hudMotion ? "on" : "off", (int)(g_hudBacking * 100 + .5f), g_hudHideName);
    HDC screen = GetDC(nullptr), mem = CreateCompatibleDC(screen);
    g_hudBase = CreateCompatibleBitmap(screen, 1, 1); SelectObject(mem, g_hudBase);
    int last = JL_IDLE; DWORD lastPing = 0; ULONGLONG t0 = GetTickCount64(), gameSeen = 0;
    LARGE_INTEGER qf; QueryPerformanceFrequency(&qf); double drawSec = 0; long frames = 0; ULONGLONG costAt = GetTickCount64();   // what drawing costs, logged each minute
    HudLife lb, lp, ll, lr; char lastHead[48] = ""; ULONGLONG headAt = 0;
    int bannerStage = 0; ULONGLONG readyAt = 0; int bannerShown = 0; ULONGLONG rowAt[5] = {};
    int splashStage = 0; ULONGLONG splashAt = 0; HudLife ls; char lastKey[48] = "";
    OvCanvas cb, cp, cl, cr, cs, cc, cm1, cm2, cm3, cc2, cw, ch, ce, cg; static HudChatMsg chatBuf[CHAT_HIST];
    HudLife lh, le; HudHint keepH; HudErrs keepE;   // S6 Bronze: the hint window and the error strip (windows 11 and 12; 13 is the log line under SESSION)
    HudBanner keepB; HudPrompt keepP; HudLeft keepL;   // a closing panel keeps its last words while it folds away
    for (;;) {
        MSG msg; while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) { TranslateMessage(&msg); DispatchMessageW(&msg); }
        ULONGLONG now = GetTickCount64(); DWORD nowd = GetTickCount();
        // the link test's sounds, as before
        int st = g_link.state;
        if (st != last) {
            if (st == JL_CONNECTED || (st == JL_DONE_OK && last != JL_CONNECTED)) sound(2);
            else if (st == JL_DONE_FAIL || (st == JL_FAILED && last == JL_CONNECTED)) sound(3);
            if (st == JL_CONNECTED) hudEvent(HT_GREEN, "Link connected");
            else if (st == JL_DONE_OK) hudEvent(HT_GREEN, "Link confirmed");
            else if (st == JL_DONE_FAIL) hudEvent(HT_RED, "No link");
            else if (st == JL_FAILED && last == JL_CONNECTED) hudEvent(HT_RED, "Link lost");
            last = st;
        }
        if ((st == JL_SEARCHING || st == JL_RELAY) && !g_pv.on && nowd - lastPing >= 2000) { sound(1); lastPing = nowd; }
        // where: on the game's window, scaled with its height
        HWND g = gameWindow(); RECT cr0 = {}; POINT org = { 0, 0 }; bool gameOk = false;
        if (g && IsWindowVisible(g) && !IsIconic(g) && GetClientRect(g, &cr0) && cr0.right >= 640 && cr0.bottom >= 360) { ClientToScreen(g, &org); gameOk = true; }
        if (gameOk && !gameSeen) gameSeen = now;
        if (!gameOk) { HMONITOR mon = MonitorFromWindow(GetDesktopWindow(), MONITOR_DEFAULTTOPRIMARY); MONITORINFO mi; mi.cbSize = sizeof mi; GetMonitorInfoW(mon, &mi); cr0 = mi.rcMonitor; org = { mi.rcMonitor.left, mi.rcMonitor.top }; cr0.right -= cr0.left; cr0.bottom -= cr0.top; }
        float gw = (float)cr0.right, gh = (float)cr0.bottom;
        HudStyle sty; sty.s = fmaxf(.5f, gh / 1080.f); sty.backing = g_hudBacking; sty.motion = g_hudMotion; sty.clock = (now - t0) / 1000.0;
        bool hidden = g_hudHidden || !g_ovShow, probe = g_pv.on || (g_ww.phase && !g_ww.quiet) || g_pf.on;
        // S6: with [hud] style=bronze the probe panels are not used: what the player sees comes from jo_hudbronze.h
        BzSnap bzs; BzView bz; const bool bronze = g_hudBronze;
        if (bronze) { probe = false; bzSnapNow(bzs, now); bzBuild(bzs, hidden, bz); }
        // the splash (0.6.1): once, as soon as the game's window shows; 2.8 s, then the start-up banner
        HudSplash spl; snprintf(spl.version, sizeof spl.version, "%s", JO_VERSION);
        if (splashStage == 0 && gameSeen && g_ovShow) { splashStage = 1; splashAt = now; play(jo_snd_startup); }
        if (splashStage == 1 && (now - splashAt >= 2800 || probe)) splashStage = 2;
        if (!g_ovShow && splashStage == 0 && gameSeen) splashStage = 2;
        spl.progress = splashAt ? ovClamp((now - splashAt) / 2400.f) : 0;
        hudLife(ls, splashStage == 1 && !g_hudHidden, now, spl.a);
        // the start-up banner: once, right after the splash; each check lands when it is known
        HudBanner b; bool bannerWant = false;
        if (bannerStage == 0 && splashStage == 2 && !hidden) bannerStage = 1;
        if (bannerStage == 1 || bannerStage == 2) {
            const char *k[5] = { "LOADER", "GAME BUILD", "STEAM", "PROBE PLAN", "DISPLAY" };
            if (bronze) { k[1] = "PACKLINE"; k[2] = "GAME BUILD"; k[3] = "STEAM"; k[4] = "PARTNER"; }
            char v[5][24]; int tone[5]; bool known[5];
            snprintf(v[0], 24, "%s", JO_VERSION); tone[0] = HT_WHITE; known[0] = true;
            int bb = g_bootBuild; known[1] = bb != 0; snprintf(v[1], 24, "%s", bb == 1 ? "1.0.15.4" : bb == 2 ? "WRONG BUILD" : "NOT CHECKED"); tone[1] = bb == 1 ? HT_WHITE : bb == 2 ? HT_RED : HT_AMBER;
            int ss = g_bootSteam; known[2] = ss != 0; snprintf(v[2], 24, "%s", ss == 1 ? "READY" : "NOT LOADED"); tone[2] = ss == 1 ? HT_WHITE : HT_AMBER;
            known[3] = g_p6PlanFile != 0; snprintf(v[3], 24, "%s%s", g_p6Name, g_p6PlanFile == 2 ? " BUILT-IN" : ""); tone[3] = HT_WHITE;
            known[4] = g_dispShort[0] != 0; snprintf(v[4], 24, "%s", g_dispShort); tone[4] = !strcmp(g_dispShort, "FULLSCREEN") ? HT_AMBER : HT_WHITE;
            if (bronze) {   // S6: loader, Packline protocol, game build, Steam, partner
                snprintf(v[1], 24, "PROTOCOL %d", (int)pk::kProtocol); known[1] = true; tone[1] = HT_WHITE;
                snprintf(v[2], 24, "%s", bb == 1 ? "1.0.15.4" : bb == 2 ? "WRONG BUILD" : "NOT CHECKED"); known[2] = bb != 0; tone[2] = bb == 1 ? HT_WHITE : bb == 2 ? HT_RED : HT_AMBER;
                snprintf(v[3], 24, "%s", ss == 1 ? "READY" : "NOT LOADED"); known[3] = ss != 0; tone[3] = ss == 1 ? HT_WHITE : HT_AMBER;
                snprintf(v[4], 24, "%.20s", bzs.partnerSet ? bzs.partner : "NOT SET"); known[4] = true; tone[4] = bzs.partnerSet ? HT_WHITE : HT_AMBER;
            }
            while (bannerShown < 5 && known[bannerShown] && (!g_hudMotion || (lb.openAt && (now - lb.openAt) / 1000.f >= .6f + .38f * bannerShown))) rowAt[bannerShown++] = now;
            b.nrows = bannerShown;
            for (int i = 0; i < bannerShown; i++) { snprintf(b.rows[i].k, 24, "%s", k[i]); snprintf(b.rows[i].v, 24, "%s", v[i]); b.rows[i].tone = tone[i]; b.rowAge[i] = (now - rowAt[i]) / 1000.f; }
            b.bar = bannerShown / 5.f;
            bool stopped = bb == 2 && bannerShown >= 2;
            if (bannerStage == 1 && (bannerShown == 5 || stopped)) { bannerStage = 2; readyAt = now; play(stopped ? jo_snd_failed : jo_snd_done);
                logf("hud: start-up banner %s", stopped ? "stopped: not the pinned game build" : "ready"); }
            if (bannerStage == 2) {
                if (stopped) { snprintf(b.status, sizeof b.status, "STOPPED"); b.statusTone = HT_RED; }
                else { snprintf(b.status, sizeof b.status, bronze ? "READY \xC2\xB7 F9 TO PAIR" : "READY \xC2\xB7 F11 TO START"); b.statusTone = ss == 1 && bb != 2 ? HT_GREEN : HT_AMBER; }
            } else { snprintf(b.status, sizeof b.status, "INITIALIZING"); b.statusTone = HT_AMBER; }
            bool late = bannerStage == 1 && lb.openAt && now - lb.openAt > 20000;   // a check that never comes (Steam slow): fold anyway
            if (late) logf("hud: start-up banner folded after 20 s with %d of 5 checks in", bannerShown);
            bannerWant = !hidden && !probe && !late && !(bannerStage == 2 && now - readyAt >= (stopped ? 20000u : 6000u));   // 0.6.1: 6 s to read it
            if (!bannerWant && bannerStage == 2) { bannerStage = 3; play(jo_snd_shutdown); }
            if (!bannerWant && bannerStage == 1) bannerStage = 3;
        }
        if (bannerWant) keepB = b; else { HudAnim a = b.a; b = keepB; b.a = a; }
        hudLife(lb, bannerWant, now, b.a);
        // the prompt panel and the controls
        // 0.8.0: the link panel while searching, during the 2-minute test and while the partner distance counts; the link
        // itself may stay open for hours for chat
        bool linkPanel = g_link.running() && (st != JL_CONNECTED || (joMs() - g_link.connectedAt < Q_PANEL_MS) || (partnerSameField() && g_link.partnerPosAt && joMs() - g_link.partnerPosAt < 2000 && g_pvLiveN));
        HudPrompt p; bool promptWant = !hidden && (linkPanel || noticeOn() || probe || p71Active() || g_pvLiveShow || ((st == JL_DONE_OK || st == JL_DONE_FAIL) && joMs() - g_link.endAt < 15000));
        if (bronze) promptWant = bz.sessionOn;
        if (promptWant) { if (bronze) p = bz.prompt; else hudPrompt(p); keepP = p; } else p = keepP;
        // the headline decodes when its words change, not its numbers (PARTNER 12.3 AWAY counts down without scrambling)
        { char key[48]; size_t n = 0; for (const char *q = p.head; *q && n < sizeof key - 1; q++) if (!((*q >= '0' && *q <= '9') || *q == '.' || *q == '-')) key[n++] = *q; key[n] = 0;
          if (strcmp(key, lastKey)) { snprintf(lastKey, sizeof lastKey, "%s", key); headAt = now; }
          snprintf(lastHead, sizeof lastHead, "%s", p.head); }
        p.headAge = (now - headAt) / 1000.f;
        hudLife(lp, promptWant, now, p.a);
        HudRight r; snprintf(r.hideKey, sizeof r.hideKey, "%s", g_hudHideName);
        // the controls stay up whenever the HUD is (0.6.1); hidden, one line says how to bring it back
        if (bronze) { hudLife(lr, bz.controlsOn && g_ovShow && gameSeen, now, r.a); r.compact = bz.controls.compact; r.bronze = true; }
        else { hudLife(lr, g_ovShow && gameSeen, now, r.a); r.compact = false; }   // 7-1A: up from the first moment, complete, also while the HUD is hidden
        // the verdict column and the event log
        HudLeft l; bool rows = bronze ? bz.syncOn : (!hidden && hudLeftRows(l, now)); if (bronze && rows) l = bz.sync;
        if (rows) keepL = l; else { l = keepL; l.nlog = 0; }
        hudLife(ll, rows, now, l.a);
        EnterCriticalSection(&g_hudLock);
        for (int i = 0; i < 3; i++) if (g_hudEvt[i].txt[0] && now - g_hudEvt[i].at < 6000 && !hidden) { l.log[l.nlog] = { "", g_hudEvt[i].tone, (now - g_hudEvt[i].at) / 1000.f }; snprintf(l.log[l.nlog].txt, 80, "%s", g_hudEvt[i].txt); l.nlog++; }
        LeaveCriticalSection(&g_hudLock);
        // S6 Bronze: the event lines sit under the SESSION panel (not under SYNC); the error strip and the hint have their own windows
        HudLeft lgv; lgv.panel = false;
        bool hintWant = false, errsWant = false; HudHint hh; HudErrs ee;
        if (bronze) {
            for (int i = 0; i < l.nlog; i++) if (strncmp(l.log[i].txt, "Link lost", 9) && strncmp(l.log[i].txt, "No link", 7)) lgv.log[lgv.nlog++] = l.log[i];   // the strip says these
            l.nlog = 0;
            hintWant = bz.hintOn && bannerStage >= 3 && g_ovShow && gameSeen; errsWant = bz.errsOn && g_ovShow && gameSeen;
            if (hintWant) keepH = bz.hint;
            hh = keepH;
            if (errsWant) keepE = bz.errs;
            ee = keepE;
            hudLife(lh, hintWant, now, hh.a); hudLife(le, errsWant, now, ee.a);
        }
        // draw and place
        LARGE_INTEGER q0; QueryPerformanceCounter(&q0);
        // a panel is painted again only when what it shows changed (hudSigOf)
        // 0.8.0: a panel whose text rolled last time is painted again each time while it rolls
        static uint32_t sb = 0, sp = 0, sl = 0, sr = 0, ssp = 0; static int rb = 0, rp = 0, rl = 0, rr = 0; uint32_t k;
        bool fb = false, fp = false, fl = false, fr = false, fs = false;
        g_hudNow = sty.clock; g_hudMarquee = g_hudMotion;
        if ((k = hudSigOf(spl, sty)) != ssp) { ssp = k; hudDrawSplash(cs, spl, head, mono, logo, sty); fs = true; }
        if ((k = hudSigOf(b, sty)) != sb || rb) { sb = k; g_hudRolling = 0; hudDrawBanner(cb, b, head, mono, logo, sty); rb = g_hudRolling; fb = true; }
        if ((k = hudSigOf(p, sty)) != sp || rp) { sp = k; g_hudRolling = 0; hudDrawPrompt(cp, p, head, mono, logo, sty); rp = g_hudRolling; fp = true; }
        if ((k = hudSigOf(l, sty)) != sl || rl) { sl = k; g_hudRolling = 0; hudDrawLeft(cl, l, head, mono, sty); rl = g_hudRolling; fl = true; }
        if ((k = hudSigOf(r, sty)) != sr || rr) { sr = k; g_hudRolling = 0; hudDrawRight(cr, r, head, mono, sty); rr = g_hudRolling; fr = true; }
        HudPlace pl = hudPlace(gw, gh, cb, cp, cr);
        if (bronze) {
            static uint32_t sh = 0, se = 0, sg = 0; bool fh = false, fe = false, fg = false;
            if ((k = hudSigOf(hh, sty)) != sh) { sh = k; hudDrawHint(ch, hh, head, mono, sty); fh = true; }
            if ((k = hudSigOf(ee, sty)) != se) { se = k; hudDrawErrors(ce, ee, head, mono, sty); fe = true; }
            if ((k = hudSigOf(lgv, sty)) != sg) { sg = k; hudDrawLeft(cg, lgv, head, mono, sty); fg = true; }
            hudPut(win[11], screen, mem, ch, org.x + (int)(gw / 2 - ch.w / 2.f), org.y + (int)(56 * sty.s), fh);
            hudPut(win[12], screen, mem, ce, org.x + (int)(48 * sty.s), org.y + (int)(56 * sty.s), fe);
            hudPut(win[13], screen, mem, cg, org.x + (int)pl.px, org.y + (int)(pl.py + cp.h + 8 * sty.s), fg);
        }
        hudPut(win[0], screen, mem, cb, org.x + (int)pl.bx, org.y + (int)pl.by, fb);
        hudPut(win[1], screen, mem, cp, org.x + (int)pl.px, org.y + (int)pl.py, fp);
        hudPut(win[2], screen, mem, cl, org.x + (int)pl.lx, org.y + (int)pl.ly, fl);
        hudPut(win[3], screen, mem, cr, org.x + (int)pl.rx, org.y + (int)pl.ry, fr);
        hudPut(win[4], screen, mem, cs, org.x + (int)(gw / 2 - cs.w / 2.f), org.y + (int)(gh / 2 - cs.h / 2.f), fs);
        // the chat (0.8.0): bottom left, above the subtitle line; hidden with the rest of the HUD
        HudChat chv; bool chatFade = false;
        bool chatUp = g_chatReady && g_chat.on;
        if (chatUp && !hidden) { chatView(chv, chatBuf, now); for (int i = 0; i < chv.n; i++) if (chatBuf[i].age > 9.9f && chatBuf[i].age < 11.2f) chatFade = true; }
        { static uint32_t sc = 0; bool fc = false; if ((k = hudSigOf(chv, sty)) != sc) { sc = k; if (chatUp && !hidden) hudDrawChat(cc, chv, head, mono, sty); else cc.reset(0, 0); fc = true; }
          hudPut(win[5], screen, mem, cc, org.x + (int)(48 * sty.s), org.y + (int)(gh - 120 * sty.s - cc.h), fc); }
        // 6-2H: the partner marker (their body position from the link) and the test marker (Y)
        bool mkOk = gameOk && g_gameFront;
        bool fakeLive = g_mkFake.on && g_link.state != JL_CONNECTED;
        float dpos[3]; partnerDrawPos(dpos);   // S4: smoothed Packline position when fresh, else the 5-a-second one
        if (fakeLive) { float me3[3], fp[3]; if (pvLiveRead(0, me3) && ownFieldId()) { mkFakePos(me3, fp); memcpy(g_link.partnerPos, fp, sizeof fp); g_link.partnerField = ownFieldId(); g_link.partnerFieldKnown = true; g_link.partnerPosAt = joMs(); } }
        { static bool wasFront = true; if (gameOk && (bool)g_gameFront != wasFront) { wasFront = g_gameFront; logf("marker: %s", wasFront ? "game in front, markers shown" : "game not in front, markers hidden"); } }
        { int mx = 0, my = 0; bool up = !hidden && mkOk && (g_link.running() || fakeLive) && g_link.partnerPosAt && joMs() - g_link.partnerPosAt < 2000 && partnerSameField();
          if (up && mkDraw(cm1, &mx, &my, dpos, fakeLive ? "TEST BOT" : chatPartner(), 0, gw, gh, sty.s, head, mono)) hudPut(win[6], screen, mem, cm1, org.x + mx, org.y + my, true);
          else { cm1.reset(0, 0); hudPut(win[6], screen, mem, cm1, 0, 0, true); }
          bool ut = !hidden && mkOk && g_mk.testOn;
          if (ut && mkDraw(cm2, &mx, &my, g_mk.test, "YOUR PIN", 1, gw, gh, sty.s, head, mono)) hudPut(win[7], screen, mem, cm2, org.x + mx, org.y + my, true);
          else { cm2.reset(0, 0); hudPut(win[7], screen, mem, cm2, 0, 0, true); }
          char pinLabel[40]; snprintf(pinLabel, sizeof pinLabel, "%.12s PIN", chatPartner());
          bool upin = !hidden && mkOk && g_link.running() && g_link.partnerPinOn && g_link.partnerPinAt && joMs() - g_link.partnerPinAt < 3000 && g_link.partnerPinField && g_link.partnerPinField == ownFieldId();
          if (upin && mkDraw(cm3, &mx, &my, g_link.partnerPin, pinLabel, 2, gw, gh, sty.s, head, mono)) hudPut(win[8], screen, mem, cm3, org.x + mx, org.y + my, true);
          else { cm3.reset(0, 0); hudPut(win[8], screen, mem, cm3, 0, 0, true); }
          // 6-2I: Y on the partner's pin goes to the partner, and theirs comes to us: gold for 5 s on both screens
          if (g_mk.pingReq) { g_mk.pingReq = false; g_link.pingOut = true; }
          { static ULONGLONG seen = 0; ULONGLONG pa = g_link.pingInAt; if (pa && pa != seen) { seen = pa; g_mk.goldUntil[1] = now + 5000; logf("marker: the partner highlighted your pin (gold for 5 s)"); } }
          // the compass strip across the top: always shown while the partner's position is fresh and on the same field
          { static bool wasUp = false; bool uc = !hidden && mkOk && (g_link.running() || fakeLive) && g_link.partnerPosAt && joMs() - g_link.partnerPosAt < 2000 && partnerSameField() && splashStage != 1 && bannerStage != 1;
            int cx0 = (int)(gw * .25f), cwid = (int)(gw * .5f);
            if (uc && mkCompass(cc2, dpos, (float)cwid, sty.s, g_hudBacking, mono)) { hudPut(win[9], screen, mem, cc2, org.x + cx0, org.y + (int)(6 * sty.s), true); if (!wasUp) logf("compass: on"); wasUp = true; }
            else { cc2.reset(0, 0); hudPut(win[9], screen, mem, cc2, 0, 0, true); if (wasUp) logf("compass: off"); wasUp = false; } }
          // the faint line along the very bottom: which build, who, when, link, step
          { static ULONGLONG wat = 0; static bool wasW = false; bool uw = g_wmOn && !g_hudHidden && gameOk && g_ovShow;
            if (uw && (now - wat > 1000 || !wasW)) { wat = now; SYSTEMTIME st; GetSystemTime(&st); char lk[40];
                if (g_link.state == JL_CONNECTED) snprintf(lk, sizeof lk, "link %dms", g_link.pingAvg()); else snprintf(lk, sizeof lk, "link %s", g_link.running() ? "waiting" : "off");
                char tx[260]; snprintf(tx, sizeof tx, "JO %s \xC2\xB7 loader %s \xC2\xB7 build %s \xC2\xB7 %.20s \xC2\xB7 %04u-%02u-%02u %02u:%02u:%02uZ \xC2\xB7 %s%s",
                    JO_PROBE, JO_VERSION, g_wmCode, g_link.myName[0] ? g_link.myName : "-", st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond, lk, "");
                if (g_pv.on && g_pv.step >= 0) { size_t L = strlen(tx); snprintf(tx + L, sizeof tx - L, " \xC2\xB7 step %d", g_pv.step + 1); }
                mkWatermark(cw, tx, sty.s, mono); wasW = true;
                hudPut(win[10], screen, mem, cw, org.x + (int)(gw / 2 - cw.w / 2.f), org.y + (int)(gh - cw.h - 2 * sty.s), true); }
            else if (!uw) { cw.reset(0, 0); hudPut(win[10], screen, mem, cw, 0, 0, true); wasW = false; } } }
        { LARGE_INTEGER q1; QueryPerformanceCounter(&q1); drawSec += (double)(q1.QuadPart - q0.QuadPart) / qf.QuadPart; frames++; }
        if (now - costAt >= 60000) { if (frames && (lb.on || lp.on || ll.on || lr.on)) logf("hud: %ld frames in the last minute, %.2f ms each", frames, drawSec * 1000 / frames); frames = 0; drawSec = 0; costAt = now; }
        // how often: fast while anything moves, slow otherwise
        auto busy = [](const HudAnim &a) { return a.t < 1.2f || (a.close >= 0 && a.close < .4f); };
        bool moving = g_hudMotion && (splashStage == 1 || busy(spl.a) || bannerStage == 1 || busy(b.a) || busy(p.a) || p.headAge < .5f || busy(l.a) || busy(r.a));
        for (int i = 0; i < l.nlog; i++) if (l.log[i].age < .5f || (l.log[i].age > 4.9f && l.log[i].age < 6.1f)) moving = true;
        bool gentle = false;   // only the wait pulse or a gauge moves: 10 looks a second are enough
        for (int i = 0; i < l.nrows; i++) { if (l.rows[i].flash >= 0) moving = true; if (l.rows[i].tone == HT_AMBER && ll.on) gentle = true; }
        if (lp.on && p.nbars) gentle = true;
        bool rolling = (rb && lb.on) || (rp && lp.on) || (rl && (ll.on || l.nlog)) || (rr && lr.on) || (chatFade && g_hudMotion);
        if (chatUp && g_chat.open) rolling = true;   // the caret blinks and the text changes as you type
        if (cm1.w || cm2.w || cm3.w || cc2.w) moving = true;   // 6-2H: a marker follows the camera: 60 pictures a second
        Sleep(moving ? 16 : rolling ? 33 : gentle && g_hudMotion ? 100 : 250);   // 0.6.1: 60 pictures a second while something moves; 0.8.0: 30 while text rolls
    }
}

// ---- the worker thread: everything slow happens here, never in DllMain ----
// Display mode (0.0.10): how the game shows itself, so we know why the link window was or was not visible.
// Windows' own "is a Direct3D game in exclusive fullscreen" answer comes from SHQueryUserNotificationState.
static void displayMode(bool force) {
    static char last[200] = "";
    HWND g = gameWindow(); if (!g || IsIconic(g)) return;
    RECT r; GetWindowRect(g, &r);
    if (r.right - r.left < 320 || r.bottom - r.top < 240) return;   // minimised or hidden while alt-tabbed: not a display mode
    HMONITOR m = MonitorFromWindow(g, MONITOR_DEFAULTTONEAREST);
    MONITORINFO mi; mi.cbSize = sizeof mi; GetMonitorInfoW(m, &mi);
    LONG st = GetWindowLongW(g, GWL_STYLE);
    typedef HRESULT (WINAPI *QN)(int *); static QN qn = (QN)GetProcAddress(LoadLibraryW(L"shell32.dll"), "SHQueryUserNotificationState");
    int ns = 0; if (qn) qn(&ns);
    bool covers = r.left <= mi.rcMonitor.left && r.top <= mi.rcMonitor.top && r.right >= mi.rcMonitor.right && r.bottom >= mi.rcMonitor.bottom;
    const char *mode = ns == 3 ? "exclusive fullscreen (Direct3D): the HUD may not show" : covers && !(st & WS_CAPTION) ? "borderless or fullscreen, covering the screen" : "windowed";
    snprintf(g_dispShort, sizeof g_dispShort, "%s", ns == 3 ? "FULLSCREEN" : covers && !(st & WS_CAPTION) ? "BORDERLESS" : "WINDOWED");
    char line[200]; snprintf(line, sizeof line, "%s, game %ldx%ld on a %ldx%ld screen at %u%% scaling", mode, r.right - r.left, r.bottom - r.top,
                             mi.rcMonitor.right - mi.rcMonitor.left, mi.rcMonitor.bottom - mi.rcMonitor.top, monitorDpi(m) * 100 / 96);
    if (force || strcmp(line, last)) { logf("display: %s", line); strcpy(last, line); }
}

// The controller stand-in's buttons (Back + Start starts the routine); 0 when there is no stand-in or no controller
static WORD padButtons() {
    typedef WORD (WINAPI *P)(); static P p = nullptr; static int tried = 0;
    if (!p && tried++ < 3) {
        wchar_t path[MAX_PATH]; GetModuleFileNameW(nullptr, path, MAX_PATH); wchar_t *sl = wcsrchr(path, L'\\'); if (sl) wcscpy(sl + 1, L"xinput1_3.dll");
        HMODULE h = GetModuleHandleW(path); if (h) p = (P)GetProcAddress(h, "JO_Pad");
    }
    return p ? p() : 0;
}
// The controller stand-in (xinput1_3.dll in the game folder) keeps the rhythm counters; read them through JO_Rhythm
static void rhythmTick(const char *why, int secs) {
    static JoRhythm *r = nullptr; static int state = 0;   // 0 not looked, 1 found, 2 absent (said once)
    if (!r && state != 2) {
        wchar_t p[MAX_PATH]; GetModuleFileNameW(nullptr, p, MAX_PATH); wchar_t *sl = wcsrchr(p, L'\\'); if (sl) wcscpy(sl + 1, L"xinput1_3.dll");
        HMODULE h = GetModuleHandleW(p);
        typedef JoRhythm *(WINAPI *G)(); typedef const char *(WINAPI *V)();
        G g = h ? (G)GetProcAddress(h, "JO_Rhythm") : nullptr; V v = h ? (V)GetProcAddress(h, "JO_Version") : nullptr;
        if (g && (r = g())) { state = 1; logf("rhythm: counting through the controller stand-in %s", v ? v() : "?"); }
        else { state = 2; logf("rhythm: %s", !h ? "the controller stand-in (xinput1_3.dll) is not loaded: no rhythm this session"
                                                                  : g ? "switched off ([probe] rhythm=0)" : "an xinput1_3.dll that is not ours is in the game folder: no rhythm"); }
    }
    if (r) rhythmReport(*r, why, secs, logf);
}
static void hudStart() {
    static bool started = false; if (started || !g_ovShow) return; started = true;
    HANDLE ot = CreateThread(nullptr, 0, overlayThread, nullptr, 0, nullptr); if (ot) CloseHandle(ot);
}
static DWORD WINAPI worker(LPVOID) {
    // Probe 6: the first look at the code, as early as we can (before the game has run long)
    p6ReadPlan(g_dir);
    // 0.6.0: the HUD starts at once, so its start-up banner can show the checks below as they finish
    { wchar_t hi[MAX_PATH]; swprintf(hi, MAX_PATH, L"%ls\\jointops.ini", g_dir); hudSettings(hi); p71Settings(hi); hudStart(); }
    p6LoadAddress(); p6Layout("start"); p6Fingerprint("start"); p6MemoryEntropy("start");
    wchar_t exe[MAX_PATH]; GetModuleFileNameW(nullptr, exe, MAX_PATH);
    char ver[64]; fileVersion(exe, ver, sizeof ver);
    logf("game executable: %ls", exe);
    logf("file version: %s", ver);
    char hash[65] = "unknown"; unsigned long long size = 0;
    if (sha256File(exe, hash, &size)) logf("size: %llu bytes, sha256: %s", size, hash);
    else logf("ERROR could not hash the executable (error %lu)", GetLastError());

    wchar_t ini[MAX_PATH]; swprintf(ini, MAX_PATH, L"%ls\\jointops.ini", g_dir);
    wchar_t pin[80] = L""; GetPrivateProfileStringW(L"game", L"sha256", L"", pin, 80, ini);
    g_bootBuild = !pin[0] ? 3 : 1;
    if (!pin[0]) logf("build check: no pinned hash yet (jointops.ini [game] sha256=). Not checked: send this log to the project so the hash of build 1.0.15.4 can be pinned");
    else {
        char p8[80]; WideCharToMultiByte(CP_UTF8, 0, pin, -1, p8, sizeof p8, nullptr, nullptr);
        if (_stricmp(p8, hash) == 0) logf("build check: PASS, matches the pinned build");
        else { g_buildOk = false; g_bootBuild = 2; logf("build check: FAIL, this is not the pinned build (pinned %s). Watching only: the link test (F9) and its window stay off", p8); }
    }

    // Steam: the game loads steam_api64.dll itself; wait up to 120 s for it (R13)
    HMODULE st = nullptr;
    for (int i = 0; i < 240 && !(st = GetModuleHandleW(L"steam_api64.dll")); i++) Sleep(500);
    g_bootSteam = st ? 1 : 2;
    if (!st) { logf("steam: steam_api64.dll not loaded within 120 s"); }
    else {
        wchar_t sp[MAX_PATH]; GetModuleFileNameW(st, sp, MAX_PATH); char sv[64]; fileVersion(sp, sv, sizeof sv);
        logf("steam: steam_api64.dll loaded from %ls, file version %s", sp, sv);
        static const char *names[] = { "SteamAPI_Init", "SteamClient", "SteamAPI_GetHSteamUser", "SteamAPI_GetHSteamPipe", "SteamNetworking",
            "SteamAPI_ISteamClient_GetISteamGenericInterface", "SteamAPI_SteamNetworkingSockets_SteamAPI_v012", "SteamAPI_SteamNetworkingMessages_SteamAPI_v002",
            "SteamAPI_SteamNetworkingUtils_SteamAPI_v004", "SteamInternal_FindOrCreateUserInterface", "SteamInternal_ContextInit" };
        for (const char *n : names) logf("steam: export %-50s %s", n, GetProcAddress(st, n) ? "present" : "absent");
        HMODULE sc = GetModuleHandleW(L"steamclient64.dll");
        if (sc) { wchar_t cp[MAX_PATH]; GetModuleFileNameW(sc, cp, MAX_PATH); logf("steam: steamclient64.dll loaded from %ls", cp); }
        else logf("steam: steamclient64.dll not loaded yet");
    }
    pruneDumps(5);
    logModules();
    p6StartSaveWatch();
    p6ExeFile(exe);
    logPeMap();
    moduleDiff("start"); threadCensus("start"); nameSweep("start"); netShape("start"); memoryLine("start");
    g_prevFilter = SetUnhandledExceptionFilter(unhandled);
    logf("crash handler: the game had %s before ours (ours chains to it)", g_prevFilter ? "its own top-level crash handler" : "no top-level crash handler");
    logf("first stage done. Watching for crashes and debug output; nothing in the game was changed.");
    // heartbeat: shows how long the game ran when it ends without a "game closing" line
    logf("map: loads, memory steps, focus and saves are marked automatically; F10 or Ctrl+Alt+M marks anything odd (a beep confirms); F9 starts the link test; F11 (or Back + Start) the 6-1A routine; F8 the live position");
    {   TIME_ZONE_INFORMATION tz; DWORD k = GetTimeZoneInformation(&tz); LONG bias = -(tz.Bias + (k == TIME_ZONE_ID_DAYLIGHT ? tz.DaylightBias : 0));
        char utc[32]; joUtc(utc, sizeof utc); logf("clock: now %s; this log's times are UTC%+ld:%02ld", utc, bias / 60, labs(bias % 60)); }
    g_link.log = logf; g_link.source = "game"; g_link.version = JO_VERSION;
    { HANDLE lt = CreateThread(nullptr, 0, linkThread, nullptr, 0, nullptr); if (lt) CloseHandle(lt); }
    { wchar_t ini[MAX_PATH]; swprintf(ini, MAX_PATH, L"%ls\\jointops.ini", g_dir); chatStart(ini); }   // 0.8.0
    { wchar_t ini[MAX_PATH]; swprintf(ini, MAX_PATH, L"%ls\\jointops.ini", g_dir); routeScanStart(ini); mgrProbeStart(ini); mgrWatchStart(ini); pkStart(ini); }   // S5a: read only, default off; S4: Packline lane
    bool linkPartner = partnerFromIni() != 0;
    static bool ovStarted = false;
    auto startOverlay = [&]() { if (ovStarted) return; ovStarted = true; hudStart(); };   // 0.6.0: the HUD is already up (unless show=0)
    if (linkPartner && g_buildOk) startOverlay();
    // One loop, ticking every 100 ms: the tester's marker key, threads and modules every 10 s, memory and the
    // heartbeat every minute, the Steam probe once, 30 s after Steam is up.
    HMODULE steam = GetModuleHandleW(L"steam_api64.dll");
    typedef int (*GH)(); GH pipe = steam ? (GH)GetProcAddress(steam, "SteamAPI_GetHSteamPipe") : nullptr;
    bool steamUp = !pipe, warmed = false; DWORD steamUpTick = 0; int marks = 0; bool keyWasDown = false;
    for (DWORD tick = 1;; tick++) {
        Sleep(100);
        // Keys count only while the game is in front: F9 typed in Discord or a browser does nothing (0.0.10)
        DWORD fgPid = 0; HWND fg = GetForegroundWindow(); if (fg) GetWindowThreadProcessId(fg, &fgPid);
        bool front = fgPid == GetCurrentProcessId();
        bool down = front && (((GetAsyncKeyState(VK_CONTROL) & 0x8000) && (GetAsyncKeyState(VK_MENU) & 0x8000) && (GetAsyncKeyState('M') & 0x8000))
                    || ((GetAsyncKeyState(VK_F10) & 0x8000) && !(GetAsyncKeyState(VK_CONTROL) & 0x8000) && !(GetAsyncKeyState(VK_MENU) & 0x8000)));   // 7-1B: Ctrl+Alt+F10 is the Linux terminal switch, not a mark
        if (front && (GetAsyncKeyState(VK_CONTROL) & 0x8000) && (GetAsyncKeyState(VK_MENU) & 0x8000)) for (int fn = 1; fn <= 12; fn++) if (GetAsyncKeyState(VK_F1 + fn - 1) & 0x8000) { g_comboAt = GetTickCount64(); g_comboFn = fn; }
        if (down && !keyWasDown) {
            logf("MARK %d (tester)", ++marks);
            if (g_ovSound) PlaySoundW((LPCWSTR)jo_snd_marker, nullptr, SND_MEMORY | SND_ASYNC | SND_NODEFAULT);   // audible confirmation
            hudEvent(HT_WHITE, "Analysis marker %d dropped", marks);
            threadCensus("mark"); nameSweep("mark"); moduleDiff("mark"); netShape("mark"); memoryLine("mark");
            p6Fingerprint("mark"); p6Layout("mark"); p6RuntimeCode("mark"); p6Busy("mark");
        }
        keyWasDown = down;
        static bool f9Was = false; bool f9 = front && (GetAsyncKeyState(VK_F9) & 0x8000) != 0;
        if (f9 && !f9Was) {
            uint64 partner = partnerFromIni();                // read again on every F9: the Workbench may have set it since
            startOverlay();
            if (!g_buildOk) { logf("link: F9 ignored: this is not the pinned game build"); notice("WRONG GAME BUILD", "the link test only runs on MGSV 1.0.15.4", tick); sound(3); }
            else if (!partner) { g_link.log("link: no partner set (Workbench > Partner Steam ID). Nothing sent"); notice("NO PARTNER SET", "set it in the Workbench, then F9 again", tick); sound(3); }
            else if (g_link.running()) { logf("link: F9: cancelled by the tester"); g_linkCancel = true; notice("LINK CANCELLED", "F9 starts it again", tick); play(jo_snd_shutdown); }   // 0.6.1
            else if (g_link.begin(steam, partner, 90000)) linkStatusFile();
            else { notice("NOT READY", "Steam is still starting: try F9 again in a moment", tick); sound(3); }
        }
        f9Was = f9;
        if (tick % 10 == 0) autoMarkers(tick);
        InterlockedExchange(&g_linkTick, (LONG)tick);
        // After the first 2 minutes the census runs every 30 s instead of 10 s: fewer lines, same picture
        if (tick % (tick < 1200 ? 100 : 300) == 0) { threadCensus(tick < 1200 ? "10 s" : "30 s"); moduleDiff(tick < 1200 ? "10 s" : "30 s"); netShape(tick < 1200 ? "10 s" : "30 s"); }
        if (tick % 100 == 0 || (!g_dispShort[0] && tick % 10 == 0)) displayMode(false);   // every second until the HUD knows the display mode
        // F7 (hud_hide_key): hide or show the HUD
        static bool f7Was = false; bool f7 = front && (GetAsyncKeyState(g_hudHideVk) & 0x8000) != 0;
        if (f7 && !f7Was) { g_hudHidden = !g_hudHidden; logf("hud: %s (%s)", g_hudHidden ? "hidden" : "shown", g_hudHideName); play(g_hudHidden ? jo_snd_shutdown : jo_snd_boot); }
        f7Was = f7;
        // F6 (0.6.1): reset the in-game tests: the routine, the watch, the verdicts, the live position and a running link test
        static bool f6Was = false; bool f6 = front && (GetAsyncKeyState(VK_F6) & 0x8000) != 0;
        if (f6 && !f6Was) {
            wwStop(); pfStop(); pvReset(); if (g_pl.obj) { g_pvLiveRva = plField(); for (int k = 0; k < 3; k++) g_pvLive[0][k] = g_pl.obj + g_pl.off + 4 * k; g_pvLiveN = 1; }   // the player object stays known
            if (g_link.running()) g_linkCancel = true;
            InterlockedExchange(&g_noticeUntil, 0);
            logf("reset (F6): routine, watch, verdicts, live position and link test cleared");
            hudEvent(HT_AMBER, "Tests reset \xC2\xB7 F11 starts again"); play(jo_snd_shutdown);
        }
        f6Was = f6;
        // Probe 6, on the plan's timers (probe-plan.ini): the controller rhythm, busy threads, runtime code, the code
        // fingerprint at set moments and then regularly, and after every save; memory entropy once after a minute
        DWORD sec = tick / 10;
        if (tick % 10 == 0) {
            char w[24]; snprintf(w, sizeof w, "%lu s", (unsigned long)sec);
            if (sec % g_p6T.rhythm == 0) rhythmTick(w, g_p6T.rhythm);
            if (sec % g_p6T.busy == 0) p6Busy(w);
            if (sec % g_p6T.runtime == 0) { p6RuntimeCode(w); p6Layout(w); }
            bool at = false; for (int a : g_p6T.fpAt) if ((DWORD)a == sec) at = true;
            if (at || (sec && sec % g_p6T.fpEvery == 0)) p6Fingerprint(w);
            if (sec == 60) p6MemoryEntropy(w);
        }
        if (p6SaveFlush()) p6Fingerprint("save");
        // F11 (or Back + Start held 2 s on a controller): the 6-1A routine; F11 during an optional step skips it
        static bool f11Was = false; bool f11 = front && (GetAsyncKeyState(VK_F11) & 0x8000) != 0;
        static ULONGLONG padSince = 0; WORD pad = padButtons();
        bool padStart = false;
        if ((pad & 0x0030) == 0x0030) { if (!padSince) padSince = GetTickCount64(); else if (GetTickCount64() - padSince >= 2000) { padStart = true; padSince = ~0ULL >> 1; } } else padSince = 0;
        if ((f11 && !f11Was) || padStart) {
            if (g_pv.on) pvSkip();
            else if (g_ww.phase) {}   // the writer watch finishes first
            else { startOverlay(); g_pvLiveShow = 0; pvStart(); if (g_pv.on) hudEvent(HT_WHITE, "Probe %s started", g_p6Name); if (g_ovSound) PlaySoundW((LPCWSTR)jo_snd_step, nullptr, SND_MEMORY | SND_ASYNC | SND_NODEFAULT); }
        }
        f11Was = f11;
        int pv = pvTick(front);
        if (pv == 3) plScanVerdict();   // 6-2E: the object scan's verdict, with the routine's
        if (pv && g_ovSound) PlaySoundW((LPCWSTR)(pv == 2 ? jo_snd_redo : pv == 3 ? jo_snd_complete : jo_snd_step), nullptr, SND_MEMORY | SND_ASYNC | SND_NODEFAULT);
        if (pv == 1 && g_pv.step >= 0) hudEvent(HT_AMBER, "Step %d: %s", g_pv.step + 1, kPv[g_pv.step].detail);
        else if (pv == 2) hudEvent(HT_RED, "Again from step %d", g_pv.step + 1);
        else if (pv == 3) hudEvent(HT_AMBER, "Routine complete \xC2\xB7 verdicts in");
        if (pv == 3 && g_pvLiveN) {
            // a position was found: share it with a linked partner and keep the next link open 10 minutes for the same-spot check
            g_link.posFn = [](float o[3]) { return pvLiveRead(0, o); }; g_link.pinFn = [](float o[3]) { if (!g_mk.testOn) return false; memcpy(o, g_mk.test, 12); return true; }; if (g_link.keepMs < 600000) g_link.keepMs = 600000; g_link.posField = ownFieldId(); plApply();   // 6-2D: the player object wins over the routine's field
            // 6-2A: watch who writes and reads the position's first float, then say it was found
            wwStart(g_pvLive[0][0]);
            if (!g_ww.phase) notice("POSITION FOUND", "F8 shows it live \xC2\xB7 F9 to meet your partner", tick, true);
        }
        else if (pv == 3) wwStartCode(true);   // 6-2B: no position, but the game's position code can still be watched
        { static bool wwWas = false, busyWas = false; static int phaseWas = 0; bool wwOn = wwTick();
          if (g_ww.busy && !busyWas) { hudEvent(HT_AMBER, "Watch stopped early: too busy"); play(jo_snd_warning); }
          busyWas = g_ww.busy;
          if (phaseWas == 1 && g_ww.phase != 1) hudEvent(HT_AMBER, "Writer phase done \xC2\xB7 %ld hits", (long)g_wwPhaseHits);
          if (phaseWas == 2 && g_ww.phase != 2) hudEvent(HT_AMBER, "Reader phase done \xC2\xB7 %ld hits", (long)g_wwPhaseHits);
          static bool quietWas = false; static int findsWas = 0;
          if (wwWas && !wwOn && quietWas) {
              // 6-2C: a quiet find of the player object (after the first load, or after a load moved it)
              if (g_pl.finds != findsWas) hudEvent(HT_GREEN, "Player object %s", findsWas ? "found again" : "found");
          } else if (wwWas && !wwOn) {
              if (g_ww.taken == 0) { hudEvent(HT_RED, "Processor watch was not taken"); play(jo_snd_failed); }
              else {
                  if (phaseWas == 3) hudEvent(g_wwPhaseHits ? HT_GREEN : HT_AMBER, "Code watch done \xC2\xB7 %ld runs", (long)g_wwPhaseHits);
                  if (g_pl.obj && g_pl.faceOff) { pfStart(); play(jo_snd_step); }   // 6-2C: then the facing check
                  else if (g_pvLiveN) { notice("POSITION FOUND", "F8 shows it live \xC2\xB7 F9 to meet your partner", tick, true); if (g_ovSound) PlaySoundW((LPCWSTR)jo_snd_connected, nullptr, SND_MEMORY | SND_ASYNC | SND_NODEFAULT); }
                  else notice("NO POSITION FOUND", "the report still helps: send it", tick, true);
              }
          }
          if (!wwWas && wwOn) findsWas = g_pl.finds;
          wwWas = wwOn; phaseWas = g_ww.phase; quietWas = g_ww.quiet; }
        // 6-2C: the facing check, and keeping the player object
        { static bool pfWas = false; bool pfOn = pfTick();
          if (pfWas && !pfOn && !g_pf.on && g_pl.obj) {
              hudEvent(g_pvRes[PR_FACING] > 0 ? HT_GREEN : HT_AMBER, "Facing %s", g_pvRes[PR_FACING] > 0 ? "follows Snake" : "not confirmed");
              notice("POSITION FOUND", "from the player object \xC2\xB7 F8 live \xC2\xB7 F9 partner", tick, true);
              if (g_ovSound) PlaySoundW((LPCWSTR)jo_snd_connected, nullptr, SND_MEMORY | SND_ASYNC | SND_NODEFAULT);
          }
          pfWas = pfOn; }
        LARGE_INTEGER p7q0; QueryPerformanceCounter(&p7q0);   // 7: the cost of our own work in this loop
        plTick(g_loadEnds);
        plScanSample();   // 6-2E
        plTraceSample(g_dir);   // 6-2G
        mkKeys(front, g_chatReady && g_chat.on && g_chat.open);   // 6-2H
        p7Tick(front, g_dir);   // 7
        p71Tick(front, g_dir, tick);   // 7-1A
        { LARGE_INTEGER q1, fq; QueryPerformanceCounter(&q1); QueryPerformanceFrequency(&fq); p7OverheadNote((double)(q1.QuadPart - p7q0.QuadPart) * 1e6 / (double)fq.QuadPart); }
        // F8: the live position view, cycling through the candidates
        static bool f8Was = false; bool f8 = front && (GetAsyncKeyState(VK_F8) & 0x8000) != 0;
        if (f8 && !f8Was) {
            if (!g_pvLiveN) { notice("NO POSITION YET", "run the F11 routine first", tick); sound(3); }
            else { startOverlay(); g_pvLiveShow = g_pvLiveShow >= g_pvLiveN ? 0 : g_pvLiveShow + 1; }
        }
        f8Was = f8;
        // the same-spot check: log how close the partner came, and the moment they stood together
        if (tick % 10 == 0 && g_link.partnerPosAt && joMs() - g_link.partnerPosAt < 2000) {
            static float closest = 1e30f; static bool together = false; float me[3];
            static uint32_t fieldLogged = 0xFFFFFFFFu; static int knownLogged = -1;
            // 6-2B: say once which fields the two PCs use; log both raw positions every 30 s either way, so the
            // reports can be compared later even when the fields differ
            uint32_t pf = g_link.partnerFieldKnown ? g_link.partnerField : 0xFFFFFFFEu;
            static uint32_t ownLogged = 0xFFFFFFFFu;
            if (pf != fieldLogged || (int)g_link.partnerFieldKnown != knownLogged || ownFieldId() != ownLogged) {
                fieldLogged = pf; knownLogged = g_link.partnerFieldKnown; ownLogged = ownFieldId();
                char mine[40], theirs[40];
                auto name = [](char *o, size_t n, uint32_t f) {   // 6-2C: bit 30 = the player object, at this offset
                    if (!f) snprintf(o, n, "a heap object"); else if (f & 0x40000000u) snprintf(o, n, "the player object +0x%x", f & 0xffffu); else snprintf(o, n, "+0x%x", f); };
                name(mine, sizeof mine, ownFieldId());
                if (!g_link.partnerFieldKnown) snprintf(theirs, sizeof theirs, "not sent (older loader)"); else name(theirs, sizeof theirs, g_link.partnerField);
                logf("probe6: partner field: yours %s, partner's %s: %s", mine, theirs, partnerSameField() ? "the same field, distance counts" : "different fields, no distance");
                if (!partnerSameField()) hudEvent(HT_AMBER, "Partner found a different field");
                else hudEvent(HT_GREEN, "Same field as your partner \xC2\xB7 distance on");
            }
            if (tick % 300 == 0 && pvLiveRead(0, me)) logf("probe6: positions: you (%.2f, %.2f, %.2f), partner (%.2f, %.2f, %.2f)", me[0], me[1], me[2], g_link.partnerPos[0], g_link.partnerPos[1], g_link.partnerPos[2]);
            if (partnerSameField() && pvLiveRead(0, me)) {
                float d = sqrtf(powf(me[0] - g_link.partnerPos[0], 2) + powf(me[1] - g_link.partnerPos[1], 2) + powf(me[2] - g_link.partnerPos[2], 2));
                if (d < closest) closest = d;
                if (d < 1.5f && !together) {
                    together = true;
                    hudEvent(HT_GREEN, "Same spot: partner %.1f away", d);
                    logf("probe6: verdict same spot: partner %.2f away; you (%.2f, %.2f, %.2f), partner (%.2f, %.2f, %.2f)", d, me[0], me[1], me[2], g_link.partnerPos[0], g_link.partnerPos[1], g_link.partnerPos[2]);
                    if (g_ovSound) sound(2);
                }
                if (tick % 100 == 0) logf("probe6: partner distance now %.1f, closest %.1f", d, closest);
            }
        }
        if (tick % 300 == 0) nameSweep("30 s");
        if (tick % 600 == 0) { memoryLine("1 min"); logf("alive: %lu min, %ld faults, %ld debug lines, %d marks", tick / 600, g_faults, g_dbgLines, marks); }
        if (!steamUp && pipe() != 0) { steamUp = true; steamUpTick = tick; logf("steam: Steam API is up (pipe %d)", pipe()); }
        // Testers with a partner set: start Steam's relay access so F9 does not wait for it, but only once the game
        // has settled (60 s after Steam is up). In test run 9, under Proton, asking Steam for the relay status 5 s
        // after start crashed the game inside Proton's Steam bridge (lsteamclient.dll, address 0xbeef); the same calls
        // a minute in were fine. The relay status is no longer polled while idle; F9 checks it once (0.0.11).
        if (linkPartner && steamUp && !warmed && tick - steamUpTick >= 600 && g_link.state == JL_IDLE) {
            warmed = true;
            if (g_link.bind(steam)) { char me[24]; joMaskId(g_link.me, me, sizeof me); logf("link: you are %s; warming up Steam's relays for F9", me); g_link.warmRelays(); }
        }
        // Automatic link (0.1.0, on unless [link] auto=0): 10 s after the warm-up the loader starts looking for the
        // partner by itself and keeps looking for 5 minutes, so nobody has to press F9 at the same moment. Once.
        static bool autoDone = false;
        if (!autoDone && warmed && g_autoLink && g_buildOk && tick - steamUpTick >= 700 && g_link.state == JL_IDLE) {
            autoDone = true;
            uint64 partner = partnerFromIni();
            if (partner) { logf("link: starting by itself (automatic link; [link] auto=0 in jointops.ini turns it off)"); startOverlay(); g_link.begin(steam, partner, 300000); }
        }
    }
    return 0;
}

BOOL WINAPI DllMain(HINSTANCE h, DWORD why, LPVOID) {
    if (why == DLL_PROCESS_ATTACH) {
        g_self = h; DisableThreadLibraryCalls(h);
        // Only The Phantom Pain. MGO (mgsvmgo.exe) lives in the same folder and loads this DLL too: there we stay
        // dormant, a plain pass-through to the system dinput8.dll with no log, no handlers and no dumps, so nothing
        // of ours runs in Konami's online game (HP-POL-003). Found in test run 4.
        {
            wchar_t self[MAX_PATH]; GetModuleFileNameW(nullptr, self, MAX_PATH);
            const wchar_t *base = wcsrchr(self, L'\\'); base = base ? base + 1 : self;
            if (_wcsicmp(base, L"mgsvtpp.exe") != 0) return TRUE;
        }
        InitializeCriticalSection(&g_logLock); InitializeCriticalSection(&g_hudLock); InitializeCriticalSection(&g_chatLock);
        wchar_t exe[MAX_PATH]; GetModuleFileNameW(nullptr, exe, MAX_PATH);
        wchar_t *slash = wcsrchr(exe, L'\\'); if (slash) *slash = 0;
        swprintf(g_dir, MAX_PATH, L"%ls\\JointOps", exe);
        CreateDirectoryW(g_dir, nullptr);
        // keep the previous session's log: a crash on exit is written there, and the next start must not erase it
        wchar_t lp[MAX_PATH], pp[MAX_PATH];
        swprintf(lp, MAX_PATH, L"%ls\\jointops.log", g_dir); swprintf(pp, MAX_PATH, L"%ls\\jointops.previous.log", g_dir);
        MoveFileExW(lp, pp, MOVEFILE_REPLACE_EXISTING);
        g_log = _wfopen(lp, L"w");
        { wchar_t jp[MAX_PATH]; swprintf(jp, MAX_PATH, L"%ls\\jointops-joint.log", g_dir);
          WIN32_FILE_ATTRIBUTE_DATA fa; if (GetFileAttributesExW(jp, GetFileExInfoStandard, &fa) && fa.nFileSizeLow > (1200u << 10)) DeleteFileW(jp);   // keeps itself small
          g_logJ = _wfopen(jp, L"a"); if (g_logJ && GetFileAttributesExW(jp, GetFileExInfoStandard, &fa)) g_logJBytes = fa.nFileSizeLow;
          if (g_logJ) { fprintf(g_logJ, "---- session start, loader %s\n", JO_VERSION); fflush(g_logJ); } }
        logf("Joint Operations loader %s started (pid %lu)", JO_VERSION, GetCurrentProcessId());
        // Wine/Proton sets this export in ntdll; log it so Proton runs are easy to tell apart
        typedef const char *(*WV)(); WV wv = (WV)GetProcAddress(GetModuleHandleW(L"ntdll.dll"), "wine_get_version");
        logf("platform: %s%s", wv ? "Wine/Proton " : "Windows", wv ? wv() : "");
        wchar_t dp[MAX_PATH], dpp[MAX_PATH];
        swprintf(dp, MAX_PATH, L"%ls\\jointops-debug.log", g_dir); swprintf(dpp, MAX_PATH, L"%ls\\jointops-debug.previous.log", g_dir);
        MoveFileExW(dp, dpp, MOVEFILE_REPLACE_EXISTING);
        g_dbg = _wfopen(dp, L"w");
        g_dumpReq = CreateEventW(nullptr, FALSE, FALSE, nullptr); g_dumpDone = CreateEventW(nullptr, TRUE, FALSE, nullptr);
        { HANDLE d = CreateThread(nullptr, 512 * 1024, dumpThread, nullptr, 0, nullptr); if (d) CloseHandle(d); }
        AddVectoredExceptionHandler(1, watch);
        { wchar_t hini[MAX_PATH]; swprintf(hini, MAX_PATH, L"%ls\\jointops.ini", g_dir); hooksStart(hini); }   // before the game runs its own code; off unless [hooks] observe=1
        HANDLE t = CreateThread(nullptr, 0, worker, nullptr, 0, nullptr); if (t) CloseHandle(t);
    } else if (why == DLL_PROCESS_DETACH) {
        if (g_link.running()) {                             // the game closed during a link test: say so, for the Workbench too
            logf("link: the game closed during the test");
            g_link.state = JL_DONE_FAIL; snprintf(g_link.reason, sizeof g_link.reason, "the game closed during the test"); linkStatusFile();
        }
        if (g_log) { chatCounts(); logf("game closing (%ld faults seen, %ld debug lines)", g_faults, g_dbgLines); fclose(g_log); g_log = nullptr; }
        if (g_dbg) { fclose(g_dbg); g_dbg = nullptr; }
    }
    return TRUE;
}
