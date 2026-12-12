// S5b, Bronze manager probe (read only). Looks at the game's Player2 manager once, to learn how many players a free-roam
// session really has. Off unless JointOps\jointops.ini has [bronze] manager_probe=1. It writes JointOps\manager-probe.log.
//
// RULES (CLAUDE.md 3 and the JO-INV-13 report): this file only READS. It never writes into the game, never sets a game
// status flag (above all never S_IS_ONLINE), never fakes a session and never calls a game function. The log holds counts,
// flags and exe offsets (RVAs), never heap addresses. The host test fails if a write call appears in this file.
// Offsets come from our own static work on build 1.0.15.4 (JO-INV-13, parts 1 and 2); they are leads until this probe
// confirms them. Written from our own findings (HP-POL-003).
#pragma once
#include <stdint.h>
#include <stddef.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

// Reads n bytes at an absolute address. Returns false when the memory cannot be read. Never faults.
typedef bool (*MgrRead)(void *ctx, uint64_t addr, void *out, size_t n);

struct MgrEnv { uint64_t base = 0, imageSize = 0; MgrRead rd = nullptr; void *ctx = nullptr; };

// exe offsets (RVAs), build 1.0.15.4
static const uint32_t MP_CAMERA_VTABLE = 0x20F08C8;     // fox::gr::Camera vtable (what the old "player object" really is)
static const uint32_t MP_CAMERA_PTR1 = 0x2BA04A8;        // s_pCamera
static const uint32_t MP_CAMERA_PTR2 = 0x2BA15E0;        // g_defaultCamera
static const uint32_t MP_BLOCKCTRL = 0x2C1B0F8;          // Player2BlockController::s_instance
static const uint32_t MP_CALLBACK = 0x9BD5E0;            // AdditionalMtarCallbackImpl, must sit at C+0x130
static const uint32_t MP_VT_IFACE = 0x22953D0, MP_VT_PLAYER2 = 0x2295490, MP_VT_BASE = 0x2294C30;   // Player2GameObjectImpl vtables
static const uint32_t MP_STATUS_ONLINE = 0x2BD6B40;      // S_IS_ONLINE byte (read only; never set)
static const uint32_t MP_STATUS_NOTIME = 0x2BD6960;      // S_IS_NO_TIME_ELAPSE_MISSION byte
// manager fields
static const uint32_t MG_FLAGS = 0x224, MG_TOTAL = 0x228, MG_REALIZED = 0x22C, MG_CAPPED = 0x230, MG_LOCAL = 0x234, MG_ELEMS = 0x398;
// realization maps (JO-INV-13 part 3; offsets from the decompile, leads until this probe confirms them)
static const uint32_t MG_ID2PLAYER = 0x90, MG_ID2ELEM = 0x98, MG_LOCALREAL = 0x238, MG_REALIZER = 0xC0;   // realizer: +0x28 new, +0x2A unrealize, +0x2C rest, +0x2E wanted, +0x3A total, +0x3C realized (u16)
static const uint32_t MG_ELEM_STRIDE = 0x6A8, EL_NPLAYERS = 0x08, EL_FIRST = 0x0C;

struct MgrResult {
    // steps: each is 0 = not reached, 1 = ok, 2 = failed
    int camera1 = 0, camera2 = 0;          // do the old fixed pointers lead to the Camera vtable?
    int blockCtrl = 0, callback = 0, manager = 0, vtable = 0;   // vtable: 1 iface, 2 player2, 3 base, 0 none
    uint32_t flags = 0, total = 0, realized = 0, capped = 0, local = 0;
    int consistent = 0;                    // counts agree with each other
    int nElems = 0; uint32_t elemPlayers[4] = {0, 0, 0, 0}, elemFirst[4] = {0, 0, 0, 0};
    int statusOnline = -1, statusNoTime = -1;   // -1 unread
    // realization (read only): which ids the engine has realized
    int maps = 0;                          // 1 = maps read, 2 = not readable
    uint32_t localReal = 0; int nIds = 0; uint16_t idPlayer[16] = {}; uint8_t idElem[16] = {};
    int realizer = 0; uint16_t rzNew = 0, rzUnreal = 0, rzRest = 0, rzWanted = 0, rzTotal = 0, rzRealized = 0;   // realizer: 1 = read, 2 = not readable
    char why[96] = "";                     // first thing that stopped the probe
};

static inline bool mpImage(const MgrEnv &e, uint64_t v, uint32_t *rva) {
    if (v < e.base || v >= e.base + e.imageSize) return false;
    if (rva) *rva = (uint32_t)(v - e.base);
    return true;
}
static inline bool mpU64(const MgrEnv &e, uint64_t a, uint64_t *v) { return a && e.rd(e.ctx, a, v, 8); }
static inline bool mpU32(const MgrEnv &e, uint64_t a, uint32_t *v) { return a && e.rd(e.ctx, a, v, 4); }
static inline bool mpU8(const MgrEnv &e, uint64_t a, uint8_t *v) { return a && e.rd(e.ctx, a, v, 1); }
static inline bool mpHeapish(uint64_t v) { return v > 0x10000ull && v < 0x0000800000000000ull && (v & 7) == 0; }

