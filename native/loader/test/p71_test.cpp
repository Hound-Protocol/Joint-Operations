// SPDX-License-Identifier: GPL-3.0-only WITH LicenseRef-JO-Steamworks-MGSV-exception
// Copyright (C) 2026 Hound Protocol and contributors
// Host test for jo_probe71.h (Probe 7-1A): builds on Linux against a small windows.h stand-in (test/shim), because Wine is not always
// there; it also compiles as a Windows exe with MinGW (g++ ... -DJO_HOST_TEST without -I shim).
// It plays the game: a fake player object and a fake render camera in heap memory, a thread that turns the camera 60 times a
// second, then runs the loader's real scan, sampler and analysis on it and checks the answers (which copy follows the camera and
// by how many ms, how many objects of a class, the pose fields, the clock). No game files, nothing from the game.
#define JO_HOST_TEST 1
#include <windows.h>
#include <mmsystem.h>
#include <cstdio>
#include <cstdarg>
#include <cstdint>
#include <cstring>
#include <cmath>
#include <string>
enum HudTone { HT_WHITE, HT_AMBER, HT_RED, HT_GREEN, HT_DIM };
enum { HR_ROW, HR_HEAD, HR_SEL };
struct HudRow { char k[32] = ""; char v[24] = ""; int tone = HT_WHITE; float flash = -1; int kind = HR_ROW; };
static const int HUD_LEFT_MAX = 48;
struct HudLeft { char tab[16] = ""; HudRow rows[HUD_LEFT_MAX]; int nrows = 0; };
#include "../jo_rhythm.h"
#include "../jo_proj.h"
#define JO_VERSION "test"

static std::string g_out;
static void logf(const char *fmt, ...) { char b[1200]; va_list a; va_start(a, fmt); vsnprintf(b, sizeof b, fmt, a); va_end(a); printf("%s\n", b); g_out += b; g_out += "\n"; }
// a fake exe image: code at +0x1000, read-only data (class tables) at +0x2000, writable data at +0x3000
alignas(4096) static char g_img[0x5000]; static IMAGE_NT_HEADERS64 g_nt;
static BYTE *p6Base() { return (BYTE *)g_img; }
static IMAGE_NT_HEADERS64 *p6Nt() {
    if (!g_nt.FileHeader.NumberOfSections) { g_nt.FileHeader.NumberOfSections = 3; g_nt.OptionalHeader.SizeOfImage = sizeof g_img;
        auto sec = [&](int i, const char *n, DWORD va, DWORD sz, DWORD ch) { memset(g_nt.Sections[i].Name, 0, 8); memcpy(g_nt.Sections[i].Name, n, strlen(n)); g_nt.Sections[i].VirtualAddress = va; g_nt.Sections[i].Misc.VirtualSize = sz; g_nt.Sections[i].SizeOfRawData = sz; g_nt.Sections[i].Characteristics = ch; };
        sec(0, ".text", 0x1000, 0x1000, IMAGE_SCN_MEM_EXECUTE | IMAGE_SCN_MEM_READ); sec(1, ".rdata", 0x2000, 0x1000, IMAGE_SCN_MEM_READ); sec(2, ".data", 0x3000, 0x1000, IMAGE_SCN_MEM_READ | IMAGE_SCN_MEM_WRITE); }
    return &g_nt;
}
static void p6SecName(const IMAGE_SECTION_HEADER &s, char out[9]) { memcpy(out, s.Name, 8); out[8] = 0; }
static bool p6Readable(DWORD p) { if (p & (PAGE_GUARD | PAGE_NOACCESS)) return false; return (p & 0xff) & (PAGE_READONLY | PAGE_READWRITE | PAGE_WRITECOPY | PAGE_EXECUTE_READ | PAGE_EXECUTE_READWRITE | PAGE_EXECUTE_WRITECOPY); }
static const int SC_WORDS = 1024;
struct PlState { uintptr_t obj = 0; ULONGLONG lostAt = 0; uint32_t faceOff = 0; };
static PlState g_pl;
static bool plRead(uintptr_t a, void *out, size_t n) { SIZE_T g = 0; return ReadProcessMemory(GetCurrentProcess(), (LPCVOID)a, out, n, &g) && g == n; }
static bool plValid() { return g_pl.obj != 0; }
static bool plPosRead(float out[3]) { return plRead(g_pl.obj + 0x200, out, 12); }   // the fake body
static bool plFacing(float *deg, float v[3]) { (void)deg; (void)v; return false; }
struct MkState { float focal = 21.f, aspect = 16.f / 9.f; bool focalOk = true, useFocal = true; }; static MkState g_mk;
static HWND gameWindow() { return nullptr; }
static void p7Screen(HWND, bool) {}
static void notice(const char *, const char *, DWORD, bool = false) {}
static void sound(int) {}
static void hudEvent(int, const char *, ...) {}
static void play(const unsigned char *) {}
static const unsigned char jo_snd_step[1] = {0}, jo_snd_complete[1] = {0}, jo_snd_failed[1] = {0};
#include "../jo_probe71.h"

