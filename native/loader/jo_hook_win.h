// jo_hook_win.h: the Windows side of the pass-through observer (ADR 0034, work order second-body-drive-first, step D2).
// It places TWO inline hooks (and a third, T3, only when [hooks] t3=1), each of which only LOGS names and numbers and then calls the original with the same arguments:
//   T1 player-instance setup (RequestToCreateInstance, RVA 0x9B59D0): logs the package resource name and the block size.
//   T2 Lua chunk load (luaext_loadbuffer, RVA 0x1A18520): logs the chunk name, size, and "text" or "compiled" (never the content).
//   T3 script function (RVA 0x33B60, in the caller chain of T1; off unless [hooks] t3=1): logs its arguments (numbers, booleans, string length and hash).
// Off unless [hooks] observe=1 in jointops.ini. It changes no game data and no arguments, except the one experiment behind [hooks] free_roam_two=1 (default 0; hkFreeRoam, E3a). Installed once, in DllMain, before the game
// runs its own code (the loader is a static import, so it attaches before the entry point). Each hook is pinned: if the first bytes of the
// target are not exactly the bytes recorded for build 1.0.15.4, that hook is NOT placed and the log says so.
#pragma once
#include "jo_hook.h"
#include "jo_hookobs.h"
#include "jo_sha256.h"

static uint8_t *g_hkMem = nullptr;     // one page near the module: islands and trampolines
static size_t g_hkUsed = 0;
static volatile LONG g_hkT1Calls = 0, g_hkT2Calls = 0;
static volatile uintptr_t g_hkLua = 0;   // the Lua state of the latest chunk load seen by T2 (memory only; never logged)

static bool hkRead(const void *a, void *out, size_t n) { SIZE_T got = 0; return ReadProcessMemory(GetCurrentProcess(), a, out, n, &got) && got == n; }

// reserve one executable page within 2 GB of the target (the patch is a 5-byte relative jump to an island in this page)
static uint8_t *hkMemNear(uint64_t target) {
    if (g_hkMem) { int64_t d = (int64_t)(uint64_t)(uintptr_t)g_hkMem - (int64_t)target; if (d > -0x70000000ll && d < 0x70000000ll) return g_hkMem; return nullptr; }
    for (uint64_t off = 0x10000; off < 0x70000000ull; off += 0x10000) {
        uint64_t a = (target - off) & ~0xFFFFull;
        void *p = VirtualAlloc((LPVOID)(uintptr_t)a, 4096, MEM_RESERVE | MEM_COMMIT, PAGE_EXECUTE_READWRITE);
        if (!p) { p = VirtualAlloc((LPVOID)(uintptr_t)((target + off) & ~0xFFFFull), 4096, MEM_RESERVE | MEM_COMMIT, PAGE_EXECUTE_READWRITE); }
        if (p) { g_hkMem = (uint8_t *)p; g_hkUsed = 0; return g_hkMem; }
    }
    return nullptr;
}

// Places one pinned hook. On success *orig is the trampoline (call it to run the original). Returns false and says why when it does not.
static bool hkInstall(const johook::Spec &s, uint64_t base, void *hookFn, void **orig) {
    uint64_t target = base + s.rva;
    uint8_t cur[johook::MAX_STOLEN] = {0};
    if (!johook::specOk(s) || !hkRead((const void *)(uintptr_t)target, cur, (size_t)s.len)) { logf("hook %s: the target is not readable: not placed", s.name); return false; }
    if (!johook::matches(cur, s)) {
        char hx[3 * 8 + 1] = ""; for (int i = 0; i < 8 && i < s.len; i++) snprintf(hx + strlen(hx), 4, "%02x ", cur[i]);
        logf("hook %s: the first bytes are not the ones recorded for build 1.0.15.4 (found %s): not placed", s.name, hx); return false;
    }
    uint8_t *mem = hkMemNear(target);
    if (!mem || g_hkUsed + 64 > 4096) { logf("hook %s: no executable memory near the game code: not placed", s.name); return false; }
    uint8_t *island = mem + g_hkUsed; uint8_t *tramp = island + 16;            // island 14 bytes, trampoline up to 24 + 14 bytes
    johook::buildIsland(island, (uint64_t)(uintptr_t)hookFn);
    if (!johook::buildTrampoline(tramp, s, target)) { logf("hook %s: trampoline failed: not placed", s.name); return false; }
    uint8_t patch[johook::MAX_STOLEN];
    if (!johook::buildPatch(patch, s, target, (uint64_t)(uintptr_t)island)) { logf("hook %s: the island is out of range: not placed", s.name); return false; }
    DWORD old = 0;
    if (!VirtualProtect((LPVOID)(uintptr_t)target, (SIZE_T)s.len, PAGE_EXECUTE_READWRITE, &old)) { logf("hook %s: cannot change the page protection (error %lu): not placed", s.name, GetLastError()); return false; }
    memcpy((void *)(uintptr_t)target, patch, (size_t)s.len);
    DWORD tmp = 0; VirtualProtect((LPVOID)(uintptr_t)target, (SIZE_T)s.len, old, &tmp);
    FlushInstructionCache(GetCurrentProcess(), (LPCVOID)(uintptr_t)target, (SIZE_T)s.len);
    g_hkUsed += 16 + 48; *orig = tramp;
    logf("hook %s: placed (%d bytes, observer only)", s.name, s.len);
    return true;
}

