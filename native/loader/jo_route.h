// SPDX-License-Identifier: GPL-3.0-only WITH LicenseRef-JO-Steamworks-MGSV-exception
// Copyright (C) 2026 Hound Protocol and contributors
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
                            { if (n < maxHits) hits[n] = o + (uint32_t)k; n++; }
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
static uint64_t rsHeapFind(uint64_t value, DWORD maxMs, uint64_t *scannedMb, bool *complete, uintptr_t *hitsOut, int maxHits, int *nHits);
static uint64_t rsHeapFind(uint64_t value, DWORD maxMs, uint64_t *scannedMb, bool *complete, uintptr_t *hitsOut, int maxHits, int *nHits) {
    static BYTE chunk[(1u << 20)];
    uint64_t count = 0, scanned = 0; ULONGLONG t0 = GetTickCount64(); *complete = true; *nHits = 0;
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
                    for (long f = rsFindEq8(chunk, len, 0, value); f >= 0 && *nHits < maxHits; f = rsFindEq8(chunk, len, (size_t)f + 1, value))
                        hitsOut[(*nHits)++] = o + (size_t)f * 8;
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


// Step 4: test, on our own copy, the idea that the game keeps its objects of one type in a vector of pointers, next to a
// record that holds the vector and a limit. Nothing is assumed: it looks for who points at the known player object, how
// long the run of pointers around that slot is, what else sits next to the vector's start, and any small numbers in the
// records near it. Values are logged only when they are small numbers (counts); no addresses, no hashes, no text.
static bool rsObjLike(uint64_t p, uint64_t *vtOut) {
    if (p < 0x10000 || (p & 7)) return false;
    uint64_t v = 0; if (!plRead((uintptr_t)p, &v, 8)) return false;
    auto *nt = p6Nt(); if (!nt) return false;
    uint32_t rva; if (rsClassify(v, (uint64_t)(uintptr_t)p6Base(), nt->OptionalHeader.SizeOfImage, &rva) != RS_IMAGE) return false;
    if (vtOut) *vtOut = v;
    return true;
}
static void rsSmallInts(uintptr_t at, size_t bytes, const char *label) {
    static BYTE b[0x400]; if (bytes > sizeof b) bytes = sizeof b;
    if (!plRead(at, b, bytes)) { rsAdd("      %s: not readable\n", label); return; }
    rsAdd("      %s small numbers (1..1024):", label); int k = 0;
    for (size_t i = 0; i + 8 <= bytes && k < 14; i += 8) { uint64_t q; memcpy(&q, b + i, 8); if (q >= 1 && q <= 1024) { rsAdd(" +0x%x=%llu", (unsigned)i, (unsigned long long)q); k++; } }
    if (!k) { rsAdd(" none"); }
    rsAdd("\n");
}
static void rsVectors(uintptr_t known, uint64_t vt) {
    static uintptr_t refs[64]; int nr = 0; uint64_t mb = 0; bool done = false;
    uint64_t c = rsHeapFind((uint64_t)known, 20000, &mb, &done, refs, 64, &nr);
    rsAdd("pointers to the known player object in the heap: %llu (%s)\n", (unsigned long long)c, done ? "complete" : "partial");
    for (int i = 0; i < nr && i < 4; i++) {
        uintptr_t h = refs[i]; int back = 0, fwd = 0, objs = 0, same = 0, zeros = 0; uint64_t v, e;
        for (; back < 1024; back++) { if (!plRead(h - (back + 1) * 8, &v, 8)) break; if (v == 0) continue; if (!rsObjLike(v, &e)) break; }
        for (; fwd < 1024; fwd++) { if (!plRead(h + (fwd + 1) * 8, &v, 8)) break; if (v == 0) continue; if (!rsObjLike(v, &e)) break; }
        uintptr_t start = h - (uintptr_t)back * 8;
        for (int k = 0; k <= back + fwd; k++) { if (!plRead(start + (uintptr_t)k * 8, &v, 8)) break; if (v == 0) { zeros++; continue; } if (rsObjLike(v, &e)) { objs++; if (e == vt) same++; } }
        rsAdd("  reference %d: sits in a run of %d slot(s) (%d object pointers, %d of the player's class, %d empty); the player is slot %d of the run\n", i + 1, back + fwd + 1, objs, same, zeros, back);
        // the pointers next to the run's start: begin/end/capacity of a vector, or a record that holds it
        uintptr_t holders[8]; int nh = 0; uint64_t mb2 = 0; bool d2 = false;
        rsHeapFind((uint64_t)start, 20000, &mb2, &d2, holders, 8, &nh);
        rsAdd("    slots in the heap holding the run's start: %d\n", nh);
        for (int j = 0; j < nh && j < 3; j++) {
            uint64_t q[17]; if (!plRead(holders[j] - 64, q, sizeof q)) continue;
            rsAdd("    holder %d, slots -8..+8:", j + 1);
            for (int m = 0; m < 17; m++) {
                uint64_t sl = 0; uint32_t rva = 0;
                if (m == 8) { rsAdd(" S"); continue; }
                if (q[m] == 0) rsAdd(" 0");
                else if (rsInVector(q[m], (uint64_t)start, 4096, &sl)) rsAdd(" v+%llu", (unsigned long long)sl);
                else if (q[m] <= 1024) rsAdd(" n=%llu", (unsigned long long)q[m]);
                else if (rsClassify(q[m], (uint64_t)(uintptr_t)p6Base(), 1ull << 32, &rva) == RS_IMAGE && rva < p6Nt()->OptionalHeader.SizeOfImage) rsAdd(" i+0x%x", rva);
                else rsAdd(q[m] <= 0xffffffffull ? " s" : " o");
            }
            rsAdd("\n");
            // records the neighbours point at: small numbers in their first 0x100 bytes (a type limit may be one of them)
            int shown = 0;
            for (int m = 0; m < 17 && shown < 2; m++) {
                if (m == 8 || q[m] <= 0xffffffffull) continue;
                uint64_t sl;
                if (rsInVector(q[m], (uint64_t)start, 4096, &sl)) continue;
                uint32_t rva = 0; if (rsClassify(q[m], (uint64_t)(uintptr_t)p6Base(), p6Nt()->OptionalHeader.SizeOfImage, &rva) == RS_IMAGE) continue;
                char lab[40]; snprintf(lab, sizeof lab, "record at slot %d", m - 8); rsSmallInts((uintptr_t)q[m], 0x100, lab); shown++;
            }
        }
    }
}

// Compare the known player object with other objects of the same class: where do they differ? Small numbers that differ
// on both sides (0 and 1, say) are where a player index could be. Offsets and small numbers only.
static void rsCompare(uintptr_t known) {
    static uint64_t a[64], b[64]; int shown = 0;
    if (!known || !plRead(known, a, sizeof a)) { rsAdd("compare: the known player object is not readable\n"); return; }
    for (int i = 0; i < g_rsHeapHitN && shown < 3; i++) {
        uintptr_t h = g_rsHeapHits[i]; if (h == known || !plRead(h, b, sizeof b)) continue;
        int out[12]; int k = rsSmallDiffs(a, b, 64, 64, out, 12);
        rsAdd("compare with other object %d: %d of 64 slots differ; small numbers that differ:", shown + 1, rsDiffSlots(a, b, 64));
        for (int m = 0; m < k && m < 12; m++) rsAdd(" +0x%x(%llu/%llu)", out[m] * 8, (unsigned long long)a[out[m]], (unsigned long long)b[out[m]]);
        if (!k) { rsAdd(" none"); }
        rsAdd("\n"); shown++;
    }
}


// Step 5: check, on our own copy, what an outside reverse-engineering wiki (FoxRe, credited in the research log) says about the
// game's object manager: a singleton that holds 128 type slots, type 0 being the player type, each slot holding an active count.
// These are leads, not facts: this looks, reads, and logs what is really there. Counts and exe offsets only.
static void rsKinds(const uint64_t *q, int n, int firstSlot, const char *label) {
    BYTE *base = p6Base(); auto *nt = p6Nt(); uint64_t img = nt ? nt->OptionalHeader.SizeOfImage : 0;
    rsAdd("      %s:", label);
    for (int i = 0; i < n; i++) {
        uint32_t rva = 0; (void)firstSlot;
        if (q[i] == 0) rsAdd(" 0");
        else if (q[i] <= 1024) rsAdd(" n=%llu", (unsigned long long)q[i]);
        else if (rsClassify(q[i], (uint64_t)(uintptr_t)base, img, &rva) == RS_IMAGE) rsAdd(" i+0x%x", rva);
        else rsAdd(q[i] <= 0xffffffffull ? " s" : " o");
    }
    rsAdd("\n");
}
static void rsManager(uintptr_t known) {
    BYTE *base = p6Base(); auto *nt = p6Nt(); if (!base || !nt) return;
    uint64_t b = (uint64_t)(uintptr_t)base, img = nt->OptionalHeader.SizeOfImage;
    rsAdd("object manager (an outside wiki says: pointer at +0x2c389a0, class table at +0x23073c0, 128 type slots at +0x30):\n");
    uint64_t q0 = 0; uint32_t rva = 0;
    if (!plRead((uintptr_t)(base + 0x2c389a0), &q0, 8)) { rsAdd("  +0x2c389a0 is not readable\n"); return; }
    uintptr_t mgr = 0; uint64_t vt = 0;
    if (rsClassify(q0, b, img, &rva) == RS_IMAGE) { mgr = (uintptr_t)(base + 0x2c389a0); vt = q0; rsAdd("  +0x2c389a0 holds the object itself (its first 8 bytes are an exe address)\n"); }
    else if (q0 >= 0x10000 && rsObjLike(q0, &vt)) { mgr = (uintptr_t)q0; rsAdd("  +0x2c389a0 holds a pointer to an object\n"); }
    else { rsAdd("  +0x2c389a0 holds neither an object nor a pointer to one (kind %d)\n", (int)rsClassify(q0, b, img, &rva)); return; }
    rva = 0; rsClassify(vt, b, img, &rva);
    rsAdd("  its class table is at +0x%x: %s the wiki's +0x23073c0\n", rva, rva == 0x23073c0 ? "matches" : "DIFFERS from");
    uint64_t slots[128]; if (!plRead(mgr + 0x30, slots, sizeof slots)) { rsAdd("  type slot array not readable\n"); return; }
    int present = 0; for (int i = 0; i < 128; i++) if (slots[i]) present++;
    rsAdd("  type slots present: %d of 128; active counts (type=count):", present);
    int shown = 0;
    for (int i = 0; i < 128 && shown < 40; i++) {
        if (!slots[i]) continue;
        uint32_t n = 0;
        if (plRead((uintptr_t)slots[i] + 0x40, &n, 4)) { rsAdd(" %d=%u", i, n); shown++; }
    }
    rsAdd("\n");
    if (!slots[0]) { rsAdd("  type 0 has no slot\n"); return; }
    uintptr_t ts = (uintptr_t)slots[0]; uint64_t t[9];
    if (!plRead(ts, t, sizeof t)) { rsAdd("  type 0 slot not readable\n"); return; }
    rsKinds(t, 9, 0, "type 0 slot, 9 slots of 8 bytes (n=number, i+=exe offset, o=other)");
    rsSmallInts(ts, 0x48, "type 0 slot");
    if (t[1] > 0xffffffffull) {   // the wiki puts a type descriptor at +0x08
        uint64_t dv = 0; if (plRead((uintptr_t)t[1], &dv, 8) && rsClassify(dv, b, img, &rva) == RS_IMAGE) rsAdd("      the record at +0x08 starts with an exe address +0x%x\n", rva);
        rsSmallInts((uintptr_t)t[1], 0x100, "the record at +0x08 (a limit may be one of these)");
    }
    // which pointer of the slot leads to a list that holds the known player object, and at which place in it?
    bool found = false;
    for (int f = 0; f < 9; f++) {
        if (t[f] <= 0xffffffffull || rsClassify(t[f], b, img, &rva) == RS_IMAGE) continue;
        uint64_t list[64]; if (!plRead((uintptr_t)t[f], list, sizeof list)) continue;
        for (int k = 0; k < 64; k++) if (known && list[k] == (uint64_t)known) {
            int entries = 0; for (int m = 0; m < 64; m++) if (list[m]) entries++;
            rsAdd("      slot field +0x%x leads to a list that holds the known player object at place %d (%d non-empty places in its first 64)\n", f * 8, k, entries); found = true; break;
        }
    }
    if (!found) rsAdd("      none of the slot's pointers lead to a list (first 64 places) that holds the known player object\n");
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
        uint64_t c = rsHeapFind(vt, 20000, &mb, &done, g_rsHeapHits, 256, &g_rsHeapHitN);
        rsAdd("heap: %llu slot(s) hold the player object's class table (an upper bound for live objects of that class); scanned %llu MB, %s\n",
              (unsigned long long)c, (unsigned long long)mb, done ? "complete" : "stopped at 20 s, partial");
        rsHits(obj);
        rsVectors(obj, vt);
        rsCompare(obj);
        rsManager(obj);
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
