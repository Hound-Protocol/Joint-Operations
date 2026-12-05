// Game rhythm (Probe 6-0A): how often the game reads its input, which follows its main loop.
// The game asks this DLL for DirectInput (that is why Windows loads us). Until 0.1.1 we handed it the system's own
// object. Now we hand it a thin stand-in that forwards every call unchanged to the system's object and only counts
// how often the game reads a device (GetDeviceState, GetDeviceData). Nothing in the game's memory or code is
// touched. Calls less than 2 ms apart count as one read (games drain a device in a short burst once per frame).
// [probe] rhythm=0 in jointops.ini hands the game the system's object directly, as before.
// Written from scratch (HP-POL-003) against the DirectInput 8 interface in MinGW's public headers.
#pragma once
#define DIRECTINPUT_VERSION 0x0800
#include <dinput.h>

struct JoRhythm {
    char kind[24] = "device";
    volatile LONG64 last = 0;              // time of the last read (QueryPerformanceCounter)
    volatile LONG calls = 0, polls = 0, maxUs = 0, stalls = 0;
    volatile LONG64 sumUs = 0;
    volatile LONG hist[201] = {};          // gaps between reads in whole ms, 200 = 200 ms or more
    void hit() {
        static LARGE_INTEGER f = [] { LARGE_INTEGER x; QueryPerformanceFrequency(&x); return x; }();
        LARGE_INTEGER n; QueryPerformanceCounter(&n);
        InterlockedIncrement(&calls);
        LONG64 prev = InterlockedExchange64(&last, n.QuadPart);
        if (!prev) return;
        LONG us = (LONG)((n.QuadPart - prev) * 1000000 / f.QuadPart);
        if (us < 2000) { InterlockedExchange64(&last, prev); return; }   // same burst: keep the burst's first time
        InterlockedIncrement(&polls); InterlockedAdd64(&sumUs, us);
        LONG ms = us / 1000; InterlockedIncrement(&hist[ms > 200 ? 200 : ms]);
        if (us >= 100000) InterlockedIncrement(&stalls);
        for (LONG m = maxUs; us > m && InterlockedCompareExchange(&maxUs, us, m) != m; m = maxUs) {}
    }
};
static JoRhythm g_rhythm[8]; static volatile LONG g_rhythmN = 0;
static JoRhythm *rhythmSlot(const char *kind) {
    for (LONG i = 0; i < g_rhythmN; i++) if (!strcmp(g_rhythm[i].kind, kind)) return &g_rhythm[i];
    LONG i = InterlockedIncrement(&g_rhythmN) - 1;
    if (i >= 8) { InterlockedDecrement(&g_rhythmN); return &g_rhythm[7]; }
    snprintf(g_rhythm[i].kind, sizeof g_rhythm[i].kind, "%s", kind);
    return &g_rhythm[i];
}
static const char *diKind(REFGUID g, DWORD devType) {
    if (IsEqualGUID(g, GUID_SysKeyboard)) return "keyboard";
    if (IsEqualGUID(g, GUID_SysMouse)) return "mouse";
    switch (GET_DIDEVICE_TYPE(devType)) {
        case DI8DEVTYPE_KEYBOARD: return "keyboard"; case DI8DEVTYPE_MOUSE: return "mouse";
        case DI8DEVTYPE_GAMEPAD: return "gamepad"; case DI8DEVTYPE_JOYSTICK: return "joystick";
        case DI8DEVTYPE_DRIVING: return "wheel"; default: return "other device";
    }
}
// Every 10 s, one line per device the game read: reads a second, the gaps between them, and stalls (100 ms or more)
static void rhythmReport(const char *why, void (*log)(const char *, ...)) {
    for (LONG i = 0; i < g_rhythmN; i++) {
        JoRhythm &r = g_rhythm[i];
        LONG calls = InterlockedExchange(&r.calls, 0), polls = InterlockedExchange(&r.polls, 0), mx = InterlockedExchange(&r.maxUs, 0), st = InterlockedExchange(&r.stalls, 0);
        LONG64 sum = InterlockedExchange64(&r.sumUs, 0);
        LONG h[201]; for (int k = 0; k <= 200; k++) h[k] = InterlockedExchange(&r.hist[k], 0);
        if (!calls) continue;
        int p50 = -1, p99 = -1; LONG acc = 0;
        for (int k = 0; k <= 200 && polls; k++) { acc += h[k]; if (p50 < 0 && acc * 2 >= polls) p50 = k; if (p99 < 0 && acc * 100 >= polls * 99LL) p99 = k; }
        log("rhythm (%s): %s read %.1f times a second (%ld calls), gap avg %.1f ms, middle %d ms, 99%% under %d ms, longest %.0f ms, stalls %ld",
            why, r.kind, polls / 10.0, calls, polls ? sum / 1000.0 / polls : 0.0, p50 + 1, p99 + 1, mx / 1000.0, st);
    }
}

