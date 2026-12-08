// S5a, Bronze route scan (read only). One look at the game's own memory before any second character is tried.
// Off unless JointOps\jointops.ini has [bronze] route_scan=1. It runs once, 60 seconds after the game starts, and writes
// JointOps\route-scan.log. It only reads: no writes into the game, no hooks, no timers, nothing sent over the network.
// The log holds counts, exe offsets (RVAs), section names and yes/no answers. It never holds heap addresses, Steam IDs,
// IP addresses or folder names. The two fixed pointers are the ones Probe 6-2D found (test run 18). Written from our own
// findings (HP-POL-003).
#pragma once
#include <stdarg.h>

static bool g_routeOn = false;
static char g_rsBuf[8192]; static size_t g_rsLen = 0;

static void rsAdd(const char *fmt, ...) {
    if (g_rsLen + 256 >= sizeof g_rsBuf) return;
    va_list ap; va_start(ap, fmt);
    int k = vsnprintf(g_rsBuf + g_rsLen, sizeof g_rsBuf - g_rsLen, fmt, ap);
    va_end(ap);
    if (k > 0) g_rsLen += ((size_t)k < sizeof g_rsBuf - g_rsLen) ? (size_t)k : sizeof g_rsBuf - g_rsLen - 1;
}

// Find an ASCII name in the exe's own image (all non-executable sections), read only, region by region.
// Returns the number of hits and fills the first maxHits exe offsets.
static int rsFindName(const char *name, uint32_t *hits, int maxHits) {
    static BYTE chunk[(1u << 20) + 64];
    size_t nl = strlen(name); int n = 0;
    auto *nt = p6Nt(); if (!nt) return 0;
    BYTE *base = p6Base();
    IMAGE_SECTION_HEADER *sec = IMAGE_FIRST_SECTION(nt);
    for (unsigned i = 0; i < nt->FileHeader.NumberOfSections; i++) {
        if (sec[i].Characteristics & IMAGE_SCN_MEM_EXECUTE) continue;
        uint32_t a = sec[i].VirtualAddress;
        uint32_t end = a + (sec[i].Misc.VirtualSize ? sec[i].Misc.VirtualSize : sec[i].SizeOfRawData);
        uint32_t off = a;
        while (off + nl <= end) {
            MEMORY_BASIC_INFORMATION mi;
            if (!VirtualQuery(base + off, &mi, sizeof mi)) break;
            uint32_t rEnd = (uint32_t)((BYTE *)mi.BaseAddress + mi.RegionSize - base);
            if (rEnd > end) rEnd = end;
            if (rEnd <= off) break;
            if (mi.State == MEM_COMMIT && p6Readable(mi.Protect)) {
                uint32_t o = off;
                while (o + nl <= rEnd) {
                    size_t len = (size_t)(1u << 20) + nl - 1;
                    if (len > (size_t)(rEnd - o)) len = rEnd - o;
                    if (!plRead((uintptr_t)(base + o), chunk, len)) break;
                    for (size_t k = 0; k + nl <= len; k++)
                        if (memcmp(chunk + k, name, nl) == 0) { if (n < maxHits) hits[n] = o + (uint32_t)k; n++; }
                    o += (uint32_t)(len - nl + 1);
                }
            }
            off = rEnd;
        }
    }
    return n;
}

// The two fixed pointers from Probe 6-2D: is there an object, and does it hold a position? No addresses are logged.
static void rsPointers() {
    static const uint32_t kPtr[] = { 0x2ba04a8, 0x2ba15e0 };
    BYTE *base = p6Base();
    uintptr_t objs[2] = { 0, 0};
    for (int i = 0; i < 2; i++) {
        uint32_t rva = kPtr[i];
        uintptr_t obj = 0;
        if (!plRead((uintptr_t)(base + rva), &obj, 8)) { rsAdd("fixed pointer %d (+0x%x): not readable\n", i + 1, rva); continue; }
        if (!obj) { rsAdd("fixed pointer %d (+0x%x): empty\n", i + 1, rva); continue; }
        objs[i] = obj;
        float v[4] = { 0, 0, 0, 0 };
        bool pos = plRead(obj + 0x60, v, 16) && v[3] == 1.0f && fabsf(v[0]) < 1e6f && fabsf(v[1]) < 1e6f && fabsf(v[2]) < 1e6f;
        rsAdd("fixed pointer %d (+0x%x): object present, position %s\n", i + 1, rva, pos ? "valid" : "not valid");
    }
    if (objs[0] && objs[1]) rsAdd("fixed pointers 1 and 2: %s\n", objs[0] == objs[1] ? "same object" : "two different objects");
}

static void routeScanRun() {
    g_rsLen = 0; g_rsBuf[0] = 0;
    auto *nt = p6Nt();
    rsAdd("Bronze route scan (read only). Loader %s\n", JO_VERSION);
    if (!nt) { rsAdd("exe headers not readable: nothing scanned\n"); }
    else {
        rsAdd("exe image: %u bytes, %u sections\n", nt->OptionalHeader.SizeOfImage, nt->FileHeader.NumberOfSections);
        IMAGE_SECTION_HEADER *sec = IMAGE_FIRST_SECTION(nt);
        for (unsigned i = 0; i < nt->FileHeader.NumberOfSections; i++)
            rsAdd("  section %.8s rva 0x%x size %u%s\n", (const char *)sec[i].Name, sec[i].VirtualAddress,
                  sec[i].Misc.VirtualSize, (sec[i].Characteristics & IMAGE_SCN_MEM_EXECUTE) ? " (code, not searched)" : "");
        uint32_t hits[8];
        int n = rsFindName("TppPlayer2", hits, 8);
        rsAdd("name TppPlayer2 in the exe image: %d place(s)", n);
        for (int i = 0; i < n && i < 8; i++) rsAdd(" +0x%x", hits[i]);
        rsAdd("\n");
        n = rsFindName("TppPlayer", hits, 8);
        rsAdd("name TppPlayer (includes TppPlayer2) in the exe image: %d place(s)\n", n);
        rsPointers();
    }
    rsAdd("not checked: live object count (object table layout not verified)\n");
    rsAdd("not checked: mission declaration of a second player (declaration format not verified)\n");
    rsAdd("nothing in the game was changed\n");

    wchar_t p[MAX_PATH]; swprintf(p, MAX_PATH, L"%ls\\route-scan.log", g_dir);
    HANDLE h = CreateFileW(p, GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE) { logf("route scan: could not write route-scan.log"); return; }
    DWORD w = 0; WriteFile(h, g_rsBuf, (DWORD)g_rsLen, &w, nullptr); CloseHandle(h);
    logf("route scan: done, written to route-scan.log (read only; nothing in the game was changed)");
}

static DWORD WINAPI routeThread(LPVOID) {
    Sleep(60000);   // let the game reach its title and load the first map
    routeScanRun();
    return 0;
}

// Called once at start-up. Reads the switch; only starts the thread when [bronze] route_scan=1.
static void routeScanStart(const wchar_t *ini) {
    g_routeOn = GetPrivateProfileIntW(L"bronze", L"route_scan", 0, ini) != 0;
    if (!g_routeOn) { logf("route scan: off ([bronze] route_scan=0); the game's memory was not read for it"); return; }
    logf("route scan: on; it reads the game's memory once, 60 seconds from now, and writes route-scan.log");
    HANDLE t = CreateThread(nullptr, 0, routeThread, nullptr, 0, nullptr);
    if (t) CloseHandle(t);
}