// ---- T1: player-instance setup. rcx controller, rdx out status, r8 instance settings. We read two things and call the original. ----
typedef void *(*HkT1)(void *, void *, void *);
static HkT1 g_hkT1Orig = nullptr;
// append to a text buffer without ever passing a size that has run past the end
static void hkAppend(char *buf, size_t cap, size_t *used, const char *fmt, const char *a, const char *b) {
    if (*used >= cap) return;
    int r = snprintf(buf + *used, cap - *used, fmt, a, b);
    if (r < 0) return;
    *used += (size_t)r; if (*used > cap - 1) *used = cap - 1;
}
// read only: the return addresses above this function, nearest first, from Windows' own unwind tables (the same walk the crash report uses).
// Frames inside this DLL are skipped, so the first one is the game code that called the hooked function.
__attribute__((noinline)) static int hkCallers(uint64_t *out, int cap) {
    CONTEXT c; RtlCaptureContext(&c);
    MEMORY_BASIC_INFORMATION mi; void *self = VirtualQuery((const void *)&hkCallers, &mi, sizeof mi) ? mi.AllocationBase : nullptr;
    int n = 0;
    for (int i = 0; i < 40 && c.Rip && n < cap; i++) {
        bool ours = self && VirtualQuery((const void *)c.Rip, &mi, sizeof mi) && mi.AllocationBase == self;
        if (!ours) out[n++] = c.Rip;
        DWORD64 base = 0; PRUNTIME_FUNCTION fn = RtlLookupFunctionEntry(c.Rip, &base, nullptr);
        if (fn) { PVOID hd = nullptr; DWORD64 est = 0; RtlVirtualUnwind(UNW_FLAG_NHANDLER, base, c.Rip, fn, &c, &hd, &est, nullptr); }
        else { DWORD64 ret = 0; SIZE_T got = 0; if (!ReadProcessMemory(GetCurrentProcess(), (LPCVOID)c.Rsp, &ret, sizeof ret, &got) || got != sizeof ret) break; c.Rip = ret; c.Rsp += 8; }
    }
    return n;
}
// can the memory at p be written? (read-only question to the system; nothing is changed)
static bool hkWritable(const void *p) {
    MEMORY_BASIC_INFORMATION mbi; if (!VirtualQuery(p, &mbi, sizeof mbi) || mbi.State != MEM_COMMIT) return false;
    DWORD pr = mbi.Protect & 0xFF; return pr == PAGE_READWRITE || pr == PAGE_WRITECOPY || pr == PAGE_EXECUTE_READWRITE || pr == PAGE_EXECUTE_WRITECOPY;
}
// the game image: base and size, from the module's own headers
static bool hkImage(uint64_t *base, uint64_t *size) {
    uint64_t b = (uint64_t)(uintptr_t)GetModuleHandleW(nullptr); IMAGE_DOS_HEADER dh; IMAGE_NT_HEADERS64 nh;
    if (!b || !hkRead((const void *)(uintptr_t)b, &dh, sizeof dh) || dh.e_magic != IMAGE_DOS_SIGNATURE) return false;
    if (!hkRead((const void *)(uintptr_t)(b + (uint32_t)dh.e_lfanew), &nh, sizeof nh) || nh.Signature != IMAGE_NT_SIGNATURE) return false;
    *base = b; *size = nh.OptionalHeader.SizeOfImage; return true;
}
// read only: where the function that contains this return address starts (from Windows' unwind tables); 0 when not found
static uint64_t hkFuncStart(uint64_t ret) {
    DWORD64 base = 0; PRUNTIME_FUNCTION fn = ret > 1 ? RtlLookupFunctionEntry(ret - 1, &base, nullptr) : nullptr;
    return fn ? base + fn->BeginAddress : 0;
}
// read only: the values on the Lua stack of the running C function, from the Lua 5.1 state (top at +16, base at +24; a value is 16 bytes: payload, int type tag at +8;
// a string object has its length at +16 and its text at +24). False when the layout does not look right. Strings are never logged, only length and hash.
static bool hkLuaArgs(uintptr_t L, johook::LuaArg *a, int cap, int *count) {
    uint64_t top = 0, base = 0; *count = 0;
    if (!L || !hkRead((const void *)(L + 16), &top, 8) || !hkRead((const void *)(L + 24), &base, 8)) return false;
    if (base < 0x10000 || top < base || ((top - base) & 15) || (top - base) > 16 * 256) return false;
    int n = (int)((top - base) / 16); *count = n;
    for (int i = 0; i < n && i < cap; i++) {
        uint8_t v[16]; int tt = 0; memset(&a[i], 0, sizeof a[i]);
        if (!hkRead((const void *)(uintptr_t)(base + 16 * (uint64_t)i), v, 16)) return false;
        memcpy(&tt, v + 8, 4); if (tt < 0 || tt > 8) return false;
        a[i].tt = tt;
        if (tt == 3) memcpy(&a[i].num, v, 8);
        else if (tt == 1) { int bv = 0; memcpy(&bv, v, 4); a[i].boolv = bv != 0; }
        else if (tt == 4) {
            uint64_t sp = 0, len = 0; memcpy(&sp, v, 8); a[i].len = -1;
            if (sp > 0x10000 && hkRead((const void *)(uintptr_t)(sp + 16), &len, 8) && len <= 4096) {
                uint8_t sb[256]; size_t m = len < sizeof sb ? (size_t)len : sizeof sb;
                if (m == 0 || hkRead((const void *)(uintptr_t)(sp + 24), sb, m)) { a[i].len = (long long)len; a[i].hash = johook::obsFnv(sb, m); }
            }
        }
    }
    return true;
}
// ---- T3: the script function in the caller chain (RVA 0x33B60, found by E3d/E3e; a Lua-callable function: rcx is the Lua state). Observer only (F117). ----
// Each call notes its own arguments (numbers and booleans; strings only as length and hash) and its stack address, then calls the original with the
// same state. T1 looks the note up, so the log shows the arguments of the very call the player-instance setup runs inside. Off unless [hooks] t3=1.
typedef int (*HkT3)(void *);
static HkT3 g_hkT3Orig = nullptr;
static volatile LONG g_hkT3Calls = 0, g_hkBindLock = 0;
static johook::BindSlot g_hkBind[johook::BIND_SLOTS];
static void hkBindLock() { while (InterlockedCompareExchange(&g_hkBindLock, 1, 0) != 0) YieldProcessor(); }
static void hkBindUnlock() { InterlockedExchange(&g_hkBindLock, 0); }
static int hkT3(void *L) {
    LONG k = InterlockedIncrement(&g_hkT3Calls);
    uint32_t tid = GetCurrentThreadId(); uint64_t sp = (uint64_t)(uintptr_t)__builtin_frame_address(0);
    johook::LuaArg a[8]; int c = 0; bool ok = hkLuaArgs((uintptr_t)L, a, 8, &c);
    hkBindLock(); johook::obsBindPush(g_hkBind, tid, sp, (long)k, ok, c, a); hkBindUnlock();
    if (johook::obsBindShouldLog((long)k)) { char l[500]; johook::obsFormatBindSeen(l, sizeof l, (long)k, tid, ok, c, a); logf("%s", l); }
    int r = g_hkT3Orig(L);
    hkBindLock(); johook::obsBindPop(g_hkBind, tid, sp); hkBindUnlock();
    return r;
}
// reference values of the first two-players call (kept in memory only; never logged)
static uint64_t g_hkRefW[12] = {0}, g_hkRefStr = 0; static bool g_hkHaveRef = false;
static uint64_t g_hkLastH[2][3] = {{0}}; static bool g_hkHaveH[2] = {false, false};   // last holder words per package (0 single, 1 two); kept in memory only
// is this word a readable pointer outside the game image? (a small number can also be a readable address: callers decide by position)
static bool hkIsPtr(uint64_t v, uint64_t ib, uint64_t isz) { uint64_t probe = 0; return v > 0x10000 && !(v >= ib && v < ib + isz) && hkRead((const void *)(uintptr_t)v, &probe, 8); }
static void hkKind(uint64_t v, uint64_t ib, uint64_t isz, char *out, size_t cap) { johook::obsFormatWord(out, cap, v, ib, isz, hkIsPtr(v, ib, isz)); }
// ---- E3a: free-roam two-players swap. Off unless [hooks] free_roam_two=1. Changes six values in the arguments of ONE call (see jo_hookobs.h). ----
static int g_hkSwOn = 0, g_hkSwMax = 1; static volatile LONG g_hkSwDone = 0; static johook::SwapRef g_hkSwRef = {false, 0, 0, 0};
static bool hkWrite(void *dst, const void *src, size_t n) { SIZE_T got = 0; return WriteProcessMemory(GetCurrentProcess(), dst, src, n, &got) && got == n; }
// runs on every T1 call after the observer (so the observer logs the call as the game sent it). Keeps the first exact two-players call as the reference;
// on the single-player call that follows it changes six values and reads them back. Any doubt: it does nothing and says why.
static void hkFreeRoam(LONG n, void *settings) {
    if (!g_hkSwOn || !settings) return;
    uint64_t w[12] = {0}, hv[3] = {0};
    if (!hkRead(settings, w, sizeof w) || w[0] <= 0x10000 || !hkRead((const void *)(uintptr_t)w[0], hv, sizeof hv) || hv[0] <= 0x10000) return;
    char text[64] = ""; uint8_t tb[64] = {0}; size_t got = 0;
    for (size_t len = sizeof tb; len >= 8 && !got; len /= 2) if (hkRead((const void *)(uintptr_t)hv[0], tb, len)) got = len;
    size_t tl = 0; while (tl < got && tb[tl]) tl++;
    bool nul = tl < got; memcpy(text, tb, tl < 63 ? tl : 63);
    if (!g_hkSwRef.have) { johook::SwapRef r = {false, 0, 0, 0}; if (johook::swapMakeRef(&r, text, tl, nul, w[1], hv[2], w[3], w[5])) g_hkSwRef = r; }
    johook::SwapIn in; memset(&in, 0, sizeof in);
    in.enabled = true; in.done = (int)g_hkSwDone; in.max = g_hkSwMax; in.ref = g_hkSwRef; memcpy(in.text, text, sizeof in.text); in.textLen = tl; in.nul = nul; in.sizeWord = w[1];
    in.settingsW = hkWritable(settings); in.holderW = hkWritable((const void *)(uintptr_t)w[0]); in.textW = hkWritable((const void *)(uintptr_t)hv[0]) && hkWritable((const void *)(uintptr_t)(hv[0] + 60));
    johook::SwapVerdict v = johook::swapDecide(in); char line[300];
    if (v != johook::SWAP_GO) { if (johook::obsShouldLog(n) && v != johook::SWAP_NOT_SINGLE) { johook::swapFormatLine(line, sizeof line, n, v, false); logf("%s", line); } return; }
    InterlockedIncrement(&g_hkSwDone);   // counted before the writes: a failed attempt is not repeated
    johook::SwapOut o; johook::swapPlan(g_hkSwRef, &o); uint8_t *sb = (uint8_t *)settings, *hb = (uint8_t *)(uintptr_t)w[0];
    bool ok = hkWrite(sb + 8, &o.sizeWord, 8) && hkWrite(sb + 24, &o.w3, 8) && hkWrite(sb + 40, &o.w5, 8) && hkWrite(hb + 16, &o.holderW2, 8) && hkWrite(hb + 8, &o.holderW1, 8) && hkWrite((void *)(uintptr_t)hv[0], o.text, o.writeLen);
    uint64_t r1 = 0, r3 = 0, r5 = 0, h1 = 0, h2 = 0; uint8_t rt[64] = {0};
    bool back = ok && hkRead(sb + 8, &r1, 8) && hkRead(sb + 24, &r3, 8) && hkRead(sb + 40, &r5, 8) && hkRead(hb + 8, &h1, 8) && hkRead(hb + 16, &h2, 8) && hkRead((const void *)(uintptr_t)hv[0], rt, o.writeLen)
                && r1 == o.sizeWord && r3 == o.w3 && r5 == o.w5 && h1 == o.holderW1 && h2 == o.holderW2 && memcmp(rt, o.text, o.writeLen) == 0;
    johook::swapFormatLine(line, sizeof line, n, v, back); logf("%s", line);
}
static void *hkT1(void *ctrl, void *out, void *settings) {
    LONG n = InterlockedIncrement(&g_hkT1Calls);
    if (johook::obsShouldLog(n)) {
        uint32_t bs = 0; bool bsOk = settings && hkRead((const uint8_t *)settings + 8, &bs, 4);
        char path[96] = ""; bool pOk = false; uint8_t buf[96]; int layoutUsed = 0;
        // the layout of the shared string is not settled: try the pointer, the pointer behind it, and the bytes in place
        for (int layout = 0; layout < 3 && !pOk && settings; layout++) {
            const void *src = nullptr; uint64_t q = 0;
            if (layout == 0) { if (hkRead(settings, &q, 8) && q > 0x10000) src = (const void *)(uintptr_t)q; }
            else if (layout == 1) { uint64_t q1 = 0; if (hkRead(settings, &q1, 8) && q1 > 0x10000 && hkRead((const void *)(uintptr_t)q1, &q, 8) && q > 0x10000) src = (const void *)(uintptr_t)q; }
            else src = settings;
            if (!src) continue;
            size_t got = 0; for (size_t len = sizeof buf; len >= 16 && !got; len /= 2) if (hkRead(src, buf, len)) got = len;
            if (!got) continue;
            size_t k = johook::obsCleanName(buf, got, path, sizeof path);
            if (johook::obsLooksLikeName(path, k)) { pOk = true; layoutUsed = layout + 1; }
        }
        char line[256]; johook::obsFormatCreate(line, sizeof line, n, pOk, path, bsOk, bs); logf("%s", line);
        // read only: which game code calls this setup? Offsets into the game image only (a frame outside the image is "x")
        { uint64_t cb = 0, cs = 0, fr[johook::OBS_MAX_FRAMES]; int cn = hkImage(&cb, &cs) ? hkCallers(fr, johook::OBS_MAX_FRAMES) : 0;
          char cl[420]; johook::obsFormatCallers(cl, sizeof cl, n, fr, cn, cb, cs); logf("%s", cl); }
        // read only: where those callers' functions start, the first 16 bytes of the nearest five, and the values the calling script passed (Lua stack)
        { uint64_t cb = 0, cs = 0, fr[johook::OBS_MAX_FRAMES], st[johook::OBS_MAX_FRAMES]; int cn = hkImage(&cb, &cs) ? hkCallers(fr, johook::OBS_MAX_FRAMES) : 0;
          for (int i = 0; i < cn; i++) st[i] = hkFuncStart(fr[i]);
          char fl[420]; johook::obsFormatFuncStarts(fl, sizeof fl, n, st, cn, cb, cs); logf("%s", fl);
          for (int i = 0; i < cn && i < 5; i++) {
              uint8_t fb[16]; size_t got = (st[i] && hkRead((const void *)(uintptr_t)st[i], fb, 16)) ? 16 : 0;
              char bl[200]; johook::obsFormatStartBytes(bl, sizeof bl, n, i, fb, got); logf("%s", bl);
          }
          johook::LuaArg la[8]; int lc = 0; bool lok = hkLuaArgs(g_hkLua, la, 8, &lc);
          char ll[500]; johook::obsFormatLuaArgs(ll, sizeof ll, n, lok, lc, la); logf("%s", ll); }
        if (g_hkT3Orig) {   // T3 placed: the arguments of the call of the script function this setup runs inside
            johook::BindEntry be; bool have = false;
            hkBindLock(); const johook::BindEntry *f = johook::obsBindFind(g_hkBind, GetCurrentThreadId(), (uint64_t)(uintptr_t)__builtin_frame_address(0)); if (f) { be = *f; have = true; } hkBindUnlock();
            char bw[500]; johook::obsFormatBindFound(bw, sizeof bw, n, have ? &be : nullptr); logf("%s", bw);
        }
        // read only: the shape of the settings block (kinds of values, never a heap address), what its pointers lead to,
        // whether the values repeat from the first two-players call, and the chain that leads to the package name
        uint64_t w[12] = {0}; uint64_t ib = 0, isz = 0;
        if (settings && hkRead(settings, w, sizeof w) && hkImage(&ib, &isz)) {
            char words[512] = ""; size_t used = 0;
            for (int i = 0; i < 12; i++) {
                char one[40];
                if (i == 1 && w[i] <= 0xFFFFFFFFull) snprintf(one, sizeof one, "size %llu", (unsigned long long)w[i]);   // word 1 is the block size (a number, even when it also happens to be a readable low address)
                else hkKind(w[i], ib, isz, one, sizeof one);
                char idx[12]; snprintf(idx, sizeof idx, "%d", i); char pre[16]; snprintf(pre, sizeof pre, "%s%s=", i ? ", " : "", idx); hkAppend(words, sizeof words, &used, "%s%s", pre, one);
            }
            char sl[640]; johook::obsFormatShape(sl, sizeof sl, n, layoutUsed, words); logf("%s", sl);
            for (int i = 0; i < 12; i++) {
                if (i == 1 || !hkIsPtr(w[i], ib, isz)) continue;
                uint8_t pk[64]; size_t got = 0; for (size_t len = sizeof pk; len >= 8 && !got; len /= 2) if (hkRead((const void *)(uintptr_t)w[i], pk, len)) got = len;
                if (!got) continue;
                char nm[64]; size_t k = johook::obsCleanName(pk, got, nm, sizeof nm); bool wr = hkWritable((const void *)(uintptr_t)w[i]);
                char pl[192];
                if (johook::obsLooksLikeName(nm, k)) johook::obsFormatPeek(pl, sizeof pl, n, i, true, nm, wr);
                else { char inner[160] = ""; size_t u = 0; uint64_t pw[3] = {0};
                       if (got >= 24) { memcpy(pw, pk, 24); for (int j = 0; j < 3; j++) { char o2[40]; hkKind(pw[j], ib, isz, o2, sizeof o2); hkAppend(inner, sizeof inner, &u, "%s%s", j ? ", " : "", o2); } }
                       johook::obsFormatPeek(pl, sizeof pl, n, i, false, inner, wr); }
                logf("%s", pl);
            }
            // the name chain (layout 2: settings word 0 -> holder object -> first word is the string pointer)
            uint64_t strPtr = 0;
            if (layoutUsed == 2 && hkIsPtr(w[0], ib, isz) && hkRead((const void *)(uintptr_t)w[0], &strPtr, 8) && strPtr > 0x10000) {
                bool inExe = strPtr >= ib && strPtr < ib + isz; char before[96] = "unread"; uint64_t hd[2] = {0};
                if (hkRead((const void *)(uintptr_t)(strPtr - 16), hd, 16)) { char a1[40], a2[40]; hkKind(hd[0], ib, isz, a1, sizeof a1); hkKind(hd[1], ib, isz, a2, sizeof a2); snprintf(before, sizeof before, "%s, %s", a1, a2); }
                char cl[320]; johook::obsFormatChain(cl, sizeof cl, n, hkWritable(settings), hkWritable((const void *)(uintptr_t)w[0]), inExe, hkWritable((const void *)(uintptr_t)strPtr), before); logf("%s", cl);
            }
            // identity against the first two-players call: which words and the name string hold the same values (values are never logged)
            bool isTwo = strstr(path, "two_players") != nullptr; int state = 0; unsigned sameMask = 0, diffMask = 0; int nameSame = -1;
            if (isTwo && !g_hkHaveRef) { memcpy(g_hkRefW, w, sizeof w); g_hkRefStr = strPtr; g_hkHaveRef = true; state = 1; }
            else if (g_hkHaveRef) { state = 2; for (int i = 0; i < 12; i++) { if (w[i] == g_hkRefW[i]) sameMask |= 1u << i; else diffMask |= 1u << i; } if (strPtr && g_hkRefStr) nameSame = strPtr == g_hkRefStr; }
            char il[320]; johook::obsFormatIdentity(il, sizeof il, n, state, sameMask, diffMask, nameSame); logf("%s", il);
            // holder words 1 and 2 (hash test): do they repeat for the same package and differ between packages?
            uint64_t hv[3] = {0};
            if (layoutUsed == 2 && hkIsPtr(w[0], ib, isz) && hkRead((const void *)(uintptr_t)w[0], hv, sizeof hv) && strPtr > 0x10000) {
                uint8_t tb[128]; size_t tgot = 0; for (size_t len = sizeof tb; len >= 8 && !tgot; len /= 2) if (hkRead((const void *)(uintptr_t)strPtr, tb, len)) tgot = len;
                size_t tl = 0; while (tl < tgot && tb[tl]) tl++;
                int me = isTwo ? 1 : 0, ot = 1 - me; int s1 = -1, s2 = -1, o1 = -1, o2 = -1;
                if (g_hkHaveH[me]) { s1 = hv[1] == g_hkLastH[me][1]; s2 = hv[2] == g_hkLastH[me][2]; }
                if (g_hkHaveH[ot]) { o1 = hv[1] == g_hkLastH[ot][1]; o2 = hv[2] == g_hkLastH[ot][2]; }
                char k1[40], k2[40]; hkKind(hv[1], ib, isz, k1, sizeof k1); hkKind(hv[2], ib, isz, k2, sizeof k2);
                char hl[400]; johook::obsFormatHolder(hl, sizeof hl, n, (int)tl, tl < tgot, k1, k2, s1, s2, o1, o2); logf("%s", hl);
                memcpy(g_hkLastH[me], hv, sizeof hv); g_hkHaveH[me] = true;
            }
        }
    }
    hkFreeRoam(n, settings);
    return g_hkT1Orig(ctrl, out, settings);
}