// The stand-ins, once for the W (Unicode) and once for the A interfaces
#define JO_DI_PROXY(S, STR)                                                                                                   \
struct JoDev##S final : IDirectInputDevice8##S {                                                                                    \
    IDirectInputDevice8##S *r; JoRhythm *k;                                                                                   \
    JoDev##S(IDirectInputDevice8##S *real, JoRhythm *slot) : r(real), k(slot) {}                                             \
    STDMETHOD(QueryInterface)(REFIID i, void **o) {                                                                           \
        if (o && (IsEqualIID(i, IID_IDirectInputDevice8##S) || IsEqualIID(i, IID_IUnknown))) { r->AddRef(); *o = this; return S_OK; } \
        return r->QueryInterface(i, o); }                                                                                     \
    STDMETHOD_(ULONG, AddRef)() { return r->AddRef(); }                                                                       \
    STDMETHOD_(ULONG, Release)() { ULONG n = r->Release(); if (!n) delete this; return n; }                                 \
    STDMETHOD(GetCapabilities)(LPDIDEVCAPS a) { return r->GetCapabilities(a); }                                               \
    STDMETHOD(EnumObjects)(LPDIENUMDEVICEOBJECTSCALLBACK##S a, LPVOID b, DWORD c) { return r->EnumObjects(a, b, c); }       \
    STDMETHOD(GetProperty)(REFGUID a, LPDIPROPHEADER b) { return r->GetProperty(a, b); }                                     \
    STDMETHOD(SetProperty)(REFGUID a, LPCDIPROPHEADER b) { return r->SetProperty(a, b); }                                    \
    STDMETHOD(Acquire)() { return r->Acquire(); }                                                                             \
    STDMETHOD(Unacquire)() { return r->Unacquire(); }                                                                         \
    STDMETHOD(GetDeviceState)(DWORD a, LPVOID b) { k->hit(); return r->GetDeviceState(a, b); }                              \
    STDMETHOD(GetDeviceData)(DWORD a, LPDIDEVICEOBJECTDATA b, LPDWORD c, DWORD d) { k->hit(); return r->GetDeviceData(a, b, c, d); } \
    STDMETHOD(SetDataFormat)(LPCDIDATAFORMAT a) { return r->SetDataFormat(a); }                                               \
    STDMETHOD(SetEventNotification)(HANDLE a) { return r->SetEventNotification(a); }                                         \
    STDMETHOD(SetCooperativeLevel)(HWND a, DWORD b) { return r->SetCooperativeLevel(a, b); }                                  \
    STDMETHOD(GetObjectInfo)(LPDIDEVICEOBJECTINSTANCE##S a, DWORD b, DWORD c) { return r->GetObjectInfo(a, b, c); }        \
    STDMETHOD(GetDeviceInfo)(LPDIDEVICEINSTANCE##S a) { return r->GetDeviceInfo(a); }                                        \
    STDMETHOD(RunControlPanel)(HWND a, DWORD b) { return r->RunControlPanel(a, b); }                                          \
    STDMETHOD(Initialize)(HINSTANCE a, DWORD b, REFGUID c) { return r->Initialize(a, b, c); }                                \
    STDMETHOD(CreateEffect)(REFGUID a, LPCDIEFFECT b, LPDIRECTINPUTEFFECT *c, LPUNKNOWN d) { return r->CreateEffect(a, b, c, d); } \
    STDMETHOD(EnumEffects)(LPDIENUMEFFECTSCALLBACK##S a, LPVOID b, DWORD c) { return r->EnumEffects(a, b, c); }             \
    STDMETHOD(GetEffectInfo)(LPDIEFFECTINFO##S a, REFGUID b) { return r->GetEffectInfo(a, b); }                              \
    STDMETHOD(GetForceFeedbackState)(LPDWORD a) { return r->GetForceFeedbackState(a); }                                       \
    STDMETHOD(SendForceFeedbackCommand)(DWORD a) { return r->SendForceFeedbackCommand(a); }                                  \
    STDMETHOD(EnumCreatedEffectObjects)(LPDIENUMCREATEDEFFECTOBJECTSCALLBACK a, LPVOID b, DWORD c) { return r->EnumCreatedEffectObjects(a, b, c); } \
    STDMETHOD(Escape)(LPDIEFFESCAPE a) { return r->Escape(a); }                                                               \
    STDMETHOD(Poll)() { return r->Poll(); }                                                                                   \
    STDMETHOD(SendDeviceData)(DWORD a, LPCDIDEVICEOBJECTDATA b, LPDWORD c, DWORD d) { return r->SendDeviceData(a, b, c, d); } \
    STDMETHOD(EnumEffectsInFile)(STR a, LPDIENUMEFFECTSINFILECALLBACK b, LPVOID c, DWORD d) { return r->EnumEffectsInFile(a, b, c, d); } \
    STDMETHOD(WriteEffectToFile)(STR a, DWORD b, LPDIFILEEFFECT c, DWORD d) { return r->WriteEffectToFile(a, b, c, d); }   \
    STDMETHOD(BuildActionMap)(LPDIACTIONFORMAT##S a, STR b, DWORD c) { return r->BuildActionMap(a, b, c); }                \
    STDMETHOD(SetActionMap)(LPDIACTIONFORMAT##S a, STR b, DWORD c) { return r->SetActionMap(a, b, c); }                    \
    STDMETHOD(GetImageInfo)(LPDIDEVICEIMAGEINFOHEADER##S a) { return r->GetImageInfo(a); }                                  \
};                                                                                                                            \
struct JoDI##S final : IDirectInput8##S {                                                                                           \
    IDirectInput8##S *r;                                                                                                      \
    explicit JoDI##S(IDirectInput8##S *real) : r(real) {}                                                                     \
    STDMETHOD(QueryInterface)(REFIID i, void **o) {                                                                           \
        if (o && (IsEqualIID(i, IID_IDirectInput8##S) || IsEqualIID(i, IID_IUnknown))) { r->AddRef(); *o = this; return S_OK; } \
        return r->QueryInterface(i, o); }                                                                                     \
    STDMETHOD_(ULONG, AddRef)() { return r->AddRef(); }                                                                       \
    STDMETHOD_(ULONG, Release)() { ULONG n = r->Release(); if (!n) delete this; return n; }                                 \
    STDMETHOD(CreateDevice)(REFGUID g, LPDIRECTINPUTDEVICE8##S *o, LPUNKNOWN u) {                                             \
        HRESULT h = r->CreateDevice(g, o, u);                                                                                 \
        if (SUCCEEDED(h) && o && *o && !u) {                                                                                  \
            DIDEVICEINSTANCE##S di; memset(&di, 0, sizeof di); di.dwSize = sizeof di;                                         \
            DWORD t = SUCCEEDED((*o)->GetDeviceInfo(&di)) ? di.dwDevType : 0;                                                \
            const char *kind = diKind(g, t);                                                                                  \
            JoDev##S *w = new (std::nothrow) JoDev##S(*o, rhythmSlot(kind));                                                 \
            if (w) { *o = w; logf("input: the game created a DirectInput %s (" #S "); counting its reads", kind); }           \
        }                                                                                                                     \
        return h; }                                                                                                           \
    STDMETHOD(EnumDevices)(DWORD a, LPDIENUMDEVICESCALLBACK##S b, LPVOID c, DWORD d) { return r->EnumDevices(a, b, c, d); } \
    STDMETHOD(GetDeviceStatus)(REFGUID a) { return r->GetDeviceStatus(a); }                                                  \
    STDMETHOD(RunControlPanel)(HWND a, DWORD b) { return r->RunControlPanel(a, b); }                                          \
    STDMETHOD(Initialize)(HINSTANCE a, DWORD b) { return r->Initialize(a, b); }                                              \
    STDMETHOD(FindDevice)(REFGUID a, STR b, LPGUID c) { return r->FindDevice(a, b, c); }                                    \
    STDMETHOD(EnumDevicesBySemantics)(STR a, LPDIACTIONFORMAT##S b, LPDIENUMDEVICESBYSEMANTICSCB##S c, LPVOID d, DWORD e) { return r->EnumDevicesBySemantics(a, b, c, d, e); } \
    STDMETHOD(ConfigureDevices)(LPDICONFIGUREDEVICESCALLBACK a, LPDICONFIGUREDEVICESPARAMS##S b, DWORD c, LPVOID d) { return r->ConfigureDevices(a, b, c, d); } \
};
JO_DI_PROXY(W, LPCWSTR)
JO_DI_PROXY(A, LPCSTR)
#undef JO_DI_PROXY

// Wraps what the system's DirectInput8Create returned, when the game asked for one of the two known interfaces
static void rhythmWrap(REFIID riid, LPVOID *o) {
    if (!o || !*o) return;
    if (IsEqualIID(riid, IID_IDirectInput8W)) { auto *w = new (std::nothrow) JoDIW((IDirectInput8W *)*o); if (w) *o = w; }
    else if (IsEqualIID(riid, IID_IDirectInput8A)) { auto *w = new (std::nothrow) JoDIA((IDirectInput8A *)*o); if (w) *o = w; }
}
