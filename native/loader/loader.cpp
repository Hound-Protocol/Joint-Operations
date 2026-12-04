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
#include <cstdio>
#include <cstdarg>
#include <cwchar>

#define JO_VERSION "0.0.5"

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
    g_prevFilter = SetUnhandledExceptionFilter(unhandled);
    logf("crash handler: the game had %s before ours (ours chains to it)", g_prevFilter ? "its own top-level crash handler" : "no top-level crash handler");
    logf("first stage done. Watching for crashes and debug output; nothing in the game was changed.");
    // heartbeat: shows how long the game ran when it ends without a "game closing" line
    for (DWORD m = 1;; m++) { Sleep(60000); logf("alive: %lu min, %ld faults, %ld debug lines", m, g_faults, g_dbgLines); }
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