static inline void mpFail(MgrResult &r, const char *w) { if (!r.why[0]) snprintf(r.why, sizeof r.why, "%s", w); }

// The whole probe. Reads only. Every pointer is checked before it is followed.
static inline void mgrProbe(const MgrEnv &e, MgrResult &r) {
    uint64_t p = 0, o = 0; uint32_t rva = 0;
    // 1. the old fixed pointers: are they Cameras?
    if (mpU64(e, e.base + MP_CAMERA_PTR1, &p) && mpHeapish(p) && mpU64(e, p, &o)) r.camera1 = (mpImage(e, o, &rva) && rva == MP_CAMERA_VTABLE) ? 1 : 2;
    if (mpU64(e, e.base + MP_CAMERA_PTR2, &p) && mpHeapish(p) && mpU64(e, p, &o)) r.camera2 = (mpImage(e, o, &rva) && rva == MP_CAMERA_VTABLE) ? 1 : 2;
    // 2. the block controller and the manager
    uint64_t B = 0, C = 0, cb = 0, M = 0;
    if (!mpU64(e, e.base + MP_BLOCKCTRL, &B) || !mpHeapish(B)) { r.blockCtrl = 2; mpFail(r, "block controller pointer is empty"); return; }
    r.blockCtrl = 1;
    if (!mpU64(e, B + 0x10, &C) || !mpHeapish(C)) { r.callback = 2; mpFail(r, "block controller implementation is empty"); return; }
    if (!mpU64(e, C + 0x130, &cb) || !mpImage(e, cb, &rva) || rva != MP_CALLBACK) { r.callback = 2; mpFail(r, "callback address does not match"); return; }
    r.callback = 1;
    if (!mpU64(e, C + 0x138, &M) || !mpHeapish(M)) { r.manager = 2; mpFail(r, "manager pointer is empty"); return; }
    r.manager = 1;
    if (!mpU64(e, M, &o) || !mpImage(e, o, &rva)) { r.vtable = 0; mpFail(r, "manager has no class table"); return; }
    r.vtable = rva == MP_VT_IFACE ? 1 : rva == MP_VT_PLAYER2 ? 2 : rva == MP_VT_BASE ? 3 : 0;
    if (!r.vtable) { mpFail(r, "manager class table is not a Player2 one"); return; }
    // 3. the fields
    if (!mpU32(e, M + MG_FLAGS, &r.flags) || !mpU32(e, M + MG_TOTAL, &r.total) || !mpU32(e, M + MG_REALIZED, &r.realized) ||
        !mpU32(e, M + MG_CAPPED, &r.capped) || !mpU32(e, M + MG_LOCAL, &r.local)) { mpFail(r, "manager fields not readable"); return; }
    r.consistent = r.total <= 16 && r.realized <= r.total && r.capped <= 4 && r.capped == (r.realized < 4 ? r.realized : 4) && r.local <= 16;
    // 4. the elements (only when the counts make sense)
    uint64_t E = 0;
    if (r.consistent && r.capped >= 1 && mpU64(e, M + MG_ELEMS, &E) && mpHeapish(E)) {
        for (uint32_t k = 0; k < r.capped && k < 4; k++) {
            uint64_t el = E + (uint64_t)k * MG_ELEM_STRIDE;
            if (!mpU32(e, el + EL_NPLAYERS, &r.elemPlayers[k]) || !mpU32(e, el + EL_FIRST, &r.elemFirst[k])) break;
            r.nElems++;
        }
    }
    // 4b. which ids are realized: the id maps and the realizer counts
    if (r.consistent) {
        uint32_t n = r.total < 16 ? r.total : 16; uint64_t m1 = 0, m2 = 0; uint32_t lr = 0;
        bool okm = mpU64(e, M + MG_ID2PLAYER, &m1) && mpHeapish(m1) && mpU64(e, M + MG_ID2ELEM, &m2) && mpHeapish(m2) && mpU32(e, M + MG_LOCALREAL, &lr);
        for (uint32_t k = 0; okm && k < n; k++) okm = e.rd(e.ctx, m1 + 2ull * k, &r.idPlayer[k], 2) && e.rd(e.ctx, m2 + k, &r.idElem[k], 1);
        if (okm) { r.maps = 1; r.nIds = (int)n; r.localReal = lr; } else r.maps = 2;
        uint64_t rz = 0;
        if (mpU64(e, M + MG_REALIZER, &rz) && mpHeapish(rz) && e.rd(e.ctx, rz + 0x28, &r.rzNew, 2) && e.rd(e.ctx, rz + 0x2A, &r.rzUnreal, 2) && e.rd(e.ctx, rz + 0x2C, &r.rzRest, 2) &&
            e.rd(e.ctx, rz + 0x2E, &r.rzWanted, 2) && e.rd(e.ctx, rz + 0x3A, &r.rzTotal, 2) && e.rd(e.ctx, rz + 0x3C, &r.rzRealized, 2)) r.realizer = 1; else r.realizer = 2;
    }
    // 5. two status bytes, read only
    uint8_t b = 0;
    if (mpU8(e, e.base + MP_STATUS_ONLINE, &b)) r.statusOnline = b;
    if (mpU8(e, e.base + MP_STATUS_NOTIME, &b)) r.statusNoTime = b;
}

