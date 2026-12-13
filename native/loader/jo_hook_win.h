// jo_hook_win.h: the Windows side of the pass-through observer (ADR 0034, work order second-body-drive-first, step D2).
// It places TWO inline hooks, each of which only LOGS names and numbers and then calls the original with the same arguments:
//   T1 player-instance setup (RequestToCreateInstance, RVA 0x9B59D0): logs the package resource name and the block size.
//   T2 Lua chunk load (luaext_loadbuffer, RVA 0x1A18520): logs the chunk name, size, and "text" or "compiled" (never the content).
// Off unless [hooks] observe=1 in jointops.ini. It changes no game data and no arguments. Installed once, in DllMain, before the game
// runs its own code (the loader is a static import, so it attaches before the entry point). Each hook is pinned: if the first bytes of the
// target are not exactly the bytes recorded for build 1.0.15.4, that hook is NOT placed and the log says so.
#pragma once
#include "jo_hook.h"
#include "jo_hookobs.h"
#include "jo_sha256.h"

static uint8_t *g_hkMem = nullptr;     // one page near the module: islands and trampolines
static size_t g_hkUsed = 0;
static volatile LONG g_hkT1Calls = 0, g_hkT2Calls = 0;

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
static void *hkT1(void *ctrl, void *out, void *settings) {
    LONG n = InterlockedIncrement(&g_hkT1Calls);
    if (johook::obsShouldLog(n)) {
        uint32_t bs = 0; bool bsOk = settings && hkRead((const uint8_t *)settings + 8, &bs, 4);
        char path[96] = ""; bool pOk = false; uint8_t buf[96];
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
            if (johook::obsLooksLikeName(path, k)) pOk = true;
        }
        char line[256]; johook::obsFormatCreate(line, sizeof line, n, pOk, path, bsOk, bs); logf("%s", line);
    }
    return g_hkT1Orig(ctrl, out, settings);
}

// ---- T2: Lua chunk load. rcx Lua state, rdx buffer, r8 size, r9 seed, fifth (stack) chunk name. Name, size, kind and SHA-256 are logged. ----
typedef int (*HkT2)(void *, const uint8_t *, size_t, int, const char *);
static HkT2 g_hkT2Orig = nullptr;
static int g_hkQuiet = 0;      // [hooks] quiet: 1 = count and forward only; 2 = copy name and size into a ring, a loader thread writes the log (no log call on the game thread)
// (old comment)  // [hooks] quiet=1: T2 only counts and forwards, no read, no log, small stack
static bool g_hkHash = true;   // [hooks] hash=0 skips reading the chunk bytes (name and size only)
struct HkSlot { volatile LONG ready; LONG n; size_t size; uint8_t nb[96]; size_t got; const char *ptr; };
static HkSlot g_hkRing[256]; static volatile LONG g_hkDropped = 0;
static DWORD WINAPI hkDrain(LPVOID) {
    LONG next = 1;
    for (;;) {
        Sleep(50);
        for (;;) {
            HkSlot &s = g_hkRing[next & 255];
            if (!s.ready || s.n != next) break;
            char nm[96] = ""; bool nOk = false;
            if (g_hkQuiet == 3 && s.ptr) { for (size_t len = sizeof s.nb; len >= 16 && !s.got; len /= 2) if (hkRead(s.ptr, s.nb, len)) s.got = len; }   // quiet=3: the name is read here, on the loader thread, so it may be stale
            if (s.got) { size_t k = johook::obsCleanName(s.nb, s.got, nm, sizeof nm); nOk = k > 0; }
            char line[320]; johook::obsFormatChunk(line, sizeof line, s.n, nm, nOk, s.size, -1); logf("%s (ring)", line);
            s.ready = 0; next++;
        }
    }
    return 0;
}
static int hkT2(void *L, const uint8_t *buf, size_t size, int seed, const char *name) {
    LONG n = InterlockedIncrement(&g_hkT2Calls);
    if (g_hkQuiet == 1 || g_hkQuiet == 4) return g_hkT2Orig(L, buf, size, seed, name);   // 4 = like 1, but the loader thread runs
    if (g_hkQuiet == 2 || g_hkQuiet == 3 || g_hkQuiet == 5) {   // 5 = the ring is written, no loader thread
        if (n <= 200) {
            HkSlot &s = g_hkRing[n & 255];
            if (!s.ready) { s.got = 0; s.ptr = name; if (g_hkQuiet == 2 && name) for (size_t len = sizeof s.nb; len >= 16 && !s.got; len /= 2) if (hkRead(name, s.nb, len)) s.got = len;
                            s.n = n; s.size = size; MemoryBarrier(); s.ready = 1; }
            else InterlockedIncrement(&g_hkDropped);
        }
        return g_hkT2Orig(L, buf, size, seed, name);
    }
    if (johook::obsShouldLog(n)) {
        char nm[96] = ""; bool nOk = false; uint8_t nb[96];
        if (name) { size_t got = 0; for (size_t len = sizeof nb; len >= 16 && !got; len /= 2) if (hkRead(name, nb, len)) got = len;
                    if (got) { size_t k = johook::obsCleanName(nb, got, nm, sizeof nm); nOk = k > 0; } }
        int fb = -1; uint8_t b0 = 0; if (buf && hkRead(buf, &b0, 1)) fb = b0;
        // the chunk's identity (name, size, SHA-256) is read in 4 KB blocks through the safe reader; content is never logged
        char hx[65] = ""; bool hOk = g_hkHash && buf && size > 0 && size <= (8u << 20);
        if (hOk) {
            josha::Ctx hc; josha::init(hc); uint8_t blk[4096];
            for (size_t off = 0; off < size && hOk; off += sizeof blk) { size_t m = size - off < sizeof blk ? size - off : sizeof blk; if (hkRead(buf + off, blk, m)) josha::update(hc, blk, m); else hOk = false; }
            if (hOk) { uint8_t d[32]; josha::final(hc, d); josha::toHex(d, hx); }
        }
        char line[320]; johook::obsFormatChunkId(line, sizeof line, n, nm, nOk, size, fb, hOk ? hx : ""); logf("%s", line);
    }
    return g_hkT2Orig(L, buf, size, seed, name);
}

