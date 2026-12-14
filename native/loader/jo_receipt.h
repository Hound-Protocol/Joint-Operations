// SPDX-License-Identifier: GPL-3.0-only WITH LicenseRef-JO-Steamworks-MGSV-exception
// Copyright (C) 2026 Hound Protocol and contributors
// jo_receipt.h: execution receipts (method idea from the DDT docs, own code). Pure: no Windows calls, no Lua, no files.
// Problem: when we hand a Lua fragment to the game we do not know that it ran. The game loads Lua chunks through one function we
// already watch (hook T2). A receipt is a unique token inside the fragment. When the game parses a chunk that contains the token,
// native code knows the fragment reached the parser. No Lua state is kept, nothing is read back from the script.
// This proves "the game parsed it". It does not prove the fragment's effect. Say so in the run record.
#pragma once
#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

namespace jorcpt {

static const size_t kMaxToken = 48;

static inline bool stepChar(char c) { return (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_'; }

// token = "JO_RCPT_" + step + "_" + 8 hex digits of the nonce. The step must be a lower-case step name (see jo_steps.h).
// Returns the length, or 0 when the step is empty, has other characters, or the token would not fit.
static inline size_t buildToken(const char *step, uint32_t nonce, char *out, size_t cap) {
    if (!step || !step[0] || cap == 0) return 0;
    size_t n = strlen(step); if (n > 24 || 8 + n + 1 + 8 + 1 > cap || 8 + n + 1 + 8 > kMaxToken) return 0;
    for (size_t i = 0; i < n; i++) if (!stepChar(step[i])) return 0;
    int w = snprintf(out, cap, "JO_RCPT_%s_%08X", step, (unsigned)nonce);
    return w > 0 ? (size_t)w : 0;
}

// is this exactly a token we could have built
static inline bool isToken(const char *s) {
    if (!s) return false;
    size_t n = strlen(s);
    if (n < 8 + 1 + 1 + 8 || n > kMaxToken || memcmp(s, "JO_RCPT_", 8) != 0) return false;
    for (size_t i = n - 8; i < n; i++) { char c = s[i]; if (!((c >= '0' && c <= '9') || (c >= 'A' && c <= 'F'))) return false; }
    if (s[n - 9] != '_') return false;
    for (size_t i = 8; i < n - 9; i++) if (!stepChar(s[i])) return false;
    return n - 9 > 8;
}

// a Lua statement that only holds the token as a string. Parsing it is harmless; it has no effect when run.
static inline size_t buildFragment(const char *token, char *out, size_t cap) {
    if (!isToken(token)) return 0;
    int w = snprintf(out, cap, "local _jo_rcpt = \"%s\"\n", token);
    return w > 0 && (size_t)w < cap ? (size_t)w : 0;
}

// does a chunk (a buffer of any bytes) contain the token as one whole word: the byte before and after must not continue a name
static inline bool chunkHasToken(const uint8_t *buf, size_t len, const char *token) {
    if (!buf || !token || !isToken(token)) return false;
    size_t n = strlen(token);
    if (len < n) return false;
    for (size_t i = 0; i + n <= len; i++) {
        if (buf[i] != (uint8_t)token[0] || memcmp(buf + i, token, n) != 0) continue;
        bool before = i > 0 && (stepChar((char)(buf[i - 1] | 0x20)) || (buf[i - 1] >= 'A' && buf[i - 1] <= 'Z'));
        bool after = i + n < len && ((buf[i + n] >= '0' && buf[i + n] <= '9') || (buf[i + n] >= 'a' && buf[i + n] <= 'z') || (buf[i + n] >= 'A' && buf[i + n] <= 'Z') || buf[i + n] == '_');
        if (!before && !after) return true;
    }
    return false;
}

// a receipt tracker: up to 8 tokens we expect, each seen or not
struct Tracker { char tok[8][kMaxToken + 1]; bool seen[8]; int n; };
static inline void trackerInit(Tracker &t) { t.n = 0; for (int i = 0; i < 8; i++) { t.tok[i][0] = 0; t.seen[i] = false; } }
static inline int trackerExpect(Tracker &t, const char *token) { if (t.n >= 8 || !isToken(token)) return -1; strcpy(t.tok[t.n], token); t.seen[t.n] = false; return t.n++; }
// feed each chunk the hook sees; returns how many tokens were newly seen
static inline int trackerFeed(Tracker &t, const uint8_t *buf, size_t len) { int k = 0; for (int i = 0; i < t.n; i++) if (!t.seen[i] && chunkHasToken(buf, len, t.tok[i])) { t.seen[i] = true; k++; } return k; }
static inline bool trackerSeen(const Tracker &t, int i) { return i >= 0 && i < t.n && t.seen[i]; }

}  // namespace jorcpt
