// S5a, Bronze route scan (read only). One look at the game's own memory before any second character is tried.
// Off unless JointOps\jointops.ini has [bronze] route_scan=1. It runs once, 60 seconds after the game starts, and writes
// JointOps\route-scan.log. It only reads: no writes into the game, no hooks, no timers, nothing sent over the network.
// The log holds counts, exe offsets (RVAs), section names and yes/no answers. It never holds heap addresses, Steam IDs,
// IP addresses or folder names. The two fixed pointers are the ones Probe 6-2D found (test run 18). Written from our own
// findings (HP-POL-003).
#pragma once
#include <stdarg.h>
#include <ctype.h>
#include "jo_routeutil.h"

static bool g_routeOn = false;
static char g_rsBuf[16384]; static size_t g_rsLen = 0;

static void rsAdd(const char *fmt, ...) {
    if (g_rsLen + 256 >= sizeof g_rsBuf) return;
    va_list ap; va_start(ap, fmt);
    int k = vsnprintf(g_rsBuf + g_rsLen, sizeof g_rsBuf - g_rsLen, fmt, ap);
    va_end(ap);
    if (k > 0) g_rsLen += ((size_t)k < sizeof g_rsBuf - g_rsLen) ? (size_t)k : sizeof g_rsBuf - g_rsLen - 1;
}

// Find an ASCII name in the exe's own image (all non-executable sections), read only, region by region.
// Returns the number of hits and fills the first maxHits exe offsets.
static int rsFindName(const char *name, uint32_t *hits, int maxHits, int *exactOut = nullptr, bool onlyExact = false) {
    static BYTE chunk[(1u << 20) + 64];
    size_t nl = strlen(name); int n = 0; int exact = 0;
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
                        if (memcmp(chunk + k, name, nl) == 0) {
                            bool ex = rsExactName(chunk, len, k, nl); if (ex) exact++;
                            if (onlyExact && !ex) continue;
                            if (n < maxHits) hits[n] = o + (uint32_t)k; n++;
                        }
                    o += (uint32_t)(len - nl + 1);
                }
            }
            off = rEnd;
        }
    }
    if (exactOut) *exactOut = exact;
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


// Which section holds this exe offset? (name only)
static const char *rsSectionOf(uint32_t rva, char *out) {
    auto *nt = p6Nt(); strcpy(out, "?"); if (!nt) return out;
    IMAGE_SECTION_HEADER *sec = IMAGE_FIRST_SECTION(nt);
    for (unsigned i = 0; i < nt->FileHeader.NumberOfSections; i++) {
        uint32_t a = sec[i].VirtualAddress, e = a + sec[i].Misc.VirtualSize;
        if (rva >= a && rva < e) { snprintf(out, 16, "%.8s", (const char *)sec[i].Name); break; }
    }
    return out;
}

// Slots (8 bytes) in the exe's non-code sections that hold the absolute address of a name: these are the records that name
// a class. Returns how many were found and fills the first max exe offsets of the slots. Read only.
static int rsFindRefs(uint32_t nameRva, uint32_t *slots, int max) {
    static BYTE chunk[(1u << 20)];
    auto *nt = p6Nt(); if (!nt) return 0;
    BYTE *base = p6Base(); uint64_t want = (uint64_t)(uintptr_t)(base + nameRva); int n = 0;
    IMAGE_SECTION_HEADER *sec = IMAGE_FIRST_SECTION(nt);
    for (unsigned i = 0; i < nt->FileHeader.NumberOfSections; i++) {
        if (sec[i].Characteristics & IMAGE_SCN_MEM_EXECUTE) continue;
        uint32_t a = (sec[i].VirtualAddress + 7) & ~7u, end = sec[i].VirtualAddress + sec[i].Misc.VirtualSize;
        for (uint32_t o = a; o + 8 <= end; ) {
            size_t len = sizeof chunk; if (len > (size_t)(end - o)) len = (size_t)(end - o); len &= ~(size_t)7;
            if (!len) break;
            if (!plRead((uintptr_t)(base + o), chunk, len)) { o += (uint32_t)len; continue; }
            for (size_t k = 0; k + 8 <= len; k += 8) { uint64_t q; memcpy(&q, chunk + k, 8); if (q == want) { if (n < max) slots[n] = o + (uint32_t)k; n++; } }
            o += (uint32_t)len;
        }
    }
    return n;
}