// Called once from DllMain after the log is open. Does nothing unless [hooks] observe=1. [hooks] t1=0 / t2=0 leave one hook out.
static void hooksStart(const wchar_t *ini) {
    if (!GetPrivateProfileIntW(L"hooks", L"observe", 0, ini)) { logf("hooks: off ([hooks] observe=0): no code of the game was changed"); return; }
    logf("hooks: observer on ([hooks] observe=1): two pinned hooks that only log names and numbers; the game's data and arguments are not changed");
    uint64_t base = (uint64_t)(uintptr_t)GetModuleHandleW(nullptr);
    if (base != 0x140000000ull) { logf("hooks: the game is not at its usual address: no hook placed"); return; }
    static const johook::Spec T1 = {"T1 player-instance setup", 0x9B59D0, {0x40, 0x53, 0x48, 0x83, 0xEC, 0x20}, 6};
    static const johook::Spec T2 = {"T2 lua chunk load", 0x1A18520, {0x48, 0x89, 0x5C, 0x24, 0x08}, 5};
    void *o1 = nullptr, *o2 = nullptr;
    // One switch per hook, so a test can place only one of them: [hooks] t1=0 or t2=0 (both default to 1 when observe=1).
    g_hkHash = GetPrivateProfileIntW(L"hooks", L"hash", 1, ini) != 0;
    if (!g_hkHash) logf("hook T2 lua chunk load: hash off ([hooks] hash=0): chunk bytes are not read");
    g_hkQuiet = (int)GetPrivateProfileIntW(L"hooks", L"quiet", 0, ini);
    if (g_hkQuiet) logf("hook T2 lua chunk load: quiet=%d ([hooks] quiet): 1 counts and forwards only; 2 copies name and size to a ring that a loader thread logs; 3 stores only the pointer and size, the loader thread reads the name", g_hkQuiet);
    if (g_hkQuiet == 2 || g_hkQuiet == 3 || g_hkQuiet == 4) { HANDLE dt = CreateThread(nullptr, 0, hkDrain, nullptr, 0, nullptr); if (dt) CloseHandle(dt); }
    bool want1 = GetPrivateProfileIntW(L"hooks", L"t1", 1, ini) != 0, want2 = GetPrivateProfileIntW(L"hooks", L"t2", 1, ini) != 0;
    if (!want1) logf("hook T1 player-instance setup: off ([hooks] t1=0): not placed");
    if (!want2) logf("hook T2 lua chunk load: off ([hooks] t2=0): not placed");
    if (want1 && hkInstall(T1, base, (void *)hkT1, &o1)) g_hkT1Orig = (HkT1)o1;
    if (want2 && hkInstall(T2, base, (void *)hkT2, &o2)) g_hkT2Orig = (HkT2)o2;
}
