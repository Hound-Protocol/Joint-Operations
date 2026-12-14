// SPDX-License-Identifier: GPL-3.0-only WITH LicenseRef-JO-Steamworks-MGSV-exception
// Copyright (C) 2026 Hound Protocol and contributors
// E3m, manager watch (pure part, host-tested). Finds out which game code WRITES three fields of the Player2 manager during a
// two-player setup: the info mask (info object + 0x170), the manager flag word (manager + 0x224) and the realizer's wanted-id
// count (realizer + 0x2E). It only sets the processor's own watch (debug registers) on those fields and counts the code that
// touches them. Nothing in the game's memory is changed, no game function is called, no status flag is touched.
// Off unless JointOps\jointops.ini has [bronze] manager_watch=1. The log (JointOps\manager-watch.log) holds exe offsets
// (RVAs), counts and field values only, never heap addresses. Written from our own findings (HP-POL-003).
#pragma once
#include "jo_mgrprobe.h"
#include <stdint.h>
#include <string>

static const int MW_FIELDS = 3;                       // 0 info mask, 1 manager flags, 2 realizer wanted count
static const int MW_PLACES = 16;                      // places (game code positions) kept per field
static const int MW_HINTS = 4;                        // caller hints kept for the first hit of each place
static const unsigned MW_WINDOW_MS = 25000;           // one window: from the first sight of a new manager until this long later
static const unsigned MW_WINDOW_MS_SET2 = 60000;      // set 2 (E3n): the second slot goes active about 5 s after the setup, so the window is longer
static inline unsigned mwWindowMs(int set) { return set == 2 ? MW_WINDOW_MS_SET2 : MW_WINDOW_MS; }
static const int MW_MAX_WINDOWS = 16;
static const long MW_BUSY_TOTAL = 20000;              // hits in one window; above this the window ends early
static const unsigned MW_REARM_MS = 2000;             // watch is set again in every thread this often (new threads)
static const unsigned MW_REARM_MS_SET2 = 500;         // set 2 (E3p): shorter gap, and each re-arm checks whether a thread had lost the watch
static inline unsigned mwRearmMs(int set) { return set == 2 ? MW_REARM_MS_SET2 : MW_REARM_MS; }
// Two field sets. Set 1 (E3m): who writes the mask, the flag word and the wanted count. Set 2 (E3n): who creates and activates the second
// parts-block slot: the controller's extra-slot count (+0x16C) and the states of slot 0 (+0x17C) and slot 1 (+0x180).
static const char *const MW_NAMES[3][MW_FIELDS] = { { "", "", "" },
    { "info mask +0x170", "manager flags +0x224", "realizer wanted count +0x2E" },
    { "controller extra-slot count +0x16C", "controller slot 0 state +0x17C", "controller slot 1 state +0x180" } };
static const int MW_LEN[3][MW_FIELDS] = { { 4, 4, 4 }, { 4, 4, 2 }, { 4, 4, 4 } };      // watched length in bytes

struct MwTarget { uint64_t addr = 0; int len = 0; };

// Where the three fields are for the manager the probe just read. false when a pointer is missing (nothing is watched then).
static inline bool mwTargets(const MgrEnv &e, const MgrResult &r, int set, MwTarget out[MW_FIELDS]) {
    if (set == 2) {                                                  // E3n: only the controller object is needed
        if (!r.ctrlAddr || !mpHeapish(r.ctrlAddr)) return false;
        out[0].addr = r.ctrlAddr + CT_EXTRA;      out[1].addr = r.ctrlAddr + CT_STATES;      out[2].addr = r.ctrlAddr + CT_STATES + 4;
    } else {
        if (r.manager != 1 || !r.vtable || r.info != 1 || !r.mgrAddr || !r.infoAddr) return false;
        uint64_t rz = 0;
        if (!mpU64(e, r.mgrAddr + MG_REALIZER, &rz) || !mpHeapish(rz)) return false;
        out[0].addr = r.infoAddr + IN_M170;       out[1].addr = r.mgrAddr + MG_FLAGS;       out[2].addr = rz + 0x2E;
    }
    for (int k = 0; k < MW_FIELDS; k++) { out[k].len = MW_LEN[set == 2 ? 2 : 1][k]; if (out[k].addr % (uint64_t)out[k].len) return false; }   // the processor needs an aligned address
    return true;
}