// The 24 slots around a name record, as kinds only: "i+0xRVA" = points into the exe, "0" = empty, "s" = a small number
// (an id or hash, value not logged), "o" = something else. The name slot itself is marked N.
static void rsNeighbours(uint32_t slotRva, uint64_t vt) {
    BYTE *base = p6Base(); auto *nt = p6Nt(); uint64_t imgSize = nt ? nt->OptionalHeader.SizeOfImage : 0;
    uint64_t q[24]; int firstSlot = -8;
    if (!plRead((uintptr_t)(base + slotRva) - 64, q, sizeof q)) { rsAdd("      neighbours not readable\n"); return; }
    rsAdd("      slots -8..+15:");
    bool vtHere = false;
    for (int i = 0; i < 24; i++) {
        if (i + firstSlot == 0) { rsAdd(" N"); continue; }
        uint32_t rva = 0; RsKind k = rsClassify(q[i], (uint64_t)(uintptr_t)base, imgSize, &rva);
        if (vt && q[i] == vt) vtHere = true;
        if (k == RS_IMAGE) rsAdd(" i+0x%x", rva); else rsAdd(k == RS_ZERO ? " 0" : k == RS_SMALL ? " s" : " o");
    }
    rsAdd("\n");
    if (vt) rsAdd("      the player object's class table is among these slots: %s\n", vtHere ? "YES" : "no");
}

// Count 8-byte slots in the game's own heap (private memory) that hold value. Stops after maxMs. Read only, one pass.
static uintptr_t g_rsHeapHits[256]; static int g_rsHeapHitN = 0;   // where the first hits sit (not logged)
static uint64_t rsCountInHeap(uint64_t value, DWORD maxMs, uint64_t *scannedMb, bool *complete) {
    static BYTE chunk[(1u << 20)];
    uint64_t count = 0, scanned = 0; ULONGLONG t0 = GetTickCount64(); *complete = true; g_rsHeapHitN = 0;
    SYSTEM_INFO si; GetSystemInfo(&si);
    uintptr_t a = (uintptr_t)si.lpMinimumApplicationAddress, hi = (uintptr_t)si.lpMaximumApplicationAddress;
    while (a < hi) {
        if (GetTickCount64() - t0 > maxMs) { *complete = false; break; }
        MEMORY_BASIC_INFORMATION mi;
        if (!VirtualQuery((void *)a, &mi, sizeof mi)) break;
        uintptr_t rEnd = (uintptr_t)mi.BaseAddress + mi.RegionSize;
        if (mi.State == MEM_COMMIT && mi.Type == MEM_PRIVATE && p6Readable(mi.Protect)) {
            for (uintptr_t o = (uintptr_t)mi.BaseAddress; o < rEnd; ) {
                size_t len = sizeof chunk; if (len > rEnd - o) len = rEnd - o;
                if (plRead(o, chunk, len)) {
                    count += rsCountEq8(chunk, len & ~(size_t)7, value); scanned += len;
                    for (long f = rsFindEq8(chunk, len, 0, value); f >= 0 && g_rsHeapHitN < 256; f = rsFindEq8(chunk, len, (size_t)f + 1, value))
                        g_rsHeapHits[g_rsHeapHitN++] = o + (size_t)f * 8;
                }
                o += len;
                if (GetTickCount64() - t0 > maxMs) { *complete = false; break; }
            }
        }
        a = rEnd; if (!*complete) break;
        Sleep(0);   // be kind to the game's own threads
    }
    *scannedMb = scanned >> 20; return count;
}


