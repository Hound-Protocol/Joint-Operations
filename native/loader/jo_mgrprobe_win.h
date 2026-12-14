// SPDX-License-Identifier: GPL-3.0-only WITH LicenseRef-JO-Steamworks-MGSV-exception
// Copyright (C) 2026 Hound Protocol and contributors
// S5b glue for the manager probe (jo_mgrprobe.h): the Windows side. Read only: it uses ReadProcessMemory on our own process,
// which returns false instead of faulting when memory is unreadable. Off unless [bronze] manager_probe=1.
// It looks every 5 seconds (from 60 s after start, for 30 minutes) and appends a block to
// JointOps\manager-probe.log only when something changed. It never writes into the game and never sets a game status flag.
#pragma once
#include "jo_mgrprobe.h"

static bool mpWinRead(void *, uint64_t addr, void *out, size_t n) {
    SIZE_T got = 0;
    return ReadProcessMemory(GetCurrentProcess(), (LPCVOID)(uintptr_t)addr, out, n, &got) && got == n;
}

static void mgrProbeLog(const char *txt, int n) {
    if (n < 0) return;
    if ((size_t)n >= 4096) n = 4095;
    wchar_t p[MAX_PATH]; swprintf(p, MAX_PATH, L"%ls\\manager-probe.log", g_dir);
    HANDLE h = CreateFileW(p, FILE_APPEND_DATA, FILE_SHARE_READ, nullptr, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE) return;
    DWORD w = 0; WriteFile(h, txt, (DWORD)n, &w, nullptr); WriteFile(h, "\n", 1, &w, nullptr); CloseHandle(h);
}

// Every 5 seconds, from 60 s after start for 30 minutes: look again, and write a block only when something changed
// (plus the first look). Each block has the seconds since the probe started, so it can be matched to what the player did.
static bool g_mpFast = false;   // [bronze] manager_probe_fast=1: look every second (E3l)
static DWORD WINAPI mgrProbeThread(LPVOID) {
    Sleep(60000);
    auto *nt = p6Nt();
    if (!nt) { char t[96]; int n = snprintf(t, sizeof t, "exe headers not readable: nothing probed\n"); mgrProbeLog(t, n); return 0; }
    MgrEnv e; e.base = (uint64_t)(uintptr_t)p6Base(); e.imageSize = nt->OptionalHeader.SizeOfImage; e.rd = mpWinRead;
    MgrResult last; bool have = false; int changes = 0;
    ULONGLONG t0 = GetTickCount64();
    for (int look = 0, looks = mgrProbeLooks(g_mpFast); look < looks; look++) {   // 30 minutes
        MgrResult r; mgrProbe(e, r);
        int objSt = mgrObjectsState(have, last, r);
        if (!have || !mgrSame(r, last) || objSt >= 2) {   // a rebuilt object is worth a block even when the numbers are the same
            unsigned sec = (unsigned)((GetTickCount64() - t0) / 1000);
            char txt[4096]; int n = snprintf(txt, sizeof txt, "probe t+%02u:%02u (loader %s) change %d\n", sec / 60, sec % 60, JO_VERSION, ++changes);
            if (n > 0 && (size_t)n < sizeof txt) { n += mgrObjectsLine(objSt, txt + n, sizeof txt - (size_t)n); if (n > 0 && (size_t)n < sizeof txt - 1) txt[n++] = '\n'; }
            if (n > 0 && (size_t)n < sizeof txt) n += mgrFormat(r, txt + n, sizeof txt - (size_t)n);
            mgrProbeLog(txt, n);
        }
        last = r; have = true;
        Sleep(mgrProbeIntervalMs(g_mpFast));
    }
    logf("manager probe: finished (%d change(s) written to manager-probe.log; read only)", changes);
    return 0;
}

// Called once at start-up. Starts the thread only when [bronze] manager_probe=1.
static void mgrProbeStart(const wchar_t *ini) {
    if (!GetPrivateProfileIntW(L"bronze", L"manager_probe", 0, ini)) { logf("manager probe: off ([bronze] manager_probe=0); the game's memory was not read for it"); return; }
    g_mpFast = GetPrivateProfileIntW(L"bronze", L"manager_probe_fast", 0, ini) != 0;
    logf("manager probe: on; it reads the Player2 manager every %d s from 60 s on, for 30 minutes, and logs changes to manager-probe.log (read only)", g_mpFast ? 1 : 5);
    HANDLE t = CreateThread(nullptr, 0, mgrProbeThread, nullptr, 0, nullptr);
    if (t) CloseHandle(t);
}