// True when two results show the same state (used to log only changes). The text of "why" is ignored.
static inline bool mgrSame(const MgrResult &a, const MgrResult &b) {
    if (a.camera1 != b.camera1 || a.camera2 != b.camera2 || a.blockCtrl != b.blockCtrl || a.callback != b.callback || a.manager != b.manager || a.vtable != b.vtable) return false;
    if (a.flags != b.flags || a.total != b.total || a.realized != b.realized || a.capped != b.capped || a.local != b.local || a.consistent != b.consistent) return false;
    if (a.maps != b.maps || a.nIds != b.nIds || a.localReal != b.localReal || a.realizer != b.realizer || a.rzNew != b.rzNew || a.rzUnreal != b.rzUnreal || a.rzRest != b.rzRest || a.rzWanted != b.rzWanted || a.rzTotal != b.rzTotal || a.rzRealized != b.rzRealized) return false;
    for (int k = 0; k < 16; k++) if (a.idPlayer[k] != b.idPlayer[k] || a.idElem[k] != b.idElem[k]) return false;
    if (a.nElems != b.nElems || a.statusOnline != b.statusOnline || a.statusNoTime != b.statusNoTime) return false;
    for (int k = 0; k < 4; k++) if (a.elemPlayers[k] != b.elemPlayers[k] || a.elemFirst[k] != b.elemFirst[k]) return false;
    return true;
}

// One text block for the log. Counts, flags and yes/no only; no addresses.
static inline int mgrFormat(const MgrResult &r, char *out, size_t cap) {
    auto yn = [](int v) { return v == 1 ? "yes" : v == 2 ? "NO" : "not reached"; };
    int n = snprintf(out, cap,
        "manager probe (read only; nothing in the game was changed)\n"
        "old fixed pointer 1 is a Camera: %s\nold fixed pointer 2 is a Camera: %s\n"
        "block controller found: %s\ncallback matches: %s\nmanager found: %s\nmanager class table: %s\n",
        yn(r.camera1), yn(r.camera2), yn(r.blockCtrl), yn(r.callback), yn(r.manager),
        r.vtable == 1 ? "Player2GameObjectImpl (interface)" : r.vtable == 2 ? "Player2GameObjectImpl (player)" : r.vtable == 3 ? "Player2GameObject (base)" : "not a Player2 table");
    if (n < 0 || (size_t)n >= cap) return n;
    if (r.manager == 1 && r.vtable) {
        n += snprintf(out + n, cap - (size_t)n,
            "flags 0x%X (online-mode bit 0x100: %s, host bit 4: %s, avatar-borrow bits 13+14 (0x6000): %s)\ntotal %u, realized %u, elements %u, local index %u\ncounts consistent: %s\n",
            r.flags, (r.flags & 0x100) ? "SET" : "clear", (r.flags & 4) ? "set" : "clear", (r.flags & 0x6000) == 0x6000 ? "SET" : (r.flags & 0x6000) ? "one of two" : "clear", r.total, r.realized, r.capped, r.local, r.consistent ? "yes" : "NO");
        for (int k = 0; k < r.nElems && (size_t)n < cap; k++)
            n += snprintf(out + n, cap - (size_t)n, "element %d: serves %u player(s), first player index %u\n", k, r.elemPlayers[k], r.elemFirst[k]);
    }
    if (r.maps == 1) {
        n += snprintf(out + n, cap - (size_t)n, "realized local index: %u\n", r.localReal);
        for (int k = 0; k < r.nIds && (size_t)n < cap; k++) {
            if (r.idPlayer[k] == 0xFFFF) n += snprintf(out + n, cap - (size_t)n, "id %d: not realized\n", k);
            else n += snprintf(out + n, cap - (size_t)n, "id %d: realized as player %u in element %u\n", k, (unsigned)r.idPlayer[k], (unsigned)r.idElem[k]);
        }
    } else if (r.maps == 2 && (size_t)n < cap) n += snprintf(out + n, cap - (size_t)n, "realization maps: not readable\n");
    if (r.realizer == 1 && (size_t)n < cap) n += snprintf(out + n, cap - (size_t)n, "realizer: new %u, unrealize %u, rest %u, wanted %u, total %u, realized %u\n", r.rzNew, r.rzUnreal, r.rzRest, r.rzWanted, r.rzTotal, r.rzRealized);
    else if (r.realizer == 2 && (size_t)n < cap) n += snprintf(out + n, cap - (size_t)n, "realizer: not readable\n");
    if (r.statusOnline >= 0 && (size_t)n < cap) n += snprintf(out + n, cap - (size_t)n, "status S_IS_ONLINE byte: %d\nstatus S_IS_NO_TIME_ELAPSE_MISSION byte: %d\n", r.statusOnline, r.statusNoTime);
    if (r.why[0] && (size_t)n < cap) n += snprintf(out + n, cap - (size_t)n, "stopped: %s\n", r.why);
    return n;
}
