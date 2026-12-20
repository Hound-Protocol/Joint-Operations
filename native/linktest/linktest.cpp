// SPDX-License-Identifier: GPL-3.0-only WITH LicenseRef-JO-Steamworks-MGSV-exception
// Copyright (C) 2026 Hound Protocol and contributors
// jo-linktest.exe: the Workbench's connection test (Probe 5-0B). Before the game is started, it signs in to Steam as
// MGSV through the tester's own game folder (its steam_api64.dll; nothing of Valve's is shipped) and runs the same
// link test as the loader's F9 (../loader/jo_link.h). The Workbench starts it, reads JointOps\link-status.txt for its
// light, and asks it to stop by creating JointOps\link-stop. Log: JointOps\linktest.log. Exit code 0 = connected.
// Usage: jo-linktest.exe <game folder> <partner SteamID64>
// Written from scratch (HP-POL-003).
#include "../loader/jo_link.h"
#include <cstdarg>
#include <cwchar>
#include <cstdlib>

#define LT_VERSION "0.20.0"   // follows native/loader/loader.cpp JO_VERSION and workbench LOADER_VERSION
static FILE *g_log = nullptr;
static void logf(const char *fmt, ...) {
    if (!g_log) return;
    char utc[32]; SYSTEMTIME t; GetSystemTime(&t);
    snprintf(utc, sizeof utc, "%04u-%02u-%02u %02u:%02u:%02u.%03uZ", t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute, t.wSecond, t.wMilliseconds);
    fprintf(g_log, "%s  ", utc);
    va_list a; va_start(a, fmt); vfprintf(g_log, fmt, a); va_end(a);
    fputc('\n', g_log); fflush(g_log);
}
static JoLink g_link;
static wchar_t g_status[MAX_PATH];
static int failSetup(const char *why, int code) {
    logf("ERROR %s", why);
    g_link.state = JL_DONE_FAIL; snprintf(g_link.reason, sizeof g_link.reason, "%s", why); g_link.writeStatus(g_status);
    return code;
}
int wmain(int argc, wchar_t **argv) {
    if (argc < 3) return 2;
    wchar_t jo[MAX_PATH], p[MAX_PATH], pp[MAX_PATH], stopf[MAX_PATH];
    swprintf(jo, MAX_PATH, L"%ls\\JointOps", argv[1]); CreateDirectoryW(jo, nullptr);
    swprintf(p, MAX_PATH, L"%ls\\linktest.log", jo); swprintf(pp, MAX_PATH, L"%ls\\linktest.previous.log", jo);
    MoveFileExW(p, pp, MOVEFILE_REPLACE_EXISTING);
    g_log = _wfopen(p, L"w");
    swprintf(g_status, MAX_PATH, L"%ls\\link-status.txt", jo); swprintf(stopf, MAX_PATH, L"%ls\\link-stop", jo); DeleteFileW(stopf);
    g_link.log = logf; g_link.source = "workbench";
    logf("Joint Operations connection test %s (Workbench, before the game); times are UTC", LT_VERSION);
    uint64 partner = _wcstoui64(argv[2], nullptr, 10);
    if (!(partner > 76561190000000000ULL && partner < 76561299999999999ULL)) return failSetup("the partner Steam ID is not valid", 2);
    // Steam reads the game's app ID from the environment: 287700 is Metal Gear Solid V: The Phantom Pain
    SetEnvironmentVariableW(L"SteamAppId", L"287700"); SetEnvironmentVariableW(L"SteamGameId", L"287700");
    swprintf(p, MAX_PATH, L"%ls\\steam_api64.dll", argv[1]);
    HMODULE steam = LoadLibraryExW(p, nullptr, LOAD_WITH_ALTERED_SEARCH_PATH);
    if (!steam) return failSetup("could not open steam_api64.dll in the game folder", 2);
    typedef bool (*Init)(); typedef void (*Void)();
    Init init = (Init)GetProcAddress(steam, "SteamAPI_Init"); Void run = (Void)GetProcAddress(steam, "SteamAPI_RunCallbacks"); Void shut = (Void)GetProcAddress(steam, "SteamAPI_Shutdown");
    if (!init || !run || !shut) return failSetup("the game's steam_api64.dll lacks SteamAPI_Init", 2);
    if (!init()) return failSetup("Steam did not start the test: is Steam running and signed in, and is MGSV in this account's library?", 2);
    logf("steam: signed in to Steam as MGSV (app 287700)");
    // Under Proton, very early Steam networking calls crashed inside Proton's Steam bridge (test run 9): settle first
    bool wine = GetProcAddress(GetModuleHandleW(L"ntdll.dll"), "wine_get_version") != nullptr;
    if (wine) { logf("steam: running under Proton; waiting 8 s before the test"); for (int i = 0; i < 80; i++) { Sleep(100); run(); } }
    g_link.quality = false; g_link.version = LT_VERSION;
    if (!g_link.begin(steam, partner, 60000)) { if (!wine) shut(); return failSetup("Steam networking is not available", 2); }
    g_link.writeStatus(g_status);
    ULONGLONG lastRun = 0, lastFile = 0;
    for (;;) {
        Sleep(5);
        ULONGLONG now = joMs();
        if (now - lastRun >= 100) { run(); lastRun = now; }
        g_link.pump();
        // Both directions proven five times: done early, so the testers do not wait the full minute
        if (g_link.state == JL_CONNECTED && g_link.echoesIn >= 5 && g_link.hellosIn >= 5) { logf("link: both directions proven; finishing early"); g_link.finish(); }
        if (GetFileAttributesW(stopf) != INVALID_FILE_ATTRIBUTES) { logf("link: stopped from the Workbench"); DeleteFileW(stopf); g_link.stop(); }
        if (now - lastFile >= 500 || !g_link.running()) { g_link.writeStatus(g_status); lastFile = now; }
        if (!g_link.running()) break;
    }
    // let Steam send the session close before signing out
    for (int i = 0; i < 10; i++) { Sleep(100); run(); }
    int code = g_link.state == JL_DONE_OK ? 0 : 1;
    // Under Proton, SteamAPI_Shutdown trips a fatal assert in Steam's Proton bridge, which then uploads a crash dump
    // (test run 12). There the test ends without signing out, and without the DLL unload code that could do the same:
    // Steam sees the process end and closes its side.
    if (wine) { logf("steam: test finished (Proton: leaving without SteamAPI_Shutdown)"); if (g_log) fclose(g_log); TerminateProcess(GetCurrentProcess(), (UINT)code); }
    shut();
    logf("steam: signed out; test finished");
    if (g_log) fclose(g_log);
    return code;
}