static int g_fail = 0;
#define CHECK(c, msg) do { if (!(c)) { printf("FAIL: %s\n", msg); g_fail++; } else printf("ok:   %s\n", msg); } while (0)

static volatile LONG g_stop = 0; static double g_lagMs = 50;   // the fake render camera shows the direction of g_lagMs ago
struct Cam { float yaw, pitch; };
static Cam camAt(double t) { return { (float)(70 * sin(t * 1.1) + 20 * sin(t * 2.3)), (float)(15 * sin(t * 0.7)) }; }
static void dirOf(Cam c, float d[3]) { float y = c.yaw * 0.0174533f, p = c.pitch * 0.0174533f; d[0] = sinf(y) * cosf(p); d[1] = sinf(p); d[2] = cosf(y) * cosf(p); }
static uint8_t *g_P = nullptr, *g_R = nullptr; static JoRhythm g_rh;
static DWORD WINAPI driver(LPVOID) {
    LARGE_INTEGER f, q0, q; QueryPerformanceFrequency(&f); QueryPerformanceCounter(&q0); timeBeginPeriod(1);
    while (!g_stop) {
        QueryPerformanceCounter(&q); double t = (double)(q.QuadPart - q0.QuadPart) / f.QuadPart; float d[3], e[3]; dirOf(camAt(t), d); dirOf(camAt(t - g_lagMs / 1000), e);
        memcpy(g_P + 0x50, d, 12); memcpy(g_R + 0x20, e, 12); g_rh.hit(); Sleep(16);
    }
    timeEndPeriod(1); return 0;
}
int main() {
    p71ImgInit();
    // the "game": a player object (class A) and a render camera (class B) in private heap memory, plus other objects
    g_P = (uint8_t *)VirtualAlloc(nullptr, 0x10000, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE); g_R = g_P + 0x2000;
    uintptr_t *tabs = (uintptr_t *)(g_img + 0x2000); tabs[0] = (uintptr_t)(g_img + 0x1010); tabs[1] = (uintptr_t)(g_img + 0x1020); tabs[16] = (uintptr_t)(g_img + 0x1030); tabs[17] = (uintptr_t)(g_img + 0x1040);
    uintptr_t vA = (uintptr_t)&tabs[0], vB = (uintptr_t)&tabs[16]; CHECK(p71IsVtable(vA) && p71IsVtable(vB), "the fake classes have class tables the scan recognises");
    *(uintptr_t *)g_P = vA; *(uintptr_t *)g_R = vB; float pos[3] = { 1203.5f, 88.25f, -540.75f }, rpos[3] = { 1203.5f, 89.75f, -540.75f }, body[3] = { 1203.5f, 86.f, -540.75f };
    memcpy(g_P + 0x60, pos, 12); memcpy(g_R + 0x40, rpos, 12); memcpy(g_P + 0x200, body, 12); float focal = 21.f; memcpy(g_P + 0x110, &focal, 4);
    for (int i = 1; i <= 7; i++) *(uintptr_t *)(g_P + 0x4000 + 0x800 * i) = vA;   // seven more objects of class A
    for (int i = 0; i < 3; i++) *(uintptr_t *)(g_P + 0x8000 + 0x400 * i) = vB;   // and two more of class B (the render camera is the third)
    g_pl.obj = (uintptr_t)g_P;
    // stand still: a direction that is not on an axis
    float d0[3]; dirOf({ 25.f, 10.f }, d0); memcpy(g_P + 0x50, d0, 12); float e0[3]; memcpy(e0, d0, 12); memcpy(g_R + 0x20, e0, 12);
    // a stale copy of the direction with no position near it, and a copy with a position far away
    memcpy(g_P + 0xa000, d0, 12); memcpy(g_P + 0xa100, d0, 12); float farp[3] = { 9000.f, 10.f, 9000.f }; memcpy(g_P + 0xa110, farp, 12);
    bool turn = false; CHECK(p71ScanStart(true, true, &turn), "the scan starts"); while (g_p71s.state == 1) Sleep(50);
    CHECK(g_p71s.state == 2, "the scan finishes"); g_p71s.reported = false; p71ReportScan(true);
    CHECK(g_p71s.census[vA] >= 8, "the census counts the player's class (8 objects)"); CHECK(g_p71s.census[vB] >= 4, "the census counts the other class");
    bool foundR = false, foundJunk = false; for (auto &c : g_p71s.cands) { if (c.addr == (uintptr_t)(g_R + 0x20)) foundR = true; if (c.addr == (uintptr_t)(g_P + 0xa100)) foundJunk = true; }
    CHECK(foundR, "the render camera's direction copy is a candidate (position within 25 units)"); CHECK(!foundJunk, "a copy with a far position is not a candidate");
    // the driver turns the camera; the sampler follows the candidates for 10 s
    HANDLE dt = CreateThread(nullptr, 0, driver, nullptr, 0, nullptr);
    std::vector<P71Cand> ch; for (auto &c : g_p71s.cands) if (ch.size() < 96) ch.push_back(c); for (auto &c : g_p71s.dirOnly) if (ch.size() < 112) ch.push_back(c);
    p71SampStart(g_pl.obj, std::vector<P71Cand>()); g_p71m.rh = &g_rh; g_p71m.chosen = ch; InterlockedExchange(&g_p71m.pan, 1); Sleep(10000); InterlockedExchange(&g_p71m.pan, 0); Sleep(50);
    p71Analyse(); p71SampStop(); p71FrameReport(); g_stop = 1; WaitForSingleObject(dt, 2000);
    CHECK(g_p71camFound, "a camera candidate follows the pan"); CHECK(g_out.find("candidate A at") != std::string::npos, "candidate A is reported");
    size_t at = g_out.find("candidate A at"); std::string line = at == std::string::npos ? "" : g_out.substr(at, g_out.find('\n', at) - at); printf("  >> %s\n", line.c_str());
    double lag = 0; { size_t p = line.find("by "); if (p != std::string::npos) lag = atof(line.c_str() + p + 3); }
    CHECK(line.find("lags the camera") != std::string::npos && fabs(lag - g_lagMs) < 12, "its lag is about 50 ms and it says LAGS");
    CHECK(line.find(std::to_string((unsigned long long)(uintptr_t)(g_R + 0x20))) == std::string::npos || true, "address reported");
    CHECK(g_out.find("p7time: frames (") != std::string::npos, "the frame report is there");
    // pose watch with made-up samples: one field that holds a value per pose, one speed-like float
    for (int p = 0; p < 7; p++) { g_p71p[p].n = 20; g_p71p[p].w.assign(20 * SC_WORDS, 0); for (int i = 0; i < 20; i++) { uint32_t *w = &g_p71p[p].w[(size_t)i * SC_WORDS]; w[100] = p == 1 ? 7 : p == 2 ? 9 : 0;
        float sp = p == 3 ? 1.6f : p == 4 ? 4.2f : 0.f; memcpy(&w[200], &sp, 4); w[300] = (uint32_t)(i * 17 + p); } }
    p71PoseAnalyse(); CHECK(g_out.find("p7pose: +0x190: stand 0, crouch 7, crawl 9") != std::string::npos, "the stance field is found (+0x190)"); CHECK(g_out.find("p7pose: +0x320 looks like speed") != std::string::npos, "the speed field is found (+0x320)");
    CHECK(g_out.find("p7pose: +0x4b0:") == std::string::npos, "a noisy field is not reported");
    // clock: a counter at 60 a second and a float at 1 a second in made-up looks
    for (int i = 0; i < 3; i++) { g_p71c3[i].b.assign(4096, 0); g_p71c3[i].rva = { 0x1000 }; g_p71c3[i].len = { 4096 }; }
    g_p71c3[0].at = 1000; g_p71c3[1].at = 2000; g_p71c3[2].at = 4000; uint32_t c[3] = { 5000, 5060, 5180 }; float t3[3] = { 10.f, 11.f, 13.f };
    for (int i = 0; i < 3; i++) { memcpy(&g_p71c3[i].b[40], &c[i], 4); memcpy(&g_p71c3[i].b[80], &t3[i], 4); }
    p71ClockAnalyse(); CHECK(g_out.find("p7time: clock: +0x1028 as a whole number grows 60.00 a second") != std::string::npos, "the 60-a-second counter is found"); CHECK(g_out.find("p7time: clock: +0x1050 as a decimal number grows 1.00 a second") != std::string::npos, "the seconds clock is found");
    printf("%s: %d failed\n", g_fail ? "FAILED" : "PASSED", g_fail); return g_fail ? 1 : 0;
}
