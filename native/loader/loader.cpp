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
#include <cstdio>
#include <cstdarg>
#include <cwchar>

#define JO_VERSION "0.0.1"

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
    logf("first stage done. Nothing in the game was changed.");
    return 0;
}

BOOL WINAPI DllMain(HINSTANCE h, DWORD why, LPVOID) {
    if (why == DLL_PROCESS_ATTACH) {
        g_self = h; DisableThreadLibraryCalls(h);
        InitializeCriticalSection(&g_logLock);
        wchar_t exe[MAX_PATH]; GetModuleFileNameW(nullptr, exe, MAX_PATH);
        wchar_t *slash = wcsrchr(exe, L'\\'); if (slash) *slash = 0;
        swprintf(g_dir, MAX_PATH, L"%ls\\JointOps", exe);
        CreateDirectoryW(g_dir, nullptr);
        wchar_t lp[MAX_PATH]; swprintf(lp, MAX_PATH, L"%ls\\jointops.log", g_dir);
        g_log = _wfopen(lp, L"w");
        logf("Joint Operations loader %s started (pid %lu)", JO_VERSION, GetCurrentProcessId());
        // Wine/Proton sets this export in ntdll; log it so Proton runs are easy to tell apart
        typedef const char *(*WV)(); WV wv = (WV)GetProcAddress(GetModuleHandleW(L"ntdll.dll"), "wine_get_version");
        logf("platform: %s%s", wv ? "Wine/Proton " : "Windows", wv ? wv() : "");
        HANDLE t = CreateThread(nullptr, 0, worker, nullptr, 0, nullptr); if (t) CloseHandle(t);
    } else if (why == DLL_PROCESS_DETACH) {
        if (g_log) { logf("game closing"); fclose(g_log); g_log = nullptr; }
    }
    return TRUE;
}
