// SPDX-License-Identifier: GPL-3.0-only WITH LicenseRef-JO-Steamworks-MGSV-exception
// Copyright (C) 2026 Hound Protocol and contributors
// Route scan helpers that need no Windows (so they have host tests): classify a stored 8-byte value without ever logging
// the value itself, and count aligned matches in a buffer. Written from our own design (HP-POL-003).
#pragma once
#include <stdint.h>
#include <stddef.h>
#include <string.h>

enum RsKind { RS_ZERO = 0, RS_IMAGE = 1, RS_SMALL = 2, RS_OTHER = 3 };

// RS_IMAGE: points inside the exe image (rva is filled); RS_SMALL: fits in 32 bits (an id, a hash or a count: value not logged);
// RS_OTHER: anything else (heap address, float pair, ...). Only the kind and, for the exe image, the offset are ever logged.
static inline RsKind rsClassify(uint64_t v, uint64_t base, uint64_t imageSize, uint32_t *rva) {
    if (v == 0) return RS_ZERO;
    if (v >= base && v < base + imageSize) { if (rva) *rva = (uint32_t)(v - base); return RS_IMAGE; }
    if (v <= 0xffffffffull) return RS_SMALL;
    return RS_OTHER;
}

// Number of aligned 8-byte slots in buf that hold exactly value. buf must start 8-byte aligned in the game's memory.
static inline size_t rsCountEq8(const uint8_t *buf, size_t len, uint64_t value) {
    size_t n = 0;
    for (size_t i = 0; i + 8 <= len; i += 8) { uint64_t q; memcpy(&q, buf + i, 8); if (q == value) n++; }
    return n;
}

// Index (slot number) of the first slot at or after from that holds value, or -1.
static inline long rsFindEq8(const uint8_t *buf, size_t len, size_t from, uint64_t value) {
    for (size_t i = from * 8; i + 8 <= len; i += 8) { uint64_t q; memcpy(&q, buf + i, 8); if (q == value) return (long)(i / 8); }
    return -1;
}

// An exact C string: the byte before is 0 (or the start) and the byte after the name is 0.
static inline bool rsExactName(const uint8_t *buf, size_t len, size_t pos, size_t nl) {
    if (pos + nl >= len) return false;
    if (pos > 0 && buf[pos - 1] != 0) return false;
    return buf[pos + nl] == 0;
}

// Number of 8-byte slots (out of n) that differ between two copies of an object.
static inline int rsDiffSlots(const uint64_t *a, const uint64_t *b, int n) {
    int d = 0; for (int i = 0; i < n; i++) if (a[i] != b[i]) d++;
    return d;
}
// Slots where both values are small (at most maxSmall) and differ: where a player index or similar could sit.
// Fills out with slot numbers (not byte offsets), returns how many were found (may exceed max).
static inline int rsSmallDiffs(const uint64_t *a, const uint64_t *b, int n, uint64_t maxSmall, int *out, int max) {
    int k = 0;
    for (int i = 0; i < n; i++) if (a[i] != b[i] && a[i] <= maxSmall && b[i] <= maxSmall) { if (k < max) out[k] = i; k++; }
    return k;
}
// A slot value that points into a vector that starts at start and has room for room slots: "v+N" is slot N of it.
static inline bool rsInVector(uint64_t v, uint64_t start, uint64_t room, uint64_t *slot) {
    if (v < start || v > start + room * 8 || ((v - start) & 7)) return false;
    *slot = (v - start) / 8; return true;
}