static bool g_hkHash = true;   // [hooks] hash=0 skips reading the chunk bytes (name and size only)
// ---- T2: Lua chunk load. rcx Lua state, rdx buffer, r8 size, r9 seed, fifth (stack) chunk name. Name, size, kind and SHA-256 are logged. ----
// Pass-through by a thunk: the island jumps to hkT2Thunk, which saves the argument registers, calls our observer with the registers and the
// ENTRY stack pointer, restores everything, and then JUMPS to the trampoline. The original therefore sees exactly the registers and stack it
// would have seen without us, whatever its true argument count is (the signature is only "medium" confidence). The observer never changes anything.
static int g_hkQuiet = 0;      // [hooks] quiet=1: the observer only counts (a pure pass-through)
extern "C" void *g_hkT2OrigPtr;
void *g_hkT2OrigPtr = nullptr;
extern "C" void hkT2Obs(void *L, const uint8_t *buf, size_t size, int seed, uint64_t entryRsp);
extern "C" void hkT2Thunk(void);
asm(".text\n.globl hkT2Thunk\nhkT2Thunk:\n"
    ".intel_syntax noprefix\n"
    "push rcx\npush rdx\npush r8\npush r9\npush r10\npush r11\n"
    "sub rsp, 0x28\n"
    "lea rax, [rsp + 0x28 + 48]\n"          // the stack pointer at entry (return address on top)
    "mov [rsp + 0x20], rax\n"               // fifth argument of hkT2Obs
    "call hkT2Obs\n"
    "add rsp, 0x28\n"
    "pop r11\npop r10\npop r9\npop r8\npop rdx\npop rcx\n"
    "jmp qword ptr [rip + g_hkT2OrigPtr]\n"
    ".att_syntax\n");
