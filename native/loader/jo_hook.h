// SPDX-License-Identifier: GPL-3.0-only WITH LicenseRef-JO-Steamworks-MGSV-exception
// Copyright (C) 2026 Hound Protocol and contributors
// jo_hook.h: byte-level plan for a pinned inline hook (ADR 0034). Pure functions: no Windows calls, no game access.
// The installer (jo_hook_win.h, added with the first hook) does the memory work. This file only decides WHAT bytes go WHERE,
// so the host tests can check every byte. Our own code, written from the x86-64 instruction format (no code taken from other projects).
//
// A hook is "pinned": it is only planned when the first bytes of the target are EXACTLY the bytes we recorded for this exe
// (build 1.0.15.4, sha256 085c2f82...). Any other build: no match, no hook, one log line.
// The stolen bytes must be whole instructions, 5 to 24 bytes, with no relative jump, call or rip-relative operand inside
// (the analysis report states this for each target). Then they can be copied to the trampoline unchanged.
#pragma once
#include <stdint.h>
#include <string.h>

namespace johook {
static const int MAX_STOLEN = 24;
static const int ISLAND_SIZE = 14;      // FF 25 00 00 00 00 + 8-byte address: an absolute jump that works at any distance
struct Spec { const char *name; uint32_t rva; uint8_t expect[MAX_STOLEN]; int len; };

static inline bool specOk(const Spec &s) { return s.len >= 5 && s.len <= MAX_STOLEN; }
static inline bool matches(const uint8_t *mem, const Spec &s) { return specOk(s) && memcmp(mem, s.expect, (size_t)s.len) == 0; }

static inline int buildAbsJump(uint8_t *out, uint64_t addr) {
    out[0] = 0xFF; out[1] = 0x25; out[2] = out[3] = out[4] = out[5] = 0;
    for (int i = 0; i < 8; i++) out[6 + i] = (uint8_t)(addr >> (8 * i));
    return ISLAND_SIZE;
}
// the island sits near the module (within 2 GB of the target) and jumps to our hook function
static inline int buildIsland(uint8_t *out, uint64_t hookAddr) { return buildAbsJump(out, hookAddr); }
// the trampoline runs the stolen instructions, then continues in the target after them; calling it = calling the original
static inline int buildTrampoline(uint8_t *out, const Spec &s, uint64_t targetAddr) {
    if (!specOk(s)) return 0;
    memcpy(out, s.expect, (size_t)s.len);
    return s.len + buildAbsJump(out + s.len, targetAddr + (uint64_t)s.len);
}
// the patch written over the target: E9 rel32 to the island, the rest of the stolen bytes become NOP
static inline bool buildPatch(uint8_t *out, const Spec &s, uint64_t targetAddr, uint64_t islandAddr) {
    if (!specOk(s)) return false;
    int64_t d = (int64_t)islandAddr - (int64_t)(targetAddr + 5);
    if (d > 0x7FFFFFFFll || d < -0x80000000ll) return false;
    int32_t r = (int32_t)d;
    out[0] = 0xE9; for (int i = 0; i < 4; i++) out[1 + i] = (uint8_t)((uint32_t)r >> (8 * i));
    for (int i = 5; i < s.len; i++) out[i] = 0x90;
    return true;
}
}   // namespace johook
