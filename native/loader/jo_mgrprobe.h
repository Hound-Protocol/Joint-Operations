// SPDX-License-Identifier: GPL-3.0-only WITH LicenseRef-JO-Steamworks-MGSV-exception
// Copyright (C) 2026 Hound Protocol and contributors
// S5b, Bronze manager probe (read only). Looks at the game's Player2 manager once, to learn how many players a free-roam
// session really has. Off unless JointOps\jointops.ini has [bronze] manager_probe=1. It writes JointOps\manager-probe.log.
//
// RULES (CLAUDE.md 3 and the JO-INV-13 report): this file only READS. It never writes into the game, never sets a game
// status flag (above all never S_IS_ONLINE), never fakes a session and never calls a game function. The log holds counts,
// flags and exe offsets (RVAs), never heap addresses. The host test fails if a write call appears in this file.
// Offsets come from our own static work on build 1.0.15.4 (JO-INV-13, parts 1 to 7); they are leads until this probe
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
// JO-INV-13 part 7: info object, parts-block controller, block-control mode value and the grid chain (all read only)
static const uint32_t MP_P2_OWNER = 0x2A82C30;          // pointer to the Player2 owner object (the system object at 0x2A82C28, field +8)
static const uint32_t MP_MODE_VALUE = 0x2C1B0F0;        // g_blockControlModeValue (int; 0 = the new per-slot parts-block path)
static const uint32_t MP_QMODULE = 0x2C3A8A0;           // the Quark module slot (the QuarkSystemTable is found from it, see mgrProbe)
static const uint32_t MG_OWNER_IN_MGR = 0x20;           // the owner sits at manager + 0x20 (owner + 0x204 is manager + 0x224)
static const uint32_t OW_INFO = 0x60;                   // owner field: info object pointer
static const uint32_t IN_M170 = 0x170, IN_M17C = 0x17C, IN_M180 = 0x180, IN_M184 = 0x184, IN_M194 = 0x194, IN_M198 = 0x198, IN_QUARK = 0x1E8;
// JO-INV-13 part 8: the grid is the stage block controller (first non-null of three static pointers, plus 0x30); the avatar-borrow byte
static const uint32_t MP_STAGE_MBS = 0x2C37538, MP_STAGE_CYPRUS = 0x2BDBD28, MP_STAGE_FOX = 0x2B70F40;
static const uint32_t MP_BORROW_OBJ = 0x2C1C2A8, BORROW_OFF = 0x388;   // Player2Utility static; byte at +0x388, low two bits == 2 means borrow on (read both ways: as a pointer, and in place)
static const uint32_t RZ_LIST = 0x18;                                 // realizer descriptor: wanted-id list pointer (count at +0x2E)
static const uint32_t CT_BASE = 0x168, CT_EXTRA = 0x16C, CT_STATES = 0x17C;   // controller implementation: slot counts and the per-slot state table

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
    int realizer = 0; uint16_t rzNew = 0, rzUnreal = 0, rzRest = 0, rzWanted = 0, rzTotal = 0;   // realizer: 1 = read, 2 = not readable
    // part 7 additions (read only)
    int modeVal = 0; bool modeRead = false;   // g_blockControlModeValue
    int grid = 0; int gridVariant = 0; int gridStep = 0; uint32_t gridTableRva = 0, gridMethodRva = 0;   // grid chain: 1 = reached the object and its first method, 2 = not reached (gridStep says where)
    int ownerOk = 0;                          // 1 = the system object's owner is manager + 0x20, 2 = it is not, 0 = unread
    int info = 0; uint32_t m170 = 0, m17c = 0, m180 = 0, m184 = 0, m194 = 0, m198 = 0;   // info masks: 1 = read, 2 = not readable
    int sets = 0; uint8_t setExists = 0, setWanted = 0;   // the two bit sets as the prior-art layout describes them (unconfirmed); 1 = read, 2 = not readable
    uint64_t ctrlAddr = 0;                    // E3n: the block controller implementation object, kept only so the watch can find its fields; never printed
    uint64_t mgrAddr = 0, infoAddr = 0;       // E3l: kept only to compare two looks (are they the same objects?); never printed
    int ctrl = 0; uint32_t ctrlBase = 0, ctrlExtra = 0; int nSlots = 0; uint32_t slotState[8] = {};   // parts-block controller slots: 1 = read, 2 = not readable
    // part 8 additions
    int stage = 0; bool stMbs = false, stCyprus = false, stFox = false;   // stage block controller static pointers: which are non-null (1 = read)
    int borrowA = -1, borrowB = -1;           // avatar-borrow byte read as a pointer target / in place; -1 unread
    int mapStep = 0;                          // why the id maps were not read: 1 pointer fields, 2 pointer null or invalid, 3 array read
    int nRzIds = 0; uint16_t rzIds[4] = {};   // the ids the realizer wants (read from its list)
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
    // 1b. the block-control mode value and the grid chain (they do not need the manager). Pure reads: the grid object itself is the
    // RETURN value of a method, so the probe only follows pointers to that method and reads its address; it never calls it.
    { int32_t mv = 0; if (e.rd(e.ctx, e.base + MP_MODE_VALUE, &mv, 4)) { r.modeVal = mv; r.modeRead = true; } }
    {
        uint64_t mod = 0, qst = 0, X = 0, P = 0, tbl = 0, m0 = 0; int step = 0;
        int best = 0;   // the furthest step either variant reached
        for (int variant = 1; variant <= 2 && r.grid != 1; variant++) {
            step = 1; qst = 0;
            if (variant == 1) { if (mpU64(e, e.base + MP_QMODULE, &mod) && mpHeapish(mod)) mpU64(e, mod + 8, &qst); }     // slot holds the module pointer
            else mpU64(e, e.base + MP_QMODULE + 8, &qst);                                                                   // the slot is the module itself
            if (!mpHeapish(qst)) { if (step > best) best = step; continue; }
            step = 2; if (!mpU64(e, qst + 0x98, &X) || !mpHeapish(X)) { if (step > best) best = step; continue; }
            step = 3; if (!mpU64(e, X + 8, &P) || !mpHeapish(P)) { if (step > best) best = step; continue; }
            step = 4; if (!mpU64(e, P, &tbl) || !mpImage(e, tbl, &rva)) { if (step > best) best = step; continue; }
            r.gridTableRva = rva;
            step = 5; if (!mpU64(e, tbl, &m0) || !mpImage(e, m0, &rva)) { if (step > best) best = step; continue; }
            r.gridMethodRva = rva; r.grid = 1; r.gridVariant = variant; step = 6;
        }
        if (r.grid != 1) { r.grid = 2; r.gridStep = best; } else r.gridStep = 6;
    }
    // 1c. the stage block controller (the grid) and the avatar-borrow byte: static pointers and one byte, read only
    {
        uint64_t a = 0, b = 0, c = 0; int ok = 0;
        if (mpU64(e, e.base + MP_STAGE_MBS, &a)) ok++;
        if (mpU64(e, e.base + MP_STAGE_CYPRUS, &b)) ok++;
        if (mpU64(e, e.base + MP_STAGE_FOX, &c)) ok++;
        if (ok == 3) { r.stage = 1; r.stMbs = a != 0; r.stCyprus = b != 0; r.stFox = c != 0; } else r.stage = 2;
        uint64_t ob = 0; uint8_t v = 0;
        if (mpU64(e, e.base + MP_BORROW_OBJ, &ob) && mpHeapish(ob) && mpU8(e, ob + BORROW_OFF, &v)) r.borrowA = v;
        if (mpU8(e, e.base + MP_BORROW_OBJ + BORROW_OFF, &v)) r.borrowB = v;
    }
    // 2. the block controller and the manager
    uint64_t B = 0, C = 0, cb = 0, M = 0;
    if (!mpU64(e, e.base + MP_BLOCKCTRL, &B) || !mpHeapish(B)) { r.blockCtrl = 2; mpFail(r, "block controller pointer is empty"); return; }
    r.blockCtrl = 1;
    if (!mpU64(e, B + 0x10, &C) || !mpHeapish(C)) { r.callback = 2; mpFail(r, "block controller implementation is empty"); return; }
    r.ctrlAddr = C;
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
    r.mgrAddr = M;
    r.consistent = r.total <= 16 && r.realized <= r.total && r.capped <= 4 && r.capped == (r.realized < 4 ? r.realized : 4) && r.local <= 16;
    // 3b. the owner (cross-check), the info object and its masks, and the parts-block controller slots (part 7; read only)
    {
        uint64_t ow = 0, inf = 0;
        if (mpU64(e, e.base + MP_P2_OWNER, &ow) && mpHeapish(ow)) r.ownerOk = (ow == M + MG_OWNER_IN_MGR) ? 1 : 2;
        if (mpU64(e, M + MG_OWNER_IN_MGR + OW_INFO, &inf) && mpHeapish(inf) &&
            mpU32(e, inf + IN_M170, &r.m170) && mpU32(e, inf + IN_M17C, &r.m17c) && mpU32(e, inf + IN_M180, &r.m180) &&
            mpU32(e, inf + IN_M184, &r.m184) && mpU32(e, inf + IN_M194, &r.m194) && mpU32(e, inf + IN_M198, &r.m198)) r.info = 1; else r.info = 2;
        if (r.info == 1) r.infoAddr = inf;
        uint64_t Sx = 0, s0 = 0, s8 = 0;
        if (r.info == 1 && mpU64(e, inf + IN_QUARK, &Sx) && mpHeapish(Sx) && mpU64(e, Sx, &s0) && mpHeapish(s0) && mpU64(e, Sx + 8, &s8) && mpHeapish(s8) &&
            mpU8(e, s0, &r.setExists) && mpU8(e, s8, &r.setWanted)) r.sets = 1; else if (r.info == 1) r.sets = 2;
        if (mpU32(e, C + CT_BASE, &r.ctrlBase) && mpU32(e, C + CT_EXTRA, &r.ctrlExtra) && r.ctrlBase <= 16 && r.ctrlExtra <= 16) {
            uint32_t tot = r.ctrlBase + r.ctrlExtra; int n = tot < 8 ? (int)tot : 8; bool ok = true;
            for (int k = 0; ok && k < n; k++) ok = mpU32(e, C + CT_STATES + 4ull * (uint32_t)k, &r.slotState[k]);
            if (ok) { r.ctrl = 1; r.nSlots = n; } else r.ctrl = 2;
        } else r.ctrl = 2;
    }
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
        bool okm = false;
        if (!mpU64(e, M + MG_ID2PLAYER, &m1) || !mpU64(e, M + MG_ID2ELEM, &m2) || !mpU32(e, M + MG_LOCALREAL, &lr)) r.mapStep = 1;
        else if (!(m1 > 0x10000ull && m1 < 0x0000800000000000ull) || !(m2 > 0x10000ull && m2 < 0x0000800000000000ull)) r.mapStep = 2;
        else { okm = true; for (uint32_t k = 0; okm && k < n; k++) okm = e.rd(e.ctx, m1 + 2ull * k, &r.idPlayer[k], 2) && e.rd(e.ctx, m2 + k, &r.idElem[k], 1); if (!okm) r.mapStep = 3; }
        if (okm) { r.maps = 1; r.nIds = (int)n; r.localReal = lr; r.mapStep = 0; } else r.maps = 2;
        uint64_t rz = 0;
        if (mpU64(e, M + MG_REALIZER, &rz) && mpHeapish(rz) && e.rd(e.ctx, rz + 0x28, &r.rzNew, 2) && e.rd(e.ctx, rz + 0x2A, &r.rzUnreal, 2) && e.rd(e.ctx, rz + 0x2C, &r.rzRest, 2) &&
            e.rd(e.ctx, rz + 0x2E, &r.rzWanted, 2) && e.rd(e.ctx, rz + 0x3A, &r.rzTotal, 2)) {
            r.realizer = 1;
            uint64_t lst = 0;
            if (r.rzWanted >= 1 && r.rzWanted <= 4 && mpU64(e, rz + RZ_LIST, &lst) && lst > 0x10000ull && lst < 0x0000800000000000ull) {
                int k = 0; for (; k < (int)r.rzWanted && e.rd(e.ctx, lst + 2ull * (uint32_t)k, &r.rzIds[k], 2); k++) {}
                r.nRzIds = k;
            }
        } else r.realizer = 2;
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
    if (a.maps != b.maps || a.nIds != b.nIds || a.localReal != b.localReal || a.realizer != b.realizer || a.rzNew != b.rzNew || a.rzUnreal != b.rzUnreal || a.rzRest != b.rzRest || a.rzWanted != b.rzWanted || a.rzTotal != b.rzTotal) return false;
    for (int k = 0; k < 16; k++) if (a.idPlayer[k] != b.idPlayer[k] || a.idElem[k] != b.idElem[k]) return false;
    if (a.nElems != b.nElems || a.statusOnline != b.statusOnline || a.statusNoTime != b.statusNoTime) return false;
    if (a.modeRead != b.modeRead || a.modeVal != b.modeVal || a.grid != b.grid || a.gridVariant != b.gridVariant || a.gridStep != b.gridStep || a.gridTableRva != b.gridTableRva || a.gridMethodRva != b.gridMethodRva) return false;
    if (a.ownerOk != b.ownerOk || a.info != b.info || a.m170 != b.m170 || a.m17c != b.m17c || a.m180 != b.m180 || a.m184 != b.m184 || a.m194 != b.m194 || a.m198 != b.m198) return false;
    if (a.sets != b.sets || a.setExists != b.setExists || a.setWanted != b.setWanted || a.ctrl != b.ctrl || a.ctrlBase != b.ctrlBase || a.ctrlExtra != b.ctrlExtra || a.nSlots != b.nSlots) return false;
    for (int k = 0; k < 8; k++) if (a.slotState[k] != b.slotState[k]) return false;
    if (a.stage != b.stage || a.stMbs != b.stMbs || a.stCyprus != b.stCyprus || a.stFox != b.stFox || a.borrowA != b.borrowA || a.borrowB != b.borrowB || a.mapStep != b.mapStep || a.nRzIds != b.nRzIds) return false;
    for (int k = 0; k < 4; k++) if (a.rzIds[k] != b.rzIds[k]) return false;
    for (int k = 0; k < 4; k++) if (a.elemPlayers[k] != b.elemPlayers[k] || a.elemFirst[k] != b.elemFirst[k]) return false;
    return true;
}

