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
// one line for a player-instance setup call (the package path is a resource name, not game content)
static inline int obsFormatCreate(char *out, size_t cap, long n, bool pathKnown, const char *path, bool sizeKnown, uint32_t blockSize) {
    char sz[24]; if (sizeKnown) snprintf(sz, sizeof sz, "%u", (unsigned)blockSize); else snprintf(sz, sizeof sz, "unread");
    return snprintf(out, cap, "hook: player instance setup #%ld package=%s block size=%s", n, pathKnown ? path : "(not readable in the layouts tried)", sz);
}
}   // namespace johook