// Step 3: which of the heap hits look like real player objects? Same layout as the known one: a position at +0x60 with the
// 1.0 after it. Counts only; no addresses, no coordinates are logged.
static void rsHits(uintptr_t known) {
    int n = g_rsHeapHitN, valid = 0, same = 0, other = 0, includesKnown = 0, regions = 0;
    uintptr_t seen[64]; int ns = 0; float kv[4] = { 0, 0, 0, 0 };
    bool kOk = known && plRead(known + 0x60, kv, 16);
    for (int i = 0; i < n; i++) {
        uintptr_t h = g_rsHeapHits[i]; if (h == known) includesKnown = 1;
        MEMORY_BASIC_INFORMATION mi; if (VirtualQuery((void *)h, &mi, sizeof mi)) {
            bool f = false; for (int j = 0; j < ns; j++) if (seen[j] == (uintptr_t)mi.AllocationBase) f = true;
            if (!f && ns < 64) { seen[ns++] = (uintptr_t)mi.AllocationBase; regions++; }
        }
        float v[4];
        if (plRead(h + 0x60, v, 16) && v[3] == 1.0f && fabsf(v[0]) < 1e6f && fabsf(v[1]) < 1e6f && fabsf(v[2]) < 1e6f) {
            valid++;
            if (kOk && fabsf(v[0] - kv[0]) < 0.01f && fabsf(v[1] - kv[1]) < 0.01f && fabsf(v[2] - kv[2]) < 0.01f) same++; else other++;
        }
    }
    rsAdd("heap hits examined: %d (the known player object is one of them: %s), spread over %d memory block(s)\n", n, includesKnown ? "yes" : "no", regions);
    rsAdd("  with a player-like position at +0x60: %d (at the known player's position: %d, at another position: %d); the rest: %d\n", valid, same, other, n - valid);
}

// How a name's text sits in its string: what comes right before and after it (kinds only).
static void rsNameContext(const uint32_t *hits, int n) {
    BYTE *base = p6Base(); int after0 = 0, afterAlnum = 0, afterOther = 0, before0 = 0, beforeAlnum = 0, beforeOther = 0;
    for (int i = 0; i < n; i++) {
        BYTE b = 0, a = 0;
        if (plRead((uintptr_t)(base + hits[i]) - 1, &b, 1)) { if (b == 0) before0++; else if (isalnum(b) || b == '_') beforeAlnum++; else beforeOther++; }
        if (plRead((uintptr_t)(base + hits[i]) + 10, &a, 1)) { if (a == 0) after0++; else if (isalnum(a) || a == '_') afterAlnum++; else afterOther++; }
    }
    rsAdd("the %d TppPlayer2 places: text before is zero/letter-or-digit/other = %d/%d/%d, text after = %d/%d/%d\n", n, before0, beforeAlnum, beforeOther, after0, afterAlnum, afterOther);
}

// Slots of 4 bytes (aligned) in the exe's non-code sections that equal an exe offset: another way a record can point at a name.
static int rsFindRefs32(uint32_t nameRva) {
    static BYTE chunk[(1u << 20)];
    auto *nt = p6Nt(); if (!nt) return 0;
    BYTE *base = p6Base(); int n = 0;
    IMAGE_SECTION_HEADER *sec = IMAGE_FIRST_SECTION(nt);
    for (unsigned i = 0; i < nt->FileHeader.NumberOfSections; i++) {
        if (sec[i].Characteristics & IMAGE_SCN_MEM_EXECUTE) continue;
        uint32_t a = (sec[i].VirtualAddress + 3) & ~3u, end = sec[i].VirtualAddress + sec[i].Misc.VirtualSize;
        for (uint32_t o = a; o + 4 <= end; ) {
            size_t len = sizeof chunk; if (len > (size_t)(end - o)) len = (size_t)(end - o); len &= ~(size_t)3;
            if (!len) break;
            if (!plRead((uintptr_t)(base + o), chunk, len)) { o += (uint32_t)len; continue; }
            for (size_t k = 0; k + 4 <= len; k += 4) { uint32_t q; memcpy(&q, chunk + k, 4); if (q == nameRva) n++; }
            o += (uint32_t)len;
        }
    }
    return n;
}