// E3l: are the manager and its info object the same objects as at the last look? 0 first look, 1 both same, 2 info object new, 3 manager new.
static inline int mgrObjectsState(bool havePrev, const MgrResult &prev, const MgrResult &cur) {
    if (!havePrev) return 0;
    if (cur.mgrAddr != prev.mgrAddr) return 3;
    if (cur.infoAddr != prev.infoAddr) return 2;
    return 1;
}
static inline int mgrObjectsLine(int state, char *out, size_t cap) {
    if (state == 0) return snprintf(out, cap, "objects: first look");
    return snprintf(out, cap, "objects: manager same as last look: %s, info object same: %s", state == 3 ? "NO" : "yes", state == 1 ? "yes" : "NO");
}
// the look rate: 5 s normally, 1 s with [bronze] manager_probe_fast=1; both cover 30 minutes
static inline int mgrProbeIntervalMs(bool fast) { return fast ? 1000 : 5000; }
static inline int mgrProbeLooks(bool fast) { return fast ? 1800 : 360; }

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
            "flags 0x%X (online-mode bit 0x100: %s, host bit 4: %s)\ntotal %u, realized %u, elements %u, local index %u\ncounts consistent: %s\n",
            r.flags, (r.flags & 0x100) ? "SET" : "clear", (r.flags & 4) ? "set" : "clear", r.total, r.realized, r.capped, r.local, r.consistent ? "yes" : "NO");
        for (int k = 0; k < r.nElems && (size_t)n < cap; k++)
            n += snprintf(out + n, cap - (size_t)n, "element %d: serves %u player(s), first player index %u\n", k, r.elemPlayers[k], r.elemFirst[k]);
    }
    if (r.maps == 1) {
        n += snprintf(out + n, cap - (size_t)n, "realized local index: %u\n", r.localReal);
        for (int k = 0; k < r.nIds && (size_t)n < cap; k++) {
            if (r.idPlayer[k] == 0xFFFF) n += snprintf(out + n, cap - (size_t)n, "id %d: not realized\n", k);
            else n += snprintf(out + n, cap - (size_t)n, "id %d: realized as player %u in element %u\n", k, (unsigned)r.idPlayer[k], (unsigned)r.idElem[k]);
        }
    } else if (r.maps == 2 && (size_t)n < cap) n += snprintf(out + n, cap - (size_t)n, "realization maps: not readable (step %d: 1 pointer fields, 2 pointer null or invalid, 3 array read)\n", r.mapStep);
    if (r.realizer == 1 && (size_t)n < cap) {
        n += snprintf(out + n, cap - (size_t)n, "realizer: new %u, unrealize %u, rest %u, wanted %u, total %u", r.rzNew, r.rzUnreal, r.rzRest, r.rzWanted, r.rzTotal);
        if (r.nRzIds > 0 && (size_t)n < cap) { n += snprintf(out + n, cap - (size_t)n, ", wanted ids"); for (int k = 0; k < r.nRzIds && (size_t)n < cap; k++) n += snprintf(out + n, cap - (size_t)n, " %u", (unsigned)r.rzIds[k]); }
        if ((size_t)n < cap) n += snprintf(out + n, cap - (size_t)n, "\n");
    }
    else if (r.realizer == 2 && (size_t)n < cap) n += snprintf(out + n, cap - (size_t)n, "realizer: not readable\n");
    if (r.stage == 1 && (size_t)n < cap) n += snprintf(out + n, cap - (size_t)n, "stage block controller (the grid): mbs %s, cyprus %s, main %s (the grid is the first present one)\n", r.stMbs ? "present" : "none", r.stCyprus ? "present" : "none", r.stFox ? "present" : "none");
    if ((r.borrowA >= 0 || r.borrowB >= 0) && (size_t)n < cap) {
        n += snprintf(out + n, cap - (size_t)n, "avatar-borrow byte: as pointer target ");
        if (r.borrowA >= 0) n += snprintf(out + n, cap - (size_t)n, "0x%02X", r.borrowA); else n += snprintf(out + n, cap - (size_t)n, "unread");
        n += snprintf(out + n, cap - (size_t)n, ", in place ");
        if (r.borrowB >= 0) n += snprintf(out + n, cap - (size_t)n, "0x%02X", r.borrowB); else n += snprintf(out + n, cap - (size_t)n, "unread");
        n += snprintf(out + n, cap - (size_t)n, " (low two bits == 2 means borrow on)\n");
    }
    if (r.modeRead && (size_t)n < cap) n += snprintf(out + n, cap - (size_t)n, "block-control mode value: %d (0 = the new per-slot parts-block path)\n", r.modeVal);
    if (r.grid == 1 && (size_t)n < cap) n += snprintf(out + n, cap - (size_t)n, "grid chain: reached (variant %d); class table at exe offset 0x%X, first method at exe offset 0x%X (read only; the method was not called)\n", r.gridVariant, r.gridTableRva, r.gridMethodRva);
    else if (r.grid == 2 && (size_t)n < cap) n += snprintf(out + n, cap - (size_t)n, "grid chain: not reached (stopped at step %d of 5)\n", r.gridStep);
    if (r.ownerOk && (size_t)n < cap) n += snprintf(out + n, cap - (size_t)n, "owner object is the manager's owner (manager + 0x20): %s\n", r.ownerOk == 1 ? "yes" : "NO");
    if (r.info == 1 && (size_t)n < cap) n += snprintf(out + n, cap - (size_t)n, "info masks: +0x170 0x%X, +0x17C 0x%X, parts-changed +0x180 0x%X, +0x184 0x%X, sync-active +0x194 0x%X, second +0x198 0x%X\n", r.m170, r.m17c, r.m180, r.m184, r.m194, r.m198);
    else if (r.info == 2 && (size_t)n < cap) n += snprintf(out + n, cap - (size_t)n, "info masks: not readable\n");
    if (r.sets == 1 && (size_t)n < cap) n += snprintf(out + n, cap - (size_t)n, "info bit sets (prior-art layout, unconfirmed): exists 0x%02X, wanted 0x%02X\n", (unsigned)r.setExists, (unsigned)r.setWanted);
    if (r.ctrl == 1 && (size_t)n < cap) {
        n += snprintf(out + n, cap - (size_t)n, "parts-block controller: base slots %u, extra slots %u, slot states", r.ctrlBase, r.ctrlExtra);
        for (int k = 0; k < r.nSlots && (size_t)n < cap; k++) n += snprintf(out + n, cap - (size_t)n, " %u", r.slotState[k]);
        if ((size_t)n < cap) n += snprintf(out + n, cap - (size_t)n, " (0 empty, 1 requested/created, 3 active)\n");
    } else if (r.ctrl == 2 && (size_t)n < cap) n += snprintf(out + n, cap - (size_t)n, "parts-block controller: not readable\n");
    if (r.statusOnline >= 0 && (size_t)n < cap) n += snprintf(out + n, cap - (size_t)n, "status S_IS_ONLINE byte: %d\nstatus S_IS_NO_TIME_ELAPSE_MISSION byte: %d\n", r.statusOnline, r.statusNoTime);
    if (r.why[0] && (size_t)n < cap) n += snprintf(out + n, cap - (size_t)n, "stopped: %s\n", r.why);
    return n;
}