extern "C" void hkT2Obs(void *L, const uint8_t *buf, size_t size, int seed, uint64_t entryRsp) {
    g_hkLua = (uintptr_t)L;
    (void)L; (void)seed;
    LONG n = InterlockedIncrement(&g_hkT2Calls);
    if (g_hkQuiet == 1) return;
    if (!johook::obsShouldLog(n)) return;
    const char *name = nullptr; { uint64_t q = 0; if (hkRead((const void *)(uintptr_t)(entryRsp + 0x28), &q, 8)) name = (const char *)(uintptr_t)q; }
    char nm[96] = ""; bool nOk = false; uint8_t nb[96];
    if (name) { size_t got = 0; for (size_t len = sizeof nb; len >= 16 && !got; len /= 2) if (hkRead(name, nb, len)) got = len;
                if (got) { size_t k = johook::obsCleanName(nb, got, nm, sizeof nm); nOk = k > 0; } }
    int fb = -1; uint8_t b0 = 0; if (buf && hkRead(buf, &b0, 1)) fb = b0;
    // the chunk's identity (name, size, SHA-256) is read in 4 KB blocks through the safe reader; content is never logged
    johook::NeedleScan scan; johook::obsScanInit(&scan);
    char hx[65] = ""; bool hOk = g_hkHash && buf && size > 0 && size <= (8u << 20);
    if (hOk) {
        josha::Ctx hc; josha::init(hc); uint8_t blk[4096]; johook::obsScanInit(&scan);
        for (size_t off = 0; off < size && hOk; off += sizeof blk) { size_t m = size - off < sizeof blk ? size - off : sizeof blk; if (hkRead(buf + off, blk, m)) { josha::update(hc, blk, m); johook::obsScanBlock(&scan, blk, m); } else hOk = false; }
        if (hOk) { uint8_t d[32]; josha::final(hc, d); josha::toHex(d, hx); }
    }
    char line[320]; johook::obsFormatChunkId(line, sizeof line, n, nm, nOk, size, fb, hOk ? hx : ""); logf("%s", line);
    if (hOk && (scan.single || scan.two || scan.obj || scan.fpk)) { char sl[300]; johook::obsFormatScan(sl, sizeof sl, n, nm, nOk, scan.single, scan.two, scan.obj, scan.fpk); logf("%s", sl); }   // read only: counts of package names inside the chunk
}