struct MwHit {
    volatile uint32_t rva; volatile long n; volatile uint32_t first, last; volatile uint32_t tFirst, tLast;   // times in ms since the window started
    volatile uint32_t hint[MW_HINTS]; volatile int nHint; volatile uint32_t tid;   // tid: the thread of the first hit
    volatile uint32_t tstart; char regs[200];                                        // tstart: where that thread started (game code offset, 0 = unknown); regs: the registers at the first hit, as short words
};
struct MwTable { MwHit h[MW_FIELDS][MW_PLACES]; volatile int used[MW_FIELDS]; volatile long total[MW_FIELDS]; volatile long overflow[MW_FIELDS]; };

static inline void mwClear(MwTable &t) { for (auto &f : t.h) for (auto &x : f) { x.rva = 0; x.n = 0; x.first = x.last = x.tFirst = x.tLast = 0; x.nHint = 0; x.tid = 0; x.tstart = 0; x.regs[0] = 0; for (auto &q : x.hint) q = 0; }
                                         for (int k = 0; k < MW_FIELDS; k++) { t.used[k] = 0; t.total[k] = 0; t.overflow[k] = 0; } }

// One hit of the game code at exe offset rva on field k, which now holds val. Returns the place's slot, and *isNew is true the
// first time that place is seen (the caller may then collect caller hints). -1 when there is no room.
static inline int mwRecord(MwTable &t, int k, uint32_t rva, uint32_t val, uint32_t tMs, bool *isNew, uint32_t tid = 0) {
    *isNew = false;
    __atomic_fetch_add(&t.total[k], 1, __ATOMIC_RELAXED);
    int used = __atomic_load_n(&t.used[k], __ATOMIC_ACQUIRE); if (used > MW_PLACES) used = MW_PLACES;
    for (int i = 0; i < used; i++) if (t.h[k][i].rva == rva) {
        __atomic_fetch_add(&t.h[k][i].n, 1, __ATOMIC_RELAXED); t.h[k][i].last = val; t.h[k][i].tLast = tMs; return i; }
    int slot = __atomic_fetch_add(&t.used[k], 1, __ATOMIC_ACQ_REL);
    if (slot >= MW_PLACES) { __atomic_fetch_add(&t.overflow[k], 1, __ATOMIC_RELAXED); return -1; }
    MwHit &x = t.h[k][slot]; x.first = x.last = val; x.tFirst = x.tLast = tMs; x.nHint = 0; x.tid = tid; x.tstart = 0; x.regs[0] = 0; x.n = 1; x.rva = rva; *isNew = true;
    return slot;
}
// What a register holds, in a word that carries no address of the heap: a small number as hex, a place in the game image as +offset,
// anything else as "ptr" or "big". The register names and values of the game code are facts about the game; no heap address is kept.
static inline void mwClassify(uint64_t v, uint64_t base, uint64_t size, char *out, size_t n) {
    if (v <= 0xFFFFFFFFull) snprintf(out, n, "0x%llX", (unsigned long long)v);
    else if (v >= base && v < base + size) snprintf(out, n, "+0x%llX", (unsigned long long)(v - base));
    else if (v >= 0x10000ull && v < 0x800000000000ull) snprintf(out, n, "ptr");
    else snprintf(out, n, "big");
}
static inline void mwSetInfo(MwTable &t, int k, int slot, uint32_t tstart, const char *regs) {
    if (slot < 0) return;
    MwHit &x = t.h[k][slot]; x.tstart = tstart;
    size_t i = 0; for (; regs && regs[i] && i < sizeof x.regs - 1; i++) x.regs[i] = regs[i];
    x.regs[i] = 0;
}
static inline void mwAddHint(MwTable &t, int k, int slot, uint32_t rva) {
    if (slot < 0) return;
    MwHit &x = t.h[k][slot];
    if (x.nHint >= MW_HINTS) return;
    x.hint[x.nHint] = rva; x.nHint = x.nHint + 1;
}