// Step 2: what the second character's class looks like, still read only.
static void rsDeeper() {
    BYTE *base = p6Base(); auto *nt = p6Nt(); if (!nt || !base) return;
    uint64_t imgSize = nt->OptionalHeader.SizeOfImage, b = (uint64_t)(uintptr_t)base;
    // the player object we already know, and the table its first 8 bytes point to (the class table)
    uintptr_t obj = 0; uint64_t vt = 0; uint32_t vtRva = 0; char sn[16];
    if (plRead((uintptr_t)(base + 0x2ba04a8), &obj, 8) && obj && plRead(obj, &vt, 8)) {
        RsKind k = rsClassify(vt, b, imgSize, &vtRva);
        if (k == RS_IMAGE) rsAdd("player object: its class table is at exe offset +0x%x (section %s)\n", vtRva, rsSectionOf(vtRva, sn));
        else { rsAdd("player object: its first 8 bytes are not an exe address (kind %d)\n", (int)k); vt = 0; }
    } else rsAdd("player object: not readable\n");
    // the exact names, and what records point at them
    static const char *kNames[2] = { "TppPlayer2", "TppPlayer" };
    for (int w = 0; w < 2; w++) {
        uint32_t hits[16]; int exact = 0;
        int n = rsFindName(kNames[w], hits, 16, &exact, true);
        rsAdd("exact name %s (a whole C string): %d place(s)", kNames[w], n);
        for (int i = 0; i < n && i < 16; i++) rsAdd(" +0x%x", hits[i]);
        rsAdd("\n");
        for (int i = 0; i < n && i < 6; i++) {
            uint32_t slots[8]; int r = rsFindRefs(hits[i], slots, 8);
            rsAdd("  name at +0x%x is held by %d slot(s)", hits[i], r);
            for (int j = 0; j < r && j < 8; j++) rsAdd(" +0x%x", slots[j]);
            rsAdd("\n");
            rsAdd("  as a 4-byte exe offset the name is held by %d slot(s)\n", rsFindRefs32(hits[i]));
            for (int j = 0; j < r && j < 2; j++) rsNeighbours(slots[j], vt);
        }
    }
    // how many places in the heap hold the player class table: an upper bound for live objects of that class
    if (vt) {
        uint64_t mb = 0; bool done = false;
        uint64_t c = rsCountInHeap(vt, 20000, &mb, &done);
        rsAdd("heap: %llu slot(s) hold the player object's class table (an upper bound for live objects of that class); scanned %llu MB, %s\n",
              (unsigned long long)c, (unsigned long long)mb, done ? "complete" : "stopped at 20 s, partial");
        rsHits(obj);
    } else rsAdd("heap: not counted (no class table)\n");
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
        uint32_t hits[16];
        int n = rsFindName("TppPlayer2", hits, 16);
        rsAdd("name TppPlayer2 in the exe image: %d place(s)", n);
        for (int i = 0; i < n && i < 16; i++) rsAdd(" +0x%x", hits[i]);
        rsAdd("\n");
        rsNameContext(hits, n > 16 ? 16 : n);
        n = rsFindName("TppPlayer", hits, 16);
        rsAdd("name TppPlayer (includes TppPlayer2) in the exe image: %d place(s)\n", n);
        rsPointers();
        rsDeeper();
    }
    rsAdd("not checked: exact live object count (only an upper bound from the heap pass above)\n");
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
