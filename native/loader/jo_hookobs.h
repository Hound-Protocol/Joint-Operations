// jo_hookobs.h: the pure helpers of the pass-through observer (ADR 0034): which names are safe to print, and how often to log.
// No Windows calls, no game access. The observer logs names and numbers only: never a pointer value, never script text.
#pragma once
#include <stdint.h>
#include <stddef.h>
#include <stdio.h>

namespace johook {
// leading printable ASCII (0x20 to 0x7E) up to a NUL or the end; returns its length (0 when the first byte is not printable)
static inline size_t obsCleanName(const uint8_t *p, size_t n, char *out, size_t cap) {
    if (cap == 0) return 0;
    size_t k = 0;
    while (k < n && k + 1 < cap && p[k] >= 0x20 && p[k] <= 0x7E) { out[k] = (char)p[k]; k++; }
    out[k] = 0;
    return k;
}
// a plausible resource or chunk name: long enough, and holding a slash or a dot
static inline bool obsLooksLikeName(const char *s, size_t len) {
    if (len < 4) return false;
    for (size_t i = 0; i < len; i++) if (s[i] == '/' || s[i] == '.') return true;
    return false;
}
// a Lua chunk that starts with 0x1B or 0x1C is compiled; anything else is text. Only the kind is logged, never the content.
static inline const char *obsChunkKind(uint8_t first) { return first == 0x1B || first == 0x1C ? "compiled" : "text"; }
// log the first 200 calls, then every 1000th (n counts from 1)
static inline bool obsShouldLog(long n) { return n >= 1 && (n <= 200 || n % 1000 == 0); }
// one line for a Lua chunk load
static inline int obsFormatChunk(char *out, size_t cap, long n, const char *name, bool nameKnown, size_t size, int firstByte) {
    return snprintf(out, cap, "hook: lua chunk #%ld name=%s size=%zu kind=%s", n, nameKnown ? name : "(none or not readable)", size,
                    firstByte < 0 ? "unread" : obsChunkKind((uint8_t)firstByte));
}
// the same line with the chunk's identity: its SHA-256 as 64 lower-case hex digits, or "unread" when it could not be hashed
static inline int obsFormatChunkId(char *out, size_t cap, long n, const char *name, bool nameKnown, size_t size, int firstByte, const char *hashHex) {
    return snprintf(out, cap, "hook: lua chunk #%ld name=%s size=%zu kind=%s sha256=%s", n, nameKnown ? name : "(none or not readable)", size,
                    firstByte < 0 ? "unread" : obsChunkKind((uint8_t)firstByte), hashHex && hashHex[0] ? hashHex : "unread");
}
// "is this the chunk we mean": the name, the size and the hash must all match (hash compared case-insensitively). Nothing else counts.
static inline bool obsChunkMatches(const char *name, size_t size, const char *hashHex, const char *wantName, size_t wantSize, const char *wantHash) {
    if (!name || !hashHex || !wantName || !wantHash || size != wantSize) return false;
    size_t i = 0; for (; name[i] && wantName[i]; i++) if (name[i] != wantName[i]) return false;
    if (name[i] || wantName[i]) return false;
    size_t k = 0;
    for (; hashHex[k] && wantHash[k]; k++) {
        char a = hashHex[k], b = wantHash[k]; if (a >= 'A' && a <= 'F') a = (char)(a + 32); if (b >= 'A' && b <= 'F') b = (char)(b + 32);
        if (a != b) return false;
    }
    return k == 64 && !hashHex[k] && !wantHash[k];
}
// one line for a player-instance setup call (the package path is a resource name, not game content)
static inline int obsFormatCreate(char *out, size_t cap, long n, bool pathKnown, const char *path, bool sizeKnown, uint32_t blockSize) {
    char sz[24]; if (sizeKnown) snprintf(sz, sizeof sz, "%u", (unsigned)blockSize); else snprintf(sz, sizeof sz, "unread");
    return snprintf(out, cap, "hook: player instance setup #%ld package=%s block size=%s", n, pathKnown ? path : "(not readable in the layouts tried)", sz);
}

// ---- shape of the T1 settings block (read only): what kind of value each 8-byte word holds. Never a heap address. ----
// zero | num N (below 2^32 and not a pointer) | exe+0xRVA (inside the game image) | ptr (readable memory elsewhere) | pair A B (two small numbers) | other
static inline int obsFormatWord(char *out, size_t cap, uint64_t w, uint64_t imgBase, uint64_t imgSize, bool readable) {
    if (w == 0) return snprintf(out, cap, "zero");
    if (w >= imgBase && w < imgBase + imgSize) return snprintf(out, cap, "exe+0x%llX", (unsigned long long)(w - imgBase));
    if (readable) return snprintf(out, cap, "ptr");
    if (w <= 0xFFFFFFFFull) return snprintf(out, cap, "num %llu", (unsigned long long)w);
    uint64_t lo = w & 0xFFFFFFFFull, hi = w >> 32;
    if (hi < 0x100000ull && lo < 0x100000ull) return snprintf(out, cap, "pair %llu %llu", (unsigned long long)lo, (unsigned long long)hi);
    return snprintf(out, cap, "other");
}
// one line: the layout that gave the package name (0 none, 1 pointer, 2 pointer behind pointer, 3 bytes in place) and the words
static inline int obsFormatShape(char *out, size_t cap, long n, int layout, const char *words) {
    return snprintf(out, cap, "hook: player instance setup #%ld settings shape: name layout=%d; words: %s", n, layout, words);
}
// one line for a pointer word's target: a short name, or the first words; and whether that memory can be written
static inline int obsFormatPeek(char *out, size_t cap, long n, int wordIdx, bool isText, const char *textOrWords, bool writable) {
    return snprintf(out, cap, "hook: player instance setup #%ld word %d points to %s \"%s\" (%s)", n, wordIdx, isText ? "text" : "words", textOrWords, writable ? "writable" : "read-only");
}
// append " N" (or "N" first) to a list, never past the buffer (the used length is clamped, so it cannot overflow)
static inline void obsAppendIdx(char *buf, size_t cap, size_t *used, int idx) {
    if (*used + 1 >= cap) return;
    int r = snprintf(buf + *used, cap - *used, "%s%d", *used ? " " : "", idx);
    if (r < 0) return;
    size_t add = (size_t)r; size_t room = cap - *used - 1;
    *used += add > room ? room : add;
}
// which settings words (and the name string) are the same values as in the first two-players call. State 0: no two-players call seen yet;
// 1: this call is the first two-players call (kept as the reference); 2: compared. Only word numbers and yes/no are logged, never a value.
static inline int obsFormatIdentity(char *out, size_t cap, long n, int state, unsigned sameMask, unsigned diffMask, int nameSame) {
    if (state == 0) return snprintf(out, cap, "hook: player instance setup #%ld identity: no two-players call seen yet", n);
    if (state == 1) return snprintf(out, cap, "hook: player instance setup #%ld identity: this is the first two-players call (kept as the reference)", n);
    char a[80] = "", b[80] = ""; size_t ua = 0, ub = 0;
    for (int i = 0; i < 12; i++) {
        if (sameMask & (1u << i)) obsAppendIdx(a, sizeof a, &ua, i);
        if (diffMask & (1u << i)) obsAppendIdx(b, sizeof b, &ub, i);
    }
    return snprintf(out, cap, "hook: player instance setup #%ld identity against the first two-players call: same words [%s], different words [%s], name string %s",
                    n, a, b, nameSame < 0 ? "unknown" : nameSame ? "same" : "different");
}
// the chain that leads to the package name (settings word 0 -> holder object -> string): can each part be written, is the string in the game image
static inline int obsFormatChain(char *out, size_t cap, long n, bool settingsW, bool holderW, bool strInExe, bool strW, const char *before) {
    return snprintf(out, cap, "hook: player instance setup #%ld name chain: settings block writable=%s, holder writable=%s, string in game image=%s, string writable=%s, 16 bytes before the text: %s",
                    n, settingsW ? "yes" : "no", holderW ? "yes" : "no", strInExe ? "yes" : "no", strW ? "yes" : "no", before);
}
// holder object behind settings word 0: {string pointer, word 1, word 2}. Logs the real text length (and whether a terminator follows) and whether
// holder words 1 and 2 repeat: against the last call with the SAME package and against the last call with the OTHER package.
// state per word: -1 no earlier call, 0 differs, 1 same. Values are never logged, only kinds and yes/no.
static inline const char *obsSameWord(int st) { return st < 0 ? "no earlier call" : st ? "same" : "different"; }
static inline int obsFormatHolder(char *out, size_t cap, long n, int textLen, bool nulFound, const char *k1, const char *k2,
                                  int same1, int same2, int other1, int other2) {
    return snprintf(out, cap, "hook: player instance setup #%ld holder: text length %d (terminator %s), holder words 1 2 are %s, %s; same package as last call: word 1 %s, word 2 %s; other package: word 1 %s, word 2 %s",
                    n, textLen, nulFound ? "found" : "not found", k1, k2, obsSameWord(same1), obsSameWord(same2), obsSameWord(other1), obsSameWord(other2));
}
}   // namespace johook