// When a stack value looks like a return address: it points into the game image and the bytes before it look like a call.
// bytes = the 8 bytes before the value (bytes[7] is the byte just before it).
static inline bool mwLooksLikeReturn(const uint8_t bytes[8]) {
    return bytes[3] == 0xE8 || bytes[2] == 0xFF || bytes[5] == 0xFF || bytes[6] == 0xFF;   // call rel32 | call [..] forms
}

// Text report for one finished window. Counts, offsets and values only.
static inline std::string mwReport(const MwTable &t, int window, double secs, bool busy, int set = 1) {
    std::string s; char b[256];
    snprintf(b, sizeof b, "window %d report (%.1f s%s)\n", window, secs, busy ? ", ended early: too many hits" : ""); s += b;
    for (int k = 0; k < MW_FIELDS; k++) {
        int used = t.used[k] < MW_PLACES ? t.used[k] : MW_PLACES;
        snprintf(b, sizeof b, "  %s: %ld write(s) from %d place(s)%s\n", MW_NAMES[set == 2 ? 2 : 1][k], t.total[k], used, t.overflow[k] ? ", more places than kept" : ""); s += b;
        bool done[MW_PLACES] = {};
        for (int rank = 0; rank < used; rank++) {
            int best = -1; for (int i = 0; i < used; i++) if (!done[i] && (best < 0 || t.h[k][i].n > t.h[k][best].n)) best = i;
            if (best < 0) break;
            done[best] = true;
            const MwHit &x = t.h[k][best];
            snprintf(b, sizeof b, "    after game code +0x%X: %ld time(s), first at +%.1f s wrote 0x%X, last at +%.1f s wrote 0x%X", (unsigned)x.rva, x.n, x.tFirst / 1000.0, (unsigned)x.first, x.tLast / 1000.0, (unsigned)x.last); s += b;
            if (x.nHint > 0) { s += "; callers (INFERRED, from the stack)"; for (int h = 0; h < x.nHint; h++) { snprintf(b, sizeof b, " +0x%X", (unsigned)x.hint[h]); s += b; } }
            if (x.tid) { snprintf(b, sizeof b, "; first on thread %u", (unsigned)x.tid); s += b; }
            if (x.tstart) { snprintf(b, sizeof b, "; that thread started at game code +0x%X", (unsigned)x.tstart); s += b; }
            if (x.regs[0]) { s += "; registers at the first hit: "; s += x.regs; }
            s += "\n";
        }
        if (!used) s += "    nothing wrote it while watched\n";
    }
    return s;
}

// The window state machine. Called every look with the probe result and the time.
struct MwState { bool active = false, have = false; uint64_t mgr = 0, info = 0; uint64_t startMs = 0, lastArmMs = 0; int windows = 0; };
// the objects that start a window: set 1 the manager and its info object, set 2 the block controller
static inline bool mwObjects(const MgrResult &r, int set, uint64_t *a, uint64_t *b) {
    if (set == 2) { *a = r.ctrlAddr; *b = r.manager == 1 ? r.mgrAddr : 0; return r.ctrlAddr != 0; }   // the controller stays the same object; the manager is rebuilt at each setup
    *a = r.mgrAddr; *b = r.infoAddr; return r.manager == 1 && r.vtable && r.info == 1 && r.mgrAddr && r.infoAddr;
}
enum MwAct { MW_NONE = 0, MW_ARM = 1, MW_END = 2, MW_REARM = 3 };
// MW_END means: report and clear the watch. Call mwNext again after it: it may now say MW_ARM (new manager seen).
static inline MwAct mwNext(MwState &st, const MgrResult &r, uint64_t nowMs, bool busy, int set = 1) {
    uint64_t a = 0, b = 0; bool obj = mwObjects(r, set, &a, &b);
    if (set == 2 && st.have && obj && a == st.mgr && st.info == 0 && b != 0) st.info = b;      // the manager showed up after the controller: same window
    bool isNew = obj && (!st.have || a != st.mgr || (b != 0 && b != st.info));
    if (st.active) {
        if (busy || nowMs - st.startMs >= mwWindowMs(set) || isNew) return MW_END;
        if (nowMs - st.lastArmMs >= mwRearmMs(set)) return MW_REARM;
        return MW_NONE;
    }
    if (isNew && st.windows < MW_MAX_WINDOWS) return MW_ARM;
    return MW_NONE;
}
