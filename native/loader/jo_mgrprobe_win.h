// S5b glue for the manager probe (jo_mgrprobe.h): the Windows side. Read only: it uses ReadProcessMemory on our own process,
// which returns false instead of faulting when memory is unreadable. Off unless [bronze] manager_probe=1.
// It runs twice (60 and 120 seconds after start) so a change between title and free roam shows, and appends to
// JointOps\manager-probe.log. It never writes into the game and never sets a game status flag.
#pragma once
#include "jo_mgrprobe.h"

static bool mpWinRead(void *, uint64_t addr, void *out, size_t n) {
    SIZE_T got = 0;
    return ReadProcessMemory(GetCurrentProcess(), (LPCVOID)(uintptr_t)addr, out, n, &got) && got == n;
}

static void mgrProbeOnce(int round) {
    auto *nt = p6Nt();
    char txt[2048]; int n = 0;
    if (!nt) { n = snprintf(txt, sizeof txt, "round %d: exe headers not readable: nothing probed\n", round); }
    else {
        MgrEnv e; e.base = (uint64_t)(uintptr_t)p6Base(); e.imageSize = nt->OptionalHeader.SizeOfImage; e.rd = mpWinRead;
        MgrResult r; mgrProbe(e, r);
        n = snprintf(txt, sizeof txt, "round %d (loader %s)\n", round, JO_VERSION);
        if (n > 0 && (size_t)n < sizeof txt) n += mgrFormat(r, txt + n, sizeof txt - (size_t)n);
    }
    if (n < 0) return;
    if ((size_t)n >= sizeof txt) n = (int)sizeof txt - 1;
    wchar_t p[MAX_PATH]; swprintf(p, MAX_PATH, L"%ls\\manager-probe.log", g_dir);
    HANDLE h = CreateFileW(p, FILE_APPEND_DATA, FILE_SHARE_READ, nullptr, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE) { logf("manager probe: could not write manager-probe.log"); return; }
    DWORD w = 0; WriteFile(h, txt, (DWORD)n, &w, nullptr); WriteFile(h, "\n", 1, &w, nullptr); CloseHandle(h);
    logf("manager probe: round %d written to manager-probe.log (read only; nothing in the game was changed)", round);
}

static DWORD WINAPI mgrProbeThread(LPVOID) {
    Sleep(60000); mgrProbeOnce(1);
    Sleep(60000); mgrProbeOnce(2);
    return 0;
}

// Called once at start-up. Starts the thread only when [bronze] manager_probe=1.
static void mgrProbeStart(const wchar_t *ini) {
    if (!GetPrivateProfileIntW(L"bronze", L"manager_probe", 0, ini)) { logf("manager probe: off ([bronze] manager_probe=0); the game's memory was not read for it"); return; }
    logf("manager probe: on; it reads the Player2 manager at 60 s and 120 s and writes manager-probe.log (read only)");
    HANDLE t = CreateThread(nullptr, 0, mgrProbeThread, nullptr, 0, nullptr);
    if (t) CloseHandle(t);
}
