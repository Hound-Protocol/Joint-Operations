// jo_hookobs.h: the pure helpers of the pass-through observer (ADR 0034): which names are safe to print, and how often to log.
// No Windows calls, no game access. The observer logs names and numbers only: never a pointer value, never script text.
#pragma once
#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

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
// ---- E3a: free-roam two-players swap (ADR 0034 step b: hook and change the arguments). Pure decision, plan and log line; the Windows side
// reads the game's memory into SwapIn, calls swapDecide, and only on SWAP_GO writes the six values from swapPlan. Off unless [hooks] free_roam_two=1.
static const char SW_SINGLE_PATH[] = "/Assets/tpp/pack/player/game_object/single_player_game_obj.fpk";   // 62 characters
static const char SW_TWO_PATH[]    = "/Assets/tpp/pack/player/game_object/two_players_game_obj.fpk";     // 60 characters
static const uint64_t SW_SINGLE_SIZE = 563200, SW_TWO_SIZE = 1126400, SW_PAIR22 = 0x200000002ull;      // settings word 1 per package; words 3 and 5 as "pair 2 2"
struct SwapRef { bool have; uint64_t hash, w3, w5; };                      // values copied from an earlier two-players call (memory only, never logged)
struct SwapIn  { bool enabled; int done, max; SwapRef ref; char text[64]; size_t textLen; bool nul; uint64_t sizeWord; bool settingsW, holderW, textW; };
struct SwapOut { char text[64]; size_t writeLen; uint64_t holderW1, holderW2, sizeWord, w3, w5; };
enum SwapVerdict { SWAP_GO = 0, SWAP_OFF, SWAP_LIMIT, SWAP_NOREF, SWAP_NOT_SINGLE, SWAP_SIZE, SWAP_NOT_WRITABLE };
// keep a reference only from a call that is exactly what E2d saw for two players: the right text, length 60 with terminator, block size, a hash, words 3 and 5 as pair 2 2
static inline bool swapMakeRef(SwapRef *r, const char *text, size_t textLen, bool nul, uint64_t sizeWord, uint64_t hash, uint64_t w3, uint64_t w5) {
    if (textLen != 60 || !nul || strncmp(text, SW_TWO_PATH, 60) != 0 || sizeWord != SW_TWO_SIZE || hash == 0 || w3 != SW_PAIR22 || w5 != SW_PAIR22) return false;
    r->have = true; r->hash = hash; r->w3 = w3; r->w5 = w5; return true;
}
static inline SwapVerdict swapDecide(const SwapIn &in) {
    if (!in.enabled) return SWAP_OFF;
    if (in.done >= in.max) return SWAP_LIMIT;
    if (!in.ref.have) return SWAP_NOREF;
    if (in.textLen != 62 || !in.nul || memcmp(in.text, SW_SINGLE_PATH, 62) != 0) return SWAP_NOT_SINGLE;
    if (in.sizeWord != SW_SINGLE_SIZE) return SWAP_SIZE;
    if (!in.settingsW || !in.holderW || !in.textW) return SWAP_NOT_WRITABLE;
    return SWAP_GO;
}
// the six values to write: text (60 characters plus terminator, inside the old 62), holder length, holder hash, settings size, settings words 3 and 5
static inline void swapPlan(const SwapRef &ref, SwapOut *o) {
    memset(o, 0, sizeof *o); memcpy(o->text, SW_TWO_PATH, 61); o->writeLen = 61;
    o->holderW1 = 60; o->holderW2 = ref.hash; o->sizeWord = SW_TWO_SIZE; o->w3 = ref.w3; o->w5 = ref.w5;
}
static inline const char *swapWhy(SwapVerdict v) {
    switch (v) {
        case SWAP_OFF: return "the switch is off";
        case SWAP_LIMIT: return "the swap limit for this run is reached";
        case SWAP_NOREF: return "no two-players reference captured yet";
        case SWAP_NOT_SINGLE: return "this call is not the single-player package, exactly";
        case SWAP_SIZE: return "settings word 1 is not the single-player block size";
        case SWAP_NOT_WRITABLE: return "the settings block, holder or text is not writable";
        default: return "";
    }
}
static inline int swapFormatLine(char *out, size_t cap, long n, SwapVerdict v, bool readBackOk) {
    if (v == SWAP_GO) return snprintf(out, cap, "hook: free roam two #%ld: swapped 6 values to the two-players package (read-back %s)", n, readBackOk ? "ok" : "FAILED");
    return snprintf(out, cap, "hook: free roam two #%ld: not done: %s", n, swapWhy(v));
}
// ---- read-only scan of a Lua chunk for pieces of the package names: where does the game choose the player package? Only counts are kept; the content is never logged. ----
struct NeedleScan { int single, two, obj, fpk; uint8_t tail[24]; size_t tailLen; };
static inline void obsScanInit(NeedleScan *s) { memset(s, 0, sizeof *s); }
// feed the chunk in blocks of any size; a name that crosses a block border is counted once (the last 12 bytes are carried over)
static inline void obsScanBlock(NeedleScan *s, const uint8_t *blk, size_t n) {
    static const char *const nd[4] = {"single_player", "two_player", "game_obj", ".fpk"};
    while (blk && n) {
        size_t m = n < 4096 ? n : 4096; uint8_t buf[24 + 4096]; memcpy(buf, s->tail, s->tailLen); memcpy(buf + s->tailLen, blk, m);
        size_t tot = s->tailLen + m;
        for (int k = 0; k < 4; k++) {
            size_t L = strlen(nd[k]);
            for (size_t i = 0; i + L <= tot; i++) if (i + L > s->tailLen && memcmp(buf + i, nd[k], L) == 0) { if (k == 0) s->single++; else if (k == 1) s->two++; else if (k == 2) s->obj++; else s->fpk++; }
        }
        size_t keep = tot < 12 ? tot : 12; memcpy(s->tail, buf + tot - keep, keep); s->tailLen = keep;
        blk += m; n -= m;
    }
}
static inline int obsFormatScan(char *out, size_t cap, long n, const char *name, bool nameKnown, int single, int two, int obj, int fpk) {
    return snprintf(out, cap, "hook: lua chunk #%ld name=%s names packages: single_player %d, two_player %d, game_obj %d, .fpk %d", n, nameKnown ? name : "(none or not readable)", single, two, obj, fpk);
}
// ---- caller chain of the player-instance setup (read only): which game code calls it? Only offsets into the game image are logged; a frame outside it is "x". ----
static const int OBS_MAX_FRAMES = 16;
static inline void obsAppendFrame(char *buf, size_t cap, size_t *used, uint64_t ret, uint64_t imgBase, uint64_t imgSize) {
    char tok[32];
    if (ret >= imgBase && ret - imgBase < imgSize) snprintf(tok, sizeof tok, "+0x%llx", (unsigned long long)(ret - imgBase)); else snprintf(tok, sizeof tok, "x");
    if (*used + 1 >= cap) return;
    int r = snprintf(buf + *used, cap - *used, "%s%s", *used ? " " : "", tok);
    if (r < 0) return;
    size_t add = (size_t)r, room = cap - *used - 1; *used += add > room ? room : add;
}
static inline int obsFormatOffsets(char *out, size_t cap, long n, const char *what, const uint64_t *ret, int count, uint64_t imgBase, uint64_t imgSize) {
    char list[400] = ""; size_t used = 0;
    if (!ret || count < 0) count = 0;
    if (count > OBS_MAX_FRAMES) count = OBS_MAX_FRAMES;
    for (int i = 0; i < count; i++) obsAppendFrame(list, sizeof list, &used, ret[i], imgBase, imgSize);
    return snprintf(out, cap, "hook: player instance setup #%ld %s: %s", n, what, count ? list : "none captured");
}
static inline int obsFormatCallers(char *out, size_t cap, long n, const uint64_t *ret, int count, uint64_t imgBase, uint64_t imgSize) {
    return obsFormatOffsets(out, cap, n, "callers (game image offsets, nearest first)", ret, count, imgBase, imgSize);
}
// where each caller's function starts (same order as the callers; 0 = not found, shown as x)
static inline int obsFormatFuncStarts(char *out, size_t cap, long n, const uint64_t *start, int count, uint64_t imgBase, uint64_t imgSize) {
    return obsFormatOffsets(out, cap, n, "function starts (game image offsets, same order as the callers)", start, count, imgBase, imgSize);
}
// the first bytes (at most 16) of one caller's function: a short fingerprint, so a later hook can be matched exactly
static inline int obsFormatStartBytes(char *out, size_t cap, long n, int frame, const uint8_t *b, size_t len) {
    if (!b || len == 0) return snprintf(out, cap, "hook: player instance setup #%ld first bytes of the function of caller %d: not readable", n, frame);
    if (len > 16) len = 16;
    char hex[64] = ""; size_t used = 0;
    for (size_t i = 0; i < len; i++) { if (used + 4 >= sizeof hex) break; int r = snprintf(hex + used, sizeof hex - used, "%s%02x", i ? " " : "", b[i]); if (r < 0) break; used += (size_t)r; }
    return snprintf(out, cap, "hook: player instance setup #%ld first %d bytes of the function of caller %d: %s", n, (int)len, frame, hex);
}
// ---- the values on the Lua stack of the running C function (Lua 5.1 layout, read only). Numbers and booleans are logged; a string only as its length and a hash. ----
static inline uint32_t obsFnv(const uint8_t *p, size_t n) { uint32_t h = 2166136261u; for (size_t i = 0; p && i < n; i++) { h ^= p[i]; h *= 16777619u; } return h; }
struct LuaArg { int tt; double num; int boolv; long long len; uint32_t hash; };
static inline void obsAppendLuaArg(char *buf, size_t cap, size_t *used, const LuaArg &a) {
    char tok[64];
    switch (a.tt) {
        case 0: snprintf(tok, sizeof tok, "nil"); break;
        case 1: snprintf(tok, sizeof tok, "boolean %s", a.boolv ? "true" : "false"); break;
        case 2: snprintf(tok, sizeof tok, "lightuserdata"); break;
        case 3: snprintf(tok, sizeof tok, "number %.6g", a.num); break;
        case 4: if (a.len < 0) snprintf(tok, sizeof tok, "string unreadable"); else snprintf(tok, sizeof tok, "string length %lld hash %08x", a.len, (unsigned)a.hash); break;
        case 5: snprintf(tok, sizeof tok, "table"); break;
        case 6: snprintf(tok, sizeof tok, "function"); break;
        case 7: snprintf(tok, sizeof tok, "userdata"); break;
        case 8: snprintf(tok, sizeof tok, "thread"); break;
        default: snprintf(tok, sizeof tok, "type %d", a.tt); break;
    }
    if (*used + 1 >= cap) return;
    int r = snprintf(buf + *used, cap - *used, "%s%s", *used ? ", " : "", tok);
    if (r < 0) return;
    size_t add = (size_t)r, room = cap - *used - 1; *used += add > room ? room : add;
}
static inline int obsFormatLuaArgs(char *out, size_t cap, long n, bool ok, int count, const LuaArg *a) {
    if (!ok || !a) return snprintf(out, cap, "hook: player instance setup #%ld Lua stack not read (state unknown or layout not recognised)", n);
    char list[400] = ""; size_t used = 0; int shown = count < 0 ? 0 : count > 8 ? 8 : count;
    for (int i = 0; i < shown; i++) obsAppendLuaArg(list, sizeof list, &used, a[i]);
    return snprintf(out, cap, "hook: player instance setup #%ld values on the Lua stack of the calling function, count %d: %s%s", n, count < 0 ? 0 : count, shown ? list : "none", count > 8 ? ", more not shown" : "");
}
// ---- T3: observer on the script function found in the caller chain (F117). Pure part: which call is the one the setup runs inside. ----
// Each call of that function notes its arguments and its stack address (the stack grows down). A setup that runs inside a call has a deeper stack
// address than that call, so the nearest noted call with a higher address is the one it runs inside. A call that returned is removed; a call that
// never returned (a script error unwinds past it) is removed when a shallower call starts. Nothing here reads game memory.
static const int BIND_SLOTS = 16, BIND_DEPTH = 4;
struct BindEntry { uint64_t addr; long k; bool ok; int count; LuaArg a[8]; };
struct BindSlot { uint32_t tid; int n; BindEntry e[BIND_DEPTH]; };
static inline void obsBindDrop(BindSlot *s, uint64_t addr) { while (s->n > 0 && s->e[s->n - 1].addr <= addr) s->n--; }
static inline void obsBindPush(BindSlot *tab, uint32_t tid, uint64_t addr, long k, bool ok, int count, const LuaArg *a) {
    if (!tab || tid == 0) return;
    BindSlot *s = &tab[tid % BIND_SLOTS];
    if (s->tid != tid) { s->tid = tid; s->n = 0; }
    obsBindDrop(s, addr);
    if (s->n == BIND_DEPTH) { for (int i = 1; i < BIND_DEPTH; i++) s->e[i - 1] = s->e[i]; s->n--; }   // the outermost note makes room
    BindEntry &e = s->e[s->n++]; memset(&e, 0, sizeof e);
    e.addr = addr; e.k = k; e.ok = ok; e.count = count < 0 ? 0 : count;
    if (ok && a) for (int i = 0; i < 8 && i < e.count; i++) e.a[i] = a[i];
}
static inline void obsBindPop(BindSlot *tab, uint32_t tid, uint64_t addr) {
    if (!tab || tid == 0) return;
    BindSlot *s = &tab[tid % BIND_SLOTS];
    if (s->tid == tid) obsBindDrop(s, addr);
}
static inline const BindEntry *obsBindFind(const BindSlot *tab, uint32_t tid, uint64_t sp) {
    if (!tab || tid == 0) return nullptr;
    const BindSlot *s = &tab[tid % BIND_SLOTS];
    if (s->tid != tid) return nullptr;
    for (int i = s->n - 1; i >= 0; i--) if (s->e[i].addr > sp) return &s->e[i];
    return nullptr;
}
static inline bool obsBindShouldLog(long k) { return k >= 1 && (k <= 30 || k % 5000 == 0); }
static inline int obsFormatBindFound(char *out, size_t cap, long n, const BindEntry *e) {
    if (!e) return snprintf(out, cap, "hook: player instance setup #%ld no call of the script function on this thread's stack (T3 off, or the setup was not called from it)", n);
    if (!e->ok) return snprintf(out, cap, "hook: player instance setup #%ld binding call #%ld arguments not read (layout not recognised)", n, e->k);
    char list[400] = ""; size_t used = 0; int shown = e->count > 8 ? 8 : e->count;
    for (int i = 0; i < shown; i++) obsAppendLuaArg(list, sizeof list, &used, e->a[i]);
    return snprintf(out, cap, "hook: player instance setup #%ld binding call #%ld arguments, count %d: %s%s", n, e->k, e->count, shown ? list : "none", e->count > 8 ? ", more not shown" : "");
}
static inline int obsFormatBindSeen(char *out, size_t cap, long k, uint32_t tid, bool ok, int count, const LuaArg *a) {
    if (!ok || !a) return snprintf(out, cap, "hook: binding call #%ld thread %u arguments not read (layout not recognised)", k, (unsigned)tid);
    char list[400] = ""; size_t used = 0; int c = count < 0 ? 0 : count, shown = c > 8 ? 8 : c;
    for (int i = 0; i < shown; i++) obsAppendLuaArg(list, sizeof list, &used, a[i]);
    return snprintf(out, cap, "hook: binding call #%ld thread %u arguments, count %d: %s%s", k, (unsigned)tid, c, shown ? list : "none", c > 8 ? ", more not shown" : "");
}
}   // namespace johook
