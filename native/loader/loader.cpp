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
// Steam networking declarations from Valve's open-source GameNetworkingSockets (BSD-3, third_party/gns),
// which mirror Steam's own interfaces. Declarations only: no Steamworks files, no Steam DLL shipped.
#define VALVE_CALLBACK_PACK_LARGE
#include "third_party/gns/steam/isteamnetworkingmessages.h"
static_assert(sizeof(SteamNetworkingIdentity) == 136, "identity layout");
#include <string>
#include <cstdio>
#include <cstdarg>
#include <cwchar>

#define JO_VERSION "0.0.8"

static HMODULE g_self = nullptr, g_real = nullptr;
static wchar_t g_dir[MAX_PATH];     // JointOps folder next to the executable
static CRITICAL_SECTION g_logLock;
static FILE *g_log = nullptr;

static void logf(const char *fmt, ...) {
    if (!g_log) return;
    EnterCriticalSection(&g_logLock);
    SYSTEMTIME t; GetLocalTime(&t);
    fprintf(g_log, "%04u-%02u-%02u %02u:%02u:%02u.%03u  ", t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute, t.wSecond, t.wMilliseconds);
    va_list a; va_start(a, fmt); vfprintf(g_log, fmt, a); va_end(a);
    fputc('\n', g_log); fflush(g_log);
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
static void writeDump(EXCEPTION_POINTERS *ep, const wchar_t *kind) {
    SYSTEMTIME s; GetLocalTime(&s);
    wchar_t p[MAX_PATH]; swprintf(p, MAX_PATH, L"%ls\\%ls-%04u%02u%02u-%02u%02u%02u.dmp", g_dir, kind, s.wYear, s.wMonth, s.wDay, s.wHour, s.wMinute, s.wSecond);
    HANDLE f = CreateFileW(p, GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (f == INVALID_HANDLE_VALUE) { logf("crash: could not create the dump file (error %lu)", GetLastError()); return; }
    MINIDUMP_EXCEPTION_INFORMATION mi; mi.ThreadId = GetCurrentThreadId(); mi.ExceptionPointers = ep; mi.ClientPointers = FALSE;
    BOOL ok = MiniDumpWriteDump(GetCurrentProcess(), GetCurrentProcessId(), f, (MINIDUMP_TYPE)(MiniDumpWithThreadInfo | MiniDumpWithIndirectlyReferencedMemory | MiniDumpScanMemory), &mi, nullptr, nullptr);
    CloseHandle(f);
    logf("crash: minidump %s: %ls", ok ? "written" : "FAILED", p);
}
static void stackWalk(CONTEXT *ctx) {
    CONTEXT c = *ctx; STACKFRAME64 sf; ZeroMemory(&sf, sizeof sf);
    sf.AddrPC.Offset = c.Rip; sf.AddrPC.Mode = AddrModeFlat;
    sf.AddrFrame.Offset = c.Rbp; sf.AddrFrame.Mode = AddrModeFlat;
    sf.AddrStack.Offset = c.Rsp; sf.AddrStack.Mode = AddrModeFlat;
    HANDLE pr = GetCurrentProcess(), th = GetCurrentThread();
    static bool symInit = false; if (!symInit) { SymInitialize(pr, nullptr, TRUE); symInit = true; }
    for (int i = 0; i < 32; i++) {
        if (!StackWalk64(IMAGE_FILE_MACHINE_AMD64, pr, th, &sf, &c, nullptr, SymFunctionTableAccess64, SymGetModuleBase64, nullptr) || !sf.AddrPC.Offset) break;
        char w[MAX_PATH + 40]; where((void *)sf.AddrPC.Offset, w, sizeof w);
        logf("crash:   #%02d %s", i, w);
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
    char w[MAX_PATH + 40]; where(ep->ExceptionRecord->ExceptionAddress, w, sizeof w);
    CONTEXT *c = ep->ContextRecord;
    logf("crash: fault %ld: code 0x%08lx at %s, thread %lu (first chance: the game may still handle it)", n, code, w, GetCurrentThreadId());
    if (code == EXCEPTION_ACCESS_VIOLATION && ep->ExceptionRecord->NumberParameters >= 2)
        logf("crash:   %s address 0x%llx", ep->ExceptionRecord->ExceptionInformation[0] == 0 ? "reading" : ep->ExceptionRecord->ExceptionInformation[0] == 1 ? "writing" : "executing", (unsigned long long)ep->ExceptionRecord->ExceptionInformation[1]);
    logf("crash:   rax=%llx rbx=%llx rcx=%llx rdx=%llx rsi=%llx rdi=%llx", c->Rax, c->Rbx, c->Rcx, c->Rdx, c->Rsi, c->Rdi);
    logf("crash:   r8=%llx r9=%llx rsp=%llx rbp=%llx rip=%llx", c->R8, c->R9, c->Rsp, c->Rbp, c->Rip);
    if (code != EXCEPTION_STACK_OVERFLOW) stackWalk(c);
    if (n == 1 && code != EXCEPTION_STACK_OVERFLOW) writeDump(ep, L"fault");   // first chance: may be handled
    return EXCEPTION_CONTINUE_SEARCH;                            // the game handles it (or crashes) exactly as before
}
// Called only when nothing in the game handled the exception: the game is about to close. Chains to any
// filter the game installed before ours, so its own crash handling still runs.
static LPTOP_LEVEL_EXCEPTION_FILTER g_prevFilter = nullptr;
static LONG WINAPI unhandled(EXCEPTION_POINTERS *ep) {
    char w[MAX_PATH + 40]; where(ep->ExceptionRecord->ExceptionAddress, w, sizeof w);
    logf("crash: UNHANDLED exception 0x%08lx at %s, thread %lu: the game is closing because of it", ep->ExceptionRecord->ExceptionCode, w, GetCurrentThreadId());
    if (ep->ExceptionRecord->ExceptionCode != EXCEPTION_STACK_OVERFLOW) { stackWalk(ep->ContextRecord); writeDump(ep, L"crash"); }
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

// ---- automatic markers (Probe 5): loads, memory steps and focus, from Windows' own counters ----
static int g_loads = 0;
static void autoMarkers(DWORD tick) {
    static ULONGLONG lastRead = 0; static SIZE_T lastWs = 0, ws5 = 0; static bool loading = false;
    static int hot = 0, cold = 0; static DWORD loadStart = 0; static ULONGLONG loadBytes = 0; static int focus = -1;
    IO_COUNTERS io; PROCESS_MEMORY_COUNTERS pm; pm.cb = sizeof pm;
    if (!GetProcessIoCounters(GetCurrentProcess(), &io) || !GetProcessMemoryInfo(GetCurrentProcess(), &pm, sizeof pm)) return;
    ULONGLONG rd = lastRead ? io.ReadTransferCount - lastRead : 0; lastRead = io.ReadTransferCount;
    long long dws = lastWs ? (long long)pm.WorkingSetSize - (long long)lastWs : 0; lastWs = pm.WorkingSetSize;
    double mbRead = rd / 1048576.0, mbGrow = dws / 1048576.0;
    bool busy = mbRead >= 40 || mbGrow >= 60;            // a loading screen reads hard or fills memory fast
    hot = busy ? hot + 1 : 0; cold = (mbRead < 5 && mbGrow < 10) ? cold + 1 : 0;
    if (!loading && hot >= 2) { loading = true; loadStart = tick; loadBytes = 0; logf("LOAD %d start (auto)", ++g_loads); }
    if (loading) {
        loadBytes += rd;
        if (cold >= 3) { loading = false;
            logf("LOAD %d end (auto): %.0f s, %llu MB read, working set %llu MB", g_loads, (tick - loadStart) / 10.0, loadBytes >> 20, (unsigned long long)pm.WorkingSetSize >> 20); }
    }
    if (tick % 50 == 0) {                                   // every 5 s
        if (ws5) { long long d = ((long long)pm.WorkingSetSize - (long long)ws5) >> 20; if (d >= 200 || d <= -200) logf("memory step %+lld MB in 5 s (auto)", d); }
        ws5 = pm.WorkingSetSize;
    }
    DWORD pid = 0; HWND fg = GetForegroundWindow(); if (fg) GetWindowThreadProcessId(fg, &pid);
    int f = pid == GetCurrentProcessId();
    if (f != focus) { if (focus != -1) logf("focus: game %s (auto)", f ? "in front" : "in the background"); focus = f; }
}

// ---- handshake (Probe 5): two testers' games exchange small test messages through Steam ----
// Runs only when the tester set a partner in the Workbench and presses F9; for 60 s; only our own text, only to and
// from that one partner. Steam IDs are written masked; no IP address is ever written.
static void maskId(uint64 id, char *out, size_t n) { snprintf(out, n, "7656...%04llu", (unsigned long long)(id % 10000)); }
static double nowUs() { static LARGE_INTEGER f = {}; if (!f.QuadPart) QueryPerformanceFrequency(&f); LARGE_INTEGER c; QueryPerformanceCounter(&c); return c.QuadPart * 1e6 / f.QuadPart; }
struct Handshake {
    ISteamNetworkingMessages *m = nullptr; SteamNetworkingIdentity peer; uint64 partner = 0;
    bool active = false; DWORD start = 0; int seq = 0, sent = 0, sendFail = 0, hellosIn = 0, echoesIn = 0, ignored = 0;
    double rttMin = 1e12, rttMax = 0, rttSum = 0;
};
static Handshake g_hs;
static uint64 partnerFromIni() {
    wchar_t ini[MAX_PATH]; swprintf(ini, MAX_PATH, L"%ls\\jointops.ini", g_dir);
    wchar_t v[40] = L""; GetPrivateProfileStringW(L"handshake", L"partner", L"", v, 40, ini);
    uint64 id = _wcstoui64(v, nullptr, 10);
    return (id > 76561190000000000ULL && id < 76561299999999999ULL) ? id : 0;
}
static void handshakeStart(HMODULE steam) {
    if (g_hs.active) { logf("handshake: already running"); return; }
    g_hs.partner = partnerFromIni();
    if (!g_hs.partner) { logf("handshake: no partner set (Workbench > Partner Steam ID). Nothing sent"); return; }
    typedef void *(*SC)(); typedef int (*GH)(); typedef void *(*GGI)(intptr_t, int, int, const char *);
    SC sc = steam ? (SC)GetProcAddress(steam, "SteamClient") : nullptr; GH gu = steam ? (GH)GetProcAddress(steam, "SteamAPI_GetHSteamUser") : nullptr;
    GH gp = steam ? (GH)GetProcAddress(steam, "SteamAPI_GetHSteamPipe") : nullptr; GGI gi = steam ? (GGI)GetProcAddress(steam, "SteamAPI_ISteamClient_GetISteamGenericInterface") : nullptr;
    if (!sc || !gu || !gp || !gi || !gp() || !gu()) { logf("handshake: Steam is not ready yet; press F9 again in a moment"); return; }
    g_hs.m = (ISteamNetworkingMessages *)gi((intptr_t)sc(), gu(), gp(), STEAMNETWORKINGMESSAGES_INTERFACE_VERSION);
    if (!g_hs.m) { logf("handshake: Steam did not provide %s", STEAMNETWORKINGMESSAGES_INTERFACE_VERSION); return; }
    g_hs.peer.Clear(); g_hs.peer.SetSteamID64(g_hs.partner);
    g_hs.m->AcceptSessionWithUser(g_hs.peer);
    char p[32]; maskId(g_hs.partner, p, sizeof p);
    g_hs.active = true; g_hs.start = 0; g_hs.seq = g_hs.sent = g_hs.sendFail = g_hs.hellosIn = g_hs.echoesIn = g_hs.ignored = 0;
    g_hs.rttMin = 1e12; g_hs.rttMax = g_hs.rttSum = 0;
    logf("handshake: started with partner %s for 60 s (channel 7, reliable)", p);
}
static void handshakeConn(const char *why) {
    SteamNetConnectionInfo_t info; SteamNetConnectionRealTimeStatus_t st; memset(&info, 0, sizeof info); memset(&st, 0, sizeof st);
    ESteamNetworkingConnectionState s = g_hs.m->GetSessionConnectionInfo(g_hs.peer, &info, &st);
    char pop[8] = "-"; SteamNetworkingPOPID r = info.m_idPOPRelay;
    if (r) { pop[0] = (char)(r >> 16); pop[1] = (char)(r >> 8); pop[2] = (char)r; pop[3] = (r >> 24) ? (char)(r >> 24) : 0; pop[4] = 0; }
    logf("handshake (%s): state %d, ping %d ms, quality local %.2f remote %.2f, %s%s%s", why, (int)s, st.m_nPing, st.m_flConnectionQualityLocal,
         st.m_flConnectionQualityRemote, (info.m_nFlags & k_nSteamNetworkConnectionInfoFlags_Relayed) ? "relayed via Steam (relay " : "direct",
         (info.m_nFlags & k_nSteamNetworkConnectionInfoFlags_Relayed) ? pop : "", (info.m_nFlags & k_nSteamNetworkConnectionInfoFlags_Relayed) ? ")" : "");
}
static void handshakeTick(DWORD tick) {
    if (!g_hs.active) return;
    if (!g_hs.start) g_hs.start = tick;
    DWORD age = tick - g_hs.start;
    char buf[96];
    if (age % 20 == 0 && age < 600) {                      // a hello every 2 s
        int n = snprintf(buf, sizeof buf, "JO5 HELLO %d %.0f " JO_VERSION, ++g_hs.seq, nowUs());
        EResult r = g_hs.m->SendMessageToUser(g_hs.peer, buf, (uint32)n + 1, k_nSteamNetworkingSend_Reliable, 7);
        if (r == k_EResultOK) g_hs.sent++; else if (++g_hs.sendFail <= 3) logf("handshake: send %d failed (result %d)", g_hs.seq, (int)r);
    }
    SteamNetworkingMessage_t *in[16];
    int got = g_hs.m->ReceiveMessagesOnChannel(7, in, 16);
    for (int i = 0; i < got; i++) {
        SteamNetworkingMessage_t *msg = in[i];
        if (msg->m_identityPeer.GetSteamID64() != g_hs.partner) { g_hs.ignored++; msg->Release(); continue; }
        char text[96] = {0}; memcpy(text, msg->m_pData, msg->m_cbSize < 95 ? msg->m_cbSize : 95);
        int seq = 0; double ts = 0;
        if (sscanf(text, "JO5 HELLO %d %lf", &seq, &ts) == 2) {
            if (++g_hs.hellosIn == 1) logf("handshake: first message from partner received: \"%.40s\"", text);
            int n = snprintf(buf, sizeof buf, "JO5 ECHO %d %.0f", seq, ts);
            g_hs.m->SendMessageToUser(g_hs.peer, buf, (uint32)n + 1, k_nSteamNetworkingSend_Reliable, 7);
        } else if (sscanf(text, "JO5 ECHO %d %lf", &seq, &ts) == 2) {
            double rtt = (nowUs() - ts) / 1000.0;
            if (rtt >= 0 && rtt < 60000) { g_hs.echoesIn++; g_hs.rttSum += rtt; if (rtt < g_hs.rttMin) g_hs.rttMin = rtt; if (rtt > g_hs.rttMax) g_hs.rttMax = rtt; }
            if (g_hs.echoesIn == 1) logf("handshake: first echo back, round trip %.1f ms", rtt);
        }
        msg->Release();
    }
    if (age % 50 == 0 && age) handshakeConn("5 s");
    if (age >= 650) {                                         // 60 s of hellos plus a few seconds for the last echoes
        handshakeConn("end");
        if (g_hs.echoesIn) logf("handshake: RESULT sent %d, partner hellos %d, echoes %d, round trip min %.1f / avg %.1f / max %.1f ms, ignored %d",
                                 g_hs.sent, g_hs.hellosIn, g_hs.echoesIn, g_hs.rttMin, g_hs.rttSum / g_hs.echoesIn, g_hs.rttMax, g_hs.ignored);
        else logf("handshake: RESULT sent %d, partner hellos %d, echoes 0 (no round trip), ignored %d", g_hs.sent, g_hs.hellosIn, g_hs.ignored);
        g_hs.m->CloseSessionWithUser(g_hs.peer);
        g_hs.active = false;
    }
}

// ---- the worker thread: everything slow happens here, never in DllMain ----
static DWORD WINAPI worker(LPVOID) {
    wchar_t exe[MAX_PATH]; GetModuleFileNameW(nullptr, exe, MAX_PATH);
    char ver[64]; fileVersion(exe, ver, sizeof ver);
    logf("game executable: %ls", exe);
    logf("file version: %s", ver);
    char hash[65] = "unknown"; unsigned long long size = 0;
    if (sha256File(exe, hash, &size)) logf("size: %llu bytes, sha256: %s", size, hash);
    else logf("ERROR could not hash the executable (error %lu)", GetLastError());

    wchar_t ini[MAX_PATH]; swprintf(ini, MAX_PATH, L"%ls\\jointops.ini", g_dir);
    wchar_t pin[80] = L""; GetPrivateProfileStringW(L"game", L"sha256", L"", pin, 80, ini);
    if (!pin[0]) logf("build check: no pinned hash yet (jointops.ini [game] sha256=). Not checked: send this log to the project so the hash of build 1.0.15.4 can be pinned");
    else {
        char p8[80]; WideCharToMultiByte(CP_UTF8, 0, pin, -1, p8, sizeof p8, nullptr, nullptr);
        if (_stricmp(p8, hash) == 0) logf("build check: PASS, matches the pinned build");
        else logf("build check: FAIL, this is not the pinned build. Joint Operations will stay inactive (pinned %s)", p8);
    }

    // Steam: the game loads steam_api64.dll itself; wait up to 120 s for it (R13)
    HMODULE st = nullptr;
    for (int i = 0; i < 240 && !(st = GetModuleHandleW(L"steam_api64.dll")); i++) Sleep(500);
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
    logModules();
    logPeMap();
    moduleDiff("start"); threadCensus("start"); nameSweep("start"); netShape("start"); memoryLine("start");
    g_prevFilter = SetUnhandledExceptionFilter(unhandled);
    logf("crash handler: the game had %s before ours (ours chains to it)", g_prevFilter ? "its own top-level crash handler" : "no top-level crash handler");
    logf("first stage done. Watching for crashes and debug output; nothing in the game was changed.");
    // heartbeat: shows how long the game ran when it ends without a "game closing" line
    logf("map: loads, memory steps and focus are marked automatically; F10 or Ctrl+Alt+M marks anything odd (a beep confirms); F9 starts the handshake");
    // One loop, ticking every 100 ms: the tester's marker key, threads and modules every 10 s, memory and the
    // heartbeat every minute, the Steam probe once, 30 s after Steam is up.
    HMODULE steam = GetModuleHandleW(L"steam_api64.dll");
    typedef int (*GH)(); GH pipe = steam ? (GH)GetProcAddress(steam, "SteamAPI_GetHSteamPipe") : nullptr;
    bool steamUp = !pipe; int marks = 0; bool keyWasDown = false;
    for (DWORD tick = 1;; tick++) {
        Sleep(100);
        bool down = ((GetAsyncKeyState(VK_CONTROL) & 0x8000) && (GetAsyncKeyState(VK_MENU) & 0x8000) && (GetAsyncKeyState('M') & 0x8000))
                    || (GetAsyncKeyState(VK_F10) & 0x8000);
        if (down && !keyWasDown) {
            logf("MARK %d (tester)", ++marks);
            MessageBeep(MB_OK);   // audible confirmation; asynchronous, uses the system sound
            threadCensus("mark"); nameSweep("mark"); moduleDiff("mark"); netShape("mark"); memoryLine("mark");
        }
        keyWasDown = down;
        static bool f9Was = false; bool f9 = (GetAsyncKeyState(VK_F9) & 0x8000) != 0;
        if (f9 && !f9Was) { MessageBeep(MB_OK); handshakeStart(steam); }
        f9Was = f9;
        if (tick % 10 == 0) autoMarkers(tick);
        handshakeTick(tick);
        if (tick % 100 == 0) { threadCensus("10 s"); moduleDiff("10 s"); netShape("10 s"); }
        if (tick % 300 == 0) nameSweep("30 s");
        if (tick % 600 == 0) { memoryLine("1 min"); logf("alive: %lu min, %ld faults, %ld debug lines, %d marks", tick / 600, g_faults, g_dbgLines, marks); }
        if (!steamUp && pipe() != 0) { steamUp = true; logf("steam: Steam API is up (pipe %d)", pipe()); }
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
        InitializeCriticalSection(&g_logLock);
        wchar_t exe[MAX_PATH]; GetModuleFileNameW(nullptr, exe, MAX_PATH);
        wchar_t *slash = wcsrchr(exe, L'\\'); if (slash) *slash = 0;
        swprintf(g_dir, MAX_PATH, L"%ls\\JointOps", exe);
        CreateDirectoryW(g_dir, nullptr);
        // keep the previous session's log: a crash on exit is written there, and the next start must not erase it
        wchar_t lp[MAX_PATH], pp[MAX_PATH];
        swprintf(lp, MAX_PATH, L"%ls\\jointops.log", g_dir); swprintf(pp, MAX_PATH, L"%ls\\jointops.previous.log", g_dir);
        MoveFileExW(lp, pp, MOVEFILE_REPLACE_EXISTING);
        g_log = _wfopen(lp, L"w");
        logf("Joint Operations loader %s started (pid %lu)", JO_VERSION, GetCurrentProcessId());
        // Wine/Proton sets this export in ntdll; log it so Proton runs are easy to tell apart
        typedef const char *(*WV)(); WV wv = (WV)GetProcAddress(GetModuleHandleW(L"ntdll.dll"), "wine_get_version");
        logf("platform: %s%s", wv ? "Wine/Proton " : "Windows", wv ? wv() : "");
        wchar_t dp[MAX_PATH], dpp[MAX_PATH];
        swprintf(dp, MAX_PATH, L"%ls\\jointops-debug.log", g_dir); swprintf(dpp, MAX_PATH, L"%ls\\jointops-debug.previous.log", g_dir);
        MoveFileExW(dp, dpp, MOVEFILE_REPLACE_EXISTING);
        g_dbg = _wfopen(dp, L"w");
        AddVectoredExceptionHandler(1, watch);
        HANDLE t = CreateThread(nullptr, 0, worker, nullptr, 0, nullptr); if (t) CloseHandle(t);
    } else if (why == DLL_PROCESS_DETACH) {
        if (g_log) { logf("game closing (%ld faults seen, %ld debug lines)", g_faults, g_dbgLines); fclose(g_log); g_log = nullptr; }
        if (g_dbg) { fclose(g_dbg); g_dbg = nullptr; }
    }
    return TRUE;
}
