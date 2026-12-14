// SPDX-License-Identifier: GPL-3.0-only WITH LicenseRef-JO-Steamworks-MGSV-exception
// Copyright (C) 2026 Hound Protocol and contributors
// xinput1_3.dll stand-in (Probe 6-0B): counts how often the game asks for the controller state, for the game rhythm.
// Windows loads it from the game folder because the game imports xinput1_3.dll. Every call is forwarded unchanged
// to Windows' own XInput (xinput1_3, or xinput1_4 / xinput9_1_0 when 1_3 is not installed). Outside The Phantom Pain
// (MGO uses the same folder) and with [probe] rhythm=0 in JointOps\jointops.ini it only forwards and counts nothing.
// The loader reads the counters through JO_Rhythm. Nothing in the game is changed. Written from scratch (HP-POL-003).
#include <windows.h>
#include <initializer_list>
#include <cwchar>
#include "../loader/jo_rhythm.h"

static HMODULE g_real = nullptr; static volatile LONG g_tried = 0;
static bool g_count = false;
static JoRhythm g_r;
static volatile LONG g_pad[4];
static volatile LONG g_padBlock = 0;             // 0.5.0: the loader sets it while its chat is open: the game then reads a pad at rest                   // 0.4.0: the buttons of each slot, for the routine's controller start (Back + Start)

static HMODULE realDll() {
    if (g_real || InterlockedExchange(&g_tried, 1)) return g_real;
    wchar_t sys[MAX_PATH]; GetSystemDirectoryW(sys, MAX_PATH);
    for (const wchar_t *n : { L"xinput1_3.dll", L"xinput1_4.dll", L"xinput9_1_0.dll" }) {
        wchar_t p[MAX_PATH]; swprintf(p, MAX_PATH, L"%ls\\%ls", sys, n);
        if ((g_real = LoadLibraryW(p))) break;
    }
    return g_real;
}
static FARPROC fn(const char *name) { HMODULE h = realDll(); return h ? GetProcAddress(h, name) : nullptr; }

extern "C" {
DWORD WINAPI JX_GetState(DWORD i, void *s) {
    if (g_count) g_r.hit();
    typedef DWORD (WINAPI *F)(DWORD, void *); static F f = (F)fn("XInputGetState");
    DWORD r = f ? f(i, s) : ERROR_DEVICE_NOT_CONNECTED;
    if (g_count && i < 4) { WORD b = 0; if (r == ERROR_SUCCESS && s) memcpy(&b, (const char *)s + 4, 2); InterlockedExchange(&g_pad[i], b); }   // read what Windows returned
    if (g_padBlock && r == ERROR_SUCCESS && s) memset((char *)s + 4, 0, 12);   // 0.5.0: chat open: buttons, triggers and sticks at rest (the packet number stays)
    return r;
}
DWORD WINAPI JX_SetState(DWORD i, void *v) { typedef DWORD (WINAPI *F)(DWORD, void *); static F f = (F)fn("XInputSetState"); return f ? f(i, v) : ERROR_DEVICE_NOT_CONNECTED; }
DWORD WINAPI JX_GetCapabilities(DWORD i, DWORD fl, void *c) { typedef DWORD (WINAPI *F)(DWORD, DWORD, void *); static F f = (F)fn("XInputGetCapabilities"); return f ? f(i, fl, c) : ERROR_DEVICE_NOT_CONNECTED; }
void WINAPI JX_Enable(BOOL e) { typedef void (WINAPI *F)(BOOL); static F f = (F)fn("XInputEnable"); if (f) f(e); }
DWORD WINAPI JX_GetDSound(DWORD i, GUID *a, GUID *b) { typedef DWORD (WINAPI *F)(DWORD, GUID *, GUID *); static F f = (F)fn("XInputGetDSoundAudioDeviceGuids"); return f ? f(i, a, b) : ERROR_DEVICE_NOT_CONNECTED; }
DWORD WINAPI JX_GetBattery(DWORD i, BYTE t, void *b) { typedef DWORD (WINAPI *F)(DWORD, BYTE, void *); static F f = (F)fn("XInputGetBatteryInformation"); return f ? f(i, t, b) : ERROR_DEVICE_NOT_CONNECTED; }
DWORD WINAPI JX_GetKeystroke(DWORD i, DWORD r, void *k) { typedef DWORD (WINAPI *F)(DWORD, DWORD, void *); static F f = (F)fn("XInputGetKeystroke"); return f ? f(i, r, k) : ERROR_DEVICE_NOT_CONNECTED; }
// the unnamed exports, by number, as in Windows' own xinput1_3.dll
DWORD WINAPI JX_GetStateEx(DWORD i, void *s) {
    if (g_count) g_r.hit();
    typedef DWORD (WINAPI *F)(DWORD, void *); static F f = (F)fn(MAKEINTRESOURCEA(100));
    DWORD r = f ? f(i, s) : ERROR_DEVICE_NOT_CONNECTED;
    if (g_padBlock && r == ERROR_SUCCESS && s) memset((char *)s + 4, 0, 12);   // the Ex state has the same layout (the guide button is a bit in wButtons)
    return r;
}
DWORD WINAPI JX_WaitGuide(DWORD i, DWORD fl, void *o) { typedef DWORD (WINAPI *F)(DWORD, DWORD, void *); static F f = (F)fn(MAKEINTRESOURCEA(101)); return f ? f(i, fl, o) : ERROR_DEVICE_NOT_CONNECTED; }
DWORD WINAPI JX_CancelGuide(DWORD i) { typedef DWORD (WINAPI *F)(DWORD); static F f = (F)fn(MAKEINTRESOURCEA(102)); return f ? f(i) : ERROR_DEVICE_NOT_CONNECTED; }
DWORD WINAPI JX_PowerOff(DWORD i) { typedef DWORD (WINAPI *F)(DWORD); static F f = (F)fn(MAKEINTRESOURCEA(103)); return f ? f(i) : ERROR_DEVICE_NOT_CONNECTED; }
// For the loader: the counters, and this stand-in's version
JoRhythm *WINAPI JX_Rhythm() { return g_count ? &g_r : nullptr; }
const char *WINAPI JX_Version() { return "0.5.0"; }
void WINAPI JX_PadBlock(int on) { InterlockedExchange(&g_padBlock, on ? 1 : 0); }
WORD WINAPI JX_Pad() { return (WORD)(g_pad[0] | g_pad[1] | g_pad[2] | g_pad[3]); }
}

BOOL WINAPI DllMain(HINSTANCE, DWORD why, LPVOID) {
    if (why == DLL_PROCESS_ATTACH) {
        wchar_t exe[MAX_PATH]; GetModuleFileNameW(nullptr, exe, MAX_PATH);
        wchar_t *base = wcsrchr(exe, L'\\'); const wchar_t *b = base ? base + 1 : exe;
        if (_wcsicmp(b, L"mgsvtpp.exe") == 0) {
            if (base) *base = 0;
            wchar_t ini[MAX_PATH]; swprintf(ini, MAX_PATH, L"%ls\\JointOps\\jointops.ini", exe);
            g_count = GetPrivateProfileIntW(L"probe", L"rhythm", 1, ini) != 0;
            strcpy(g_r.kind, "controller (XInput)");
        }
    }
    return TRUE;
}