// Called once from DllMain after the log is open. Does nothing unless [hooks] observe=1. [hooks] t1=0 / t2=0 leave one hook out.
static void hooksStart(const wchar_t *ini) {
    if (!GetPrivateProfileIntW(L"hooks", L"observe", 0, ini)) { logf("hooks: off ([hooks] observe=0): no code of the game was changed"); return; }
    logf("hooks: observer on ([hooks] observe=1): pinned hooks (T1, T2, and T3 only when [hooks] t3=1) that only log names and numbers; the game's data and arguments are not changed unless [hooks] free_roam_two=1");
    uint64_t base = (uint64_t)(uintptr_t)GetModuleHandleW(nullptr);
    if (base != 0x140000000ull) { logf("hooks: the game is not at its usual address: no hook placed"); return; }
    static const johook::Spec T1 = {"T1 player-instance setup", 0x9B59D0, {0x40, 0x53, 0x48, 0x83, 0xEC, 0x20}, 6};
    static const johook::Spec T2 = {"T2 lua chunk load", 0x1A18520, {0x48, 0x89, 0x5C, 0x24, 0x08}, 5};
    static const johook::Spec T3 = {"T3 script function", 0x33B60, {0x40, 0x55, 0x56, 0x57, 0x41, 0x54}, 6};
    void *o1 = nullptr, *o2 = nullptr, *o3 = nullptr;
    // One switch per hook, so a test can place only one of them: [hooks] t1=0 or t2=0 (both default to 1 when observe=1).
    g_hkHash = GetPrivateProfileIntW(L"hooks", L"hash", 1, ini) != 0;
    if (!g_hkHash) logf("hook T2 lua chunk load: hash off ([hooks] hash=0): chunk bytes are not read");
    g_hkQuiet = (int)GetPrivateProfileIntW(L"hooks", L"quiet", 0, ini);
    if (g_hkQuiet) logf("hook T2 lua chunk load: quiet=%d ([hooks] quiet=1): the observer only counts", g_hkQuiet);
    g_hkSwOn = GetPrivateProfileIntW(L"hooks", L"free_roam_two", 0, ini) != 0;
    g_hkSwMax = (int)GetPrivateProfileIntW(L"hooks", L"free_roam_two_max", 1, ini); if (g_hkSwMax < 0) g_hkSwMax = 0; if (g_hkSwMax > 10) g_hkSwMax = 10;
    if (g_hkSwOn) logf("hooks: free_roam_two=1 ([hooks] free_roam_two): ONE experiment, up to %d swap(s) per run: the single-player package request that follows a two-players one is changed to the two-players package (6 values, exact checks, read back); anything else is left alone", g_hkSwMax);
    bool want1 = GetPrivateProfileIntW(L"hooks", L"t1", 1, ini) != 0, want2 = GetPrivateProfileIntW(L"hooks", L"t2", 1, ini) != 0;
    if (!want1) logf("hook T1 player-instance setup: off ([hooks] t1=0): not placed");
    if (g_hkSwOn && !want1) { g_hkSwOn = 0; logf("hooks: free_roam_two needs t1=1: switched off"); }
    if (!want2) logf("hook T2 lua chunk load: off ([hooks] t2=0): not placed");
    if (want1 && hkInstall(T1, base, (void *)hkT1, &o1)) g_hkT1Orig = (HkT1)o1;
    if (want2 && hkInstall(T2, base, (void *)hkT2Thunk, &o2)) g_hkT2OrigPtr = o2;
    bool want3 = GetPrivateProfileIntW(L"hooks", L"t3", 0, ini) != 0;
    if (!want3) logf("hook T3 script function: off ([hooks] t3=0, the default): not placed");
    else if (hkInstall(T3, base, (void *)hkT3, &o3)) g_hkT3Orig = (HkT3)o3;
}
