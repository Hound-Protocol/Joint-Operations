// Probe 6-0A: how the game's code is built and behaves, before we ever touch it. Read-only.
// Reads the exe's headers and code in memory, the exe file on disk, Windows' own memory map and thread times, and
// watches the Steam save folder for file names. Writes nothing into the game, calls none of its code, sets no hooks.
// Written from scratch (HP-POL-003). Needs logf() and where() from loader.cpp.
#pragma once
#include <cstdint>

static BYTE *p6Base() { return (BYTE *)GetModuleHandleW(nullptr); }
static IMAGE_NT_HEADERS64 *p6Nt() {
    BYTE *b = p6Base(); auto *dos = (IMAGE_DOS_HEADER *)b;
    if (dos->e_magic != IMAGE_DOS_SIGNATURE) return nullptr;
    auto *nt = (IMAGE_NT_HEADERS64 *)(b + dos->e_lfanew);
    return nt->Signature == IMAGE_NT_SIGNATURE ? nt : nullptr;
}
static void p6SecName(const IMAGE_SECTION_HEADER &s, char out[9]) { memcpy(out, s.Name, 8); out[8] = 0; }
static const char *p6Prot(DWORD p) {
    switch (p & 0xff) {
        case PAGE_NOACCESS: return "---"; case PAGE_READONLY: return "r--"; case PAGE_READWRITE: return "rw-"; case PAGE_WRITECOPY: return "rc-";
        case PAGE_EXECUTE: return "--x"; case PAGE_EXECUTE_READ: return "r-x"; case PAGE_EXECUTE_READWRITE: return "rwx"; case PAGE_EXECUTE_WRITECOPY: return "rcx";
    }
    return "?";
}
static bool p6Readable(DWORD p) {
    if (p & (PAGE_GUARD | PAGE_NOACCESS)) return false;
    return (p & 0xff) & (PAGE_READONLY | PAGE_READWRITE | PAGE_WRITECOPY | PAGE_EXECUTE_READ | PAGE_EXECUTE_READWRITE | PAGE_EXECUTE_WRITECOPY);
}
static bool p6Exec(DWORD p) { return (p & 0xff) & (PAGE_EXECUTE | PAGE_EXECUTE_READ | PAGE_EXECUTE_READWRITE | PAGE_EXECUTE_WRITECOPY); }

// 1. Load address: where the exe sits, where it asks to sit, and whether Windows may move it (ASLR)
static void p6LoadAddress() {
    auto *nt = p6Nt(); if (!nt) return;
    bool aslr = nt->OptionalHeader.DllCharacteristics & IMAGE_DLLCHARACTERISTICS_DYNAMIC_BASE;
    bool relocs = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_BASERELOC].Size != 0;
    void *at = p6Base(); unsigned long long pref = nt->OptionalHeader.ImageBase;
    logf("probe6: load address %p, preferred 0x%llx, ASLR %s, relocations %s: %s", at, pref, aslr ? "on" : "off", relocs ? "present" : "none",
         (unsigned long long)(uintptr_t)at == pref ? (aslr ? "at its preferred address this time (may move on another start)" : "the same address every start")
                                                    : "moved this start");
}

// 2. Code layout as it is now: the exe's memory in runs of the same protection (r = read, w = write, x = run,
//    c = copy-on-write). Logged at start and again only when it changes.
static void p6Layout(const char *why) {
    auto *nt = p6Nt(); if (!nt) return;
    static std::string last;
    BYTE *b = p6Base(), *end = b + nt->OptionalHeader.SizeOfImage;
    std::string s; int runs = 0;
    for (BYTE *p = b; p < end && runs < 48;) {
        MEMORY_BASIC_INFORMATION mi; if (!VirtualQuery(p, &mi, sizeof mi)) break;
        BYTE *rEnd = (BYTE *)mi.BaseAddress + mi.RegionSize; if (rEnd > end) rEnd = end;
        char item[64]; snprintf(item, sizeof item, "%s+0x%llx %llu KB %s", runs ? ", " : "", (unsigned long long)(p - b),
                                (unsigned long long)(rEnd - p) / 1024, mi.State == MEM_COMMIT ? p6Prot(mi.Protect) : "free");
        s += item; runs++; p = rEnd;
    }
    if (s == last) return;
    logf("probe6: layout (%s), %d runs: %s", why, runs, s.c_str());
    // what the headers declare, for comparison
    if (last.empty()) {
        IMAGE_SECTION_HEADER *sec = IMAGE_FIRST_SECTION(nt);
        for (unsigned i = 0; i < nt->FileHeader.NumberOfSections; i++) {
            char nm[9]; p6SecName(sec[i], nm); DWORD c = sec[i].Characteristics;
            MEMORY_BASIC_INFORMATION mi; VirtualQuery(b + sec[i].VirtualAddress, &mi, sizeof mi);
            char decl[4] = { c & IMAGE_SCN_MEM_READ ? 'r' : '-', c & IMAGE_SCN_MEM_WRITE ? 'w' : '-', c & IMAGE_SCN_MEM_EXECUTE ? 'x' : '-', 0 };
            logf("probe6: section %-8s declared %s, now %s", nm, decl, mi.State == MEM_COMMIT ? p6Prot(mi.Protect) : "not committed");
        }
    }
    last = s;
}

// 3. Code fingerprint: every runnable section in 64 KB blocks, each block made of 4 KB pages. Compared with the first
//    look, so we see whether the code changes while the game runs. For blocks that changed, the pages that changed
//    and how many bytes changed since the last look are logged (positions and counts only, never the bytes).
//    0.3.0: the overall value is computed from the block values only (0.2.0 also hashed unset padding bytes).
static uint64_t p6Hash(const BYTE *p, size_t n) {            // fast 64-bit hash, 8 bytes at a time
    uint64_t h = 0x9E3779B97F4A7C15ULL ^ n;
    size_t i = 0;
    for (; i + 8 <= n; i += 8) { uint64_t v; memcpy(&v, p + i, 8); h ^= v; h *= 0x100000001B3ULL; h ^= h >> 29; }
    for (; i < n; i++) { h ^= p[i]; h *= 0x100000001B3ULL; }
    return h;
}
// Reads one 4 KB page if Windows says it is there and readable; false otherwise (never touches a guard page)
static bool p6Page(BYTE *p, uint64_t *h) {
    MEMORY_BASIC_INFORMATION mi;
    if (!VirtualQuery(p, &mi, sizeof mi) || mi.State != MEM_COMMIT || !p6Readable(mi.Protect)) return false;
    *h = p6Hash(p, 4096); return true;
}
struct P6Page { uint32_t rva; uint64_t h; bool ok; };
static std::vector<P6Page> g_p6PagesFirst, g_p6PagesLast;
static std::vector<std::pair<uint32_t, std::vector<BYTE>>> g_p6Copies;   // pages seen changed: their last bytes, to count changes
static int g_p6CopiesMax = 64;
static void p6Fingerprint(const char *why) {
    auto *nt = p6Nt(); if (!nt) return;
    BYTE *b = p6Base(); IMAGE_SECTION_HEADER *sec = IMAGE_FIRST_SECTION(nt);
    ULONGLONG t0 = GetTickCount64();
    std::vector<P6Page> now;
    for (unsigned i = 0; i < nt->FileHeader.NumberOfSections; i++) {
        if (!(sec[i].Characteristics & IMAGE_SCN_MEM_EXECUTE)) continue;
        DWORD size = sec[i].Misc.VirtualSize ? sec[i].Misc.VirtualSize : sec[i].SizeOfRawData;
        for (DWORD off = 0; off < size; off += 4096) {
            P6Page pg = { sec[i].VirtualAddress + off, 0, false };
            pg.ok = p6Page(b + pg.rva, &pg.h); now.push_back(pg);
        }
    }
    // 64 KB blocks from the pages, and the overall value from the blocks
    auto blocks = [](const std::vector<P6Page> &v) {
        std::vector<std::pair<uint32_t, uint64_t>> out;
        for (auto &p : v) {
            uint32_t blk = p.rva & ~0xFFFFu;
            if (out.empty() || out.back().first != blk) out.push_back({ blk, 0x84222325CBF29CE4ULL });
            uint64_t &h = out.back().second; h ^= p.ok ? p.h : 0xDEADULL; h *= 0x100000001B3ULL; h ^= h >> 31;
        }
        return out;
    };
    auto nb = blocks(now);
    uint64_t all = 0x84222325CBF29CE4ULL; for (auto &x : nb) { all ^= x.second; all *= 0x100000001B3ULL; all ^= all >> 31; }
    int unread = 0; for (auto &p : now) if (!p.ok) unread++;
    if (g_p6PagesFirst.empty()) {
        g_p6PagesFirst = now; g_p6PagesLast = now;
        logf("probe6: code fingerprint (%s): %zu blocks of 64 KB (%zu pages), %d pages not readable, overall %016llx, %llu ms",
             why, nb.size(), now.size(), unread, (unsigned long long)all, GetTickCount64() - t0);
        return;
    }
    auto fb = blocks(g_p6PagesFirst);
    int changed = 0; std::string first;
    for (size_t i = 0; i < nb.size() && i < fb.size(); i++) if (nb[i].second != fb[i].second) {
        if (++changed <= 6) { char it[24]; snprintf(it, sizeof it, "%s+0x%x", first.empty() ? "" : " ", nb[i].first); first += it; }
    }
    logf("probe6: code fingerprint (%s): %d of %zu blocks changed since the first look%s%s, %d pages not readable, overall %016llx, %llu ms",
         why, changed, nb.size(), changed ? ", at " : "", first.c_str(), unread, (unsigned long long)all, GetTickCount64() - t0);
    // the pages behind it: changed since the first look, and bytes changed since the last look
    std::string pages; int pc = 0, newly = 0;
    for (size_t i = 0; i < now.size() && i < g_p6PagesFirst.size(); i++) {
        bool vsFirst = now[i].h != g_p6PagesFirst[i].h || now[i].ok != g_p6PagesFirst[i].ok;
        bool vsLast = i < g_p6PagesLast.size() && (now[i].h != g_p6PagesLast[i].h || now[i].ok != g_p6PagesLast[i].ok);
        if (!vsFirst && !vsLast) continue;
        pc++; if (vsLast) newly++;
        int bytes = -1;
        BYTE *p = b + now[i].rva;
        std::vector<BYTE> *copy = nullptr; for (auto &c : g_p6Copies) if (c.first == now[i].rva) { copy = &c.second; break; }
        if (now[i].ok) {
            if (copy) { bytes = 0; for (int k = 0; k < 4096; k++) if ((*copy)[k] != p[k]) bytes++; memcpy(copy->data(), p, 4096); }
            else if ((int)g_p6Copies.size() < g_p6CopiesMax) g_p6Copies.push_back({ now[i].rva, std::vector<BYTE>(p, p + 4096) });
        }
        if (pc <= 12) {
            char it[64]; snprintf(it, sizeof it, "%s+0x%x%s", pages.empty() ? "" : ", ", now[i].rva, vsLast ? " (changed now" : "");
            pages += it;
            if (vsLast) { if (bytes >= 0) { snprintf(it, sizeof it, ", %d bytes since the copy", bytes); pages += it; } pages += ")"; }
        }
    }
    if (pc) logf("probe6: code pages (%s): %d of %zu pages differ from the first look, %d changed since the last look: %s%s", why, pc, now.size(), newly, pages.c_str(), pc > 12 ? ", ..." : "");
    g_p6PagesLast = now;
}

// 4. The exe file on disk: which section the program starts in, Steam's wrapper section (.bind), and how random
//    each section's bytes are (entropy 0-8: above 7.5 is packed or encrypted, plain code is about 6). Then the same
//    sections in memory once the game runs: a big drop means the code was unpacked at start.
//    The same pass looks for a Lua scripting engine by its public version strings.
static double p6Entropy(const uint64_t c[256], uint64_t n) {
    if (!n) return 0;
    double e = 0;
    for (int i = 0; i < 256; i++) if (c[i]) { double p = (double)c[i] / n; e -= p * log2(p); }
    return e;
}
static void p6ExeFile(const wchar_t *exe) {
    auto *nt = p6Nt(); if (!nt) return;
    IMAGE_SECTION_HEADER *sec = IMAGE_FIRST_SECTION(nt); unsigned ns = nt->FileHeader.NumberOfSections;
    DWORD ep = nt->OptionalHeader.AddressOfEntryPoint; char epSec[9] = "?"; bool bind = false;
    for (unsigned i = 0; i < ns; i++) {
        char nm[9]; p6SecName(sec[i], nm);
        if (!strcmp(nm, ".bind")) bind = true;
        if (ep >= sec[i].VirtualAddress && ep < sec[i].VirtualAddress + (sec[i].Misc.VirtualSize ? sec[i].Misc.VirtualSize : sec[i].SizeOfRawData)) memcpy(epSec, nm, 9);
    }
    logf("probe6: wrapper: the program starts in section %s; Steam's wrapper section .bind %s", epSec,
         bind ? (strcmp(epSec, ".bind") ? "present, but the start is elsewhere" : "present and the start is in it: the exe is wrapped by Steam")
              : "absent: not wrapped by Steam's DRM");
    HANDLE f = CreateFileW(exe, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING, FILE_FLAG_SEQUENTIAL_SCAN, nullptr);
    if (f == INVALID_HANDLE_VALUE) { logf("probe6: wrapper: could not open the exe file (error %lu)", GetLastError()); return; }
    static const char *needles[] = { "Lua 5.", "LuaJIT", "lua_pcall", "luaL_loadbuffer", "lua_newstate", "$LuaVersion" };
    int hits[6] = {}; char ver[40] = "";
    std::vector<BYTE> buf(4 << 20); const DWORD OV = 64;
    for (unsigned i = 0; i < ns; i++) {
        uint64_t cnt[256] = {}, n = 0;
        DWORD left = sec[i].SizeOfRawData; LARGE_INTEGER at; at.QuadPart = sec[i].PointerToRawData;
        if (!left || !SetFilePointerEx(f, at, nullptr, FILE_BEGIN)) continue;
        DWORD keep = 0;
        while (left) {
            DWORD want = left < (DWORD)buf.size() - OV ? left : (DWORD)buf.size() - OV, got = 0;
            if (!ReadFile(f, buf.data() + keep, want, &got, nullptr) || !got) break;
            for (DWORD k = keep; k < keep + got; k++) cnt[buf[k]]++;
            n += got; left -= got;
            DWORD len = keep + got;
            for (int s = 0; s < 6; s++) {
                size_t nl = strlen(needles[s]);
                for (DWORD k = 0; k + nl <= len; k++) if (buf[k] == (BYTE)needles[s][0] && !memcmp(&buf[k], needles[s], nl)) {
                    if (k + nl > keep) hits[s]++;   // not already counted in the overlap kept from the last read
                    if (s == 0 && !ver[0]) { DWORD m = 0; while (m < sizeof ver - 1 && k + m < len && buf[k + m] >= 32 && buf[k + m] < 127) { ver[m] = (char)buf[k + m]; m++; } ver[m] = 0; }
                }
            }
            keep = len > OV ? OV : len; memmove(buf.data(), buf.data() + len - keep, keep);
        }
        char nm[9]; p6SecName(sec[i], nm);
        logf("probe6: wrapper: section %-8s on disk %6lu KB, entropy %.2f%s", nm, (unsigned long)(sec[i].SizeOfRawData / 1024), p6Entropy(cnt, n),
             p6Entropy(cnt, n) > 7.5 ? " (packed or encrypted)" : "");
    }
    CloseHandle(f);
    logf("probe6: scripting: Lua version string %s%s%s; lua_pcall %d, luaL_loadbuffer %d, lua_newstate %d, LuaJIT %d, $LuaVersion %d",
         ver[0] ? "found: \"" : "not found", ver, ver[0] ? "\"" : "", hits[2], hits[3], hits[4], hits[1], hits[5]);
}
// The same sections in memory (readable parts only), to compare with the disk
static void p6MemoryEntropy(const char *why) {
    auto *nt = p6Nt(); if (!nt) return;
    BYTE *b = p6Base(); IMAGE_SECTION_HEADER *sec = IMAGE_FIRST_SECTION(nt);
    std::string s;
    for (unsigned i = 0; i < nt->FileHeader.NumberOfSections; i++) {
        uint64_t cnt[256] = {}, n = 0;
        BYTE *p = b + sec[i].VirtualAddress, *e = p + (sec[i].Misc.VirtualSize ? sec[i].Misc.VirtualSize : sec[i].SizeOfRawData);
        while (p < e) {
            MEMORY_BASIC_INFORMATION mi; if (!VirtualQuery(p, &mi, sizeof mi)) break;
            BYTE *re = (BYTE *)mi.BaseAddress + mi.RegionSize; if (re > e) re = e;
            if (mi.State == MEM_COMMIT && p6Readable(mi.Protect)) { for (BYTE *q = p; q < re; q++) cnt[*q]++; n += re - p; }
            p = re;
        }
        char nm[9], item[48]; p6SecName(sec[i], nm); snprintf(item, sizeof item, "%s%s %.2f", s.empty() ? "" : ", ", nm, p6Entropy(cnt, n)); s += item;
    }
    logf("probe6: wrapper: entropy in memory (%s): %s", why, s.c_str());
}

// 5. Runtime code: memory outside any DLL or the exe that the process made runnable (generated or unpacked code)
struct P6Region { uintptr_t base; SIZE_T size; DWORD prot; };
static std::vector<P6Region> g_p6Code;
static void p6RuntimeCode(const char *why) {
    std::vector<P6Region> now; SIZE_T total = 0;
    for (BYTE *p = (BYTE *)0x10000; (uintptr_t)p < 0x7FFFFFFF0000ULL;) {
        MEMORY_BASIC_INFORMATION mi; if (!VirtualQuery(p, &mi, sizeof mi)) break;
        if (mi.State == MEM_COMMIT && mi.Type != MEM_IMAGE && p6Exec(mi.Protect)) { now.push_back({ (uintptr_t)mi.BaseAddress, mi.RegionSize, mi.Protect }); total += mi.RegionSize; }
        BYTE *nx = (BYTE *)mi.BaseAddress + mi.RegionSize; if (nx <= p) break; p = nx;
    }
    int added = 0, gone = 0; std::string news;
    for (auto &r : now) { bool k = false; for (auto &o : g_p6Code) if (o.base == r.base) { k = true; break; }
        if (!k) { added++; if (added <= 4) { char it[64]; snprintf(it, sizeof it, "%s%llu KB %s", news.empty() ? "" : ", ", (unsigned long long)r.size / 1024, p6Prot(r.prot)); news += it; } } }
    for (auto &o : g_p6Code) { bool k = false; for (auto &r : now) if (o.base == r.base) { k = true; break; } if (!k) gone++; }
    if (added || gone || g_p6Code.empty())
        logf("probe6: runtime code (%s): %zu regions, %llu KB runnable outside DLLs, +%d -%d%s%s%s", why, now.size(), (unsigned long long)total / 1024,
             added, gone, news.empty() ? "" : " (new: ", news.c_str(), news.empty() ? "" : (added > 4 ? ", ...)" : ")"));
    g_p6Code = now;
}

// 6. Busy threads: CPU time per thread since the last look, the top four, with where each starts and its name.
//    The busiest is usually the main loop; that is the thread any later hook must respect.
struct P6Thread { DWORD id; ULONGLONG cpu; };
static std::vector<P6Thread> g_p6Cpu; static ULONGLONG g_p6CpuAt = 0;
static void p6Busy(const char *why) {
    typedef HRESULT (WINAPI *GTD)(HANDLE, PWSTR *);
    static GTD gtd = (GTD)GetProcAddress(GetModuleHandleW(L"kernel32.dll"), "GetThreadDescription");
    static NtQIT q = (NtQIT)GetProcAddress(GetModuleHandleW(L"ntdll.dll"), "NtQueryInformationThread");
    ULONGLONG nowMs = GetTickCount64(), span = g_p6CpuAt ? nowMs - g_p6CpuAt : 0; g_p6CpuAt = nowMs;
    struct Top { DWORD id; double pct; ULONG_PTR start; wchar_t name[48]; };
    std::vector<P6Thread> now; std::vector<Top> tops;
    for (DWORD id : g_threads) {
        HANDLE h = OpenThread(THREAD_QUERY_INFORMATION | THREAD_QUERY_LIMITED_INFORMATION, FALSE, id); if (!h) continue;
        FILETIME c, x, k, u; ULONGLONG cpu = 0;
        if (GetThreadTimes(h, &c, &x, &k, &u)) cpu = (((ULONGLONG)k.dwHighDateTime << 32) | k.dwLowDateTime) + (((ULONGLONG)u.dwHighDateTime << 32) | u.dwLowDateTime);
        now.push_back({ id, cpu });
        if (span) for (auto &o : g_p6Cpu) if (o.id == id && cpu >= o.cpu) {
            double pct = (cpu - o.cpu) / 10000.0 / span * 100.0;   // 100 ns units to ms, of one core
            if (pct >= 1.0) {
                Top t = { id, pct, 0, L"" };
                if (q) q(h, 9, &t.start, sizeof t.start, nullptr);
                PWSTR d = nullptr; if (gtd && SUCCEEDED(gtd(h, &d)) && d) { wcsncpy(t.name, d, 47); t.name[47] = 0; } if (d) LocalFree(d);
                tops.push_back(t);
            }
            break;
        }
        CloseHandle(h);
    }
    g_p6Cpu = now;
    if (!span) return;
    std::sort(tops.begin(), tops.end(), [](const Top &a, const Top &b) { return a.pct > b.pct; });
    std::string s; double sum = 0; for (auto &t : tops) sum += t.pct;
    for (size_t i = 0; i < tops.size() && i < 4; i++) {
        char w[MAX_PATH + 40]; if (tops[i].start) where((void *)tops[i].start, w, sizeof w); else snprintf(w, sizeof w, "unknown start");
        char it[MAX_PATH + 120]; snprintf(it, sizeof it, "%sthread %lu %.0f%% at %s%s%ls%s", s.empty() ? "" : "; ", tops[i].id, tops[i].pct, w,
                                          tops[i].name[0] ? " '" : "", tops[i].name, tops[i].name[0] ? "'" : "");
        s += it;
    }
    logf("probe6: busy threads (%s): all threads %.0f%% of one core; %s", why, sum, s.empty() ? "none above 1%" : s.c_str());
}

// 7. Save moments: the game's own save files in Steam's save folders (287700 and 311340). One SAVE line per save
//    (0.3.0: the files written within a second or so are collected, temporary files left out). Only the file names
//    are logged, never the account folder or a path. Under Proton the saves go to the Linux Steam folder, which the
//    game sees as Z:\..., so that folder is watched too.
static CRITICAL_SECTION g_p6SaveLock; static std::vector<std::wstring> g_p6SaveFiles; static ULONGLONG g_p6SaveLast = 0; static int g_p6Saves = 0;
static DWORD WINAPI p6SaveThread(LPVOID root) {
    wchar_t *dir = (wchar_t *)root;
    HANDLE d = CreateFileW(dir, FILE_LIST_DIRECTORY, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING, FILE_FLAG_BACKUP_SEMANTICS, nullptr);
    if (d == INVALID_HANDLE_VALUE) return 0;
    alignas(DWORD) static BYTE bufs[2][16384]; static volatile LONG which = 0; BYTE *buf = bufs[InterlockedIncrement(&which) & 1];
    for (;;) {
        DWORD got = 0;
        if (!ReadDirectoryChangesW(d, buf, 16384, TRUE, FILE_NOTIFY_CHANGE_LAST_WRITE | FILE_NOTIFY_CHANGE_FILE_NAME | FILE_NOTIFY_CHANGE_SIZE, &got, nullptr, nullptr)) break;
        if (!got) continue;
        for (FILE_NOTIFY_INFORMATION *fi = (FILE_NOTIFY_INFORMATION *)buf;; fi = (FILE_NOTIFY_INFORMATION *)((BYTE *)fi + fi->NextEntryOffset)) {
            std::wstring rel(fi->FileName, fi->FileNameLength / sizeof(wchar_t));
            size_t app = rel.find(L"\\287700\\"); if (app == std::wstring::npos) app = rel.find(L"\\311340\\");
            size_t slash = rel.rfind(L'\\');
            if (app != std::wstring::npos && slash != std::wstring::npos && slash > app + 7) {
                std::wstring name = rel.substr(slash + 1);
                bool temp = name.find(L'~') != std::wstring::npos || (name.size() > 5 && (!_wcsicmp(name.c_str() + name.size() - 5, L".stmp") || !_wcsicmp(name.c_str() + name.size() - 4, L".tmp")))
                            || !_wcsicmp(name.c_str(), L"remotecache.vdf") || name == L"remote" || name == L"local";
                if (!temp) {
                    std::wstring tag = name + L" (" + rel.substr(app + 1, 6) + L")";
                    EnterCriticalSection(&g_p6SaveLock);
                    bool have = false; for (auto &x : g_p6SaveFiles) if (x == tag) have = true;
                    if (!have && g_p6SaveFiles.size() < 12) g_p6SaveFiles.push_back(tag);
                    g_p6SaveLast = GetTickCount64();
                    LeaveCriticalSection(&g_p6SaveLock);
                }
            }
            if (!fi->NextEntryOffset) break;
        }
    }
    CloseHandle(d); return 0;
}
// Called from the worker every 100 ms: a save is complete when no save file was written for 1.5 s
static bool p6SaveFlush() {
    if (!g_p6SaveLast || GetTickCount64() - g_p6SaveLast < 1500) return false;
    EnterCriticalSection(&g_p6SaveLock);
    std::string s; for (auto &x : g_p6SaveFiles) { char n[160]; WideCharToMultiByte(CP_UTF8, 0, x.c_str(), -1, n, sizeof n, nullptr, nullptr); if (!s.empty()) s += ", "; s += n; }
    g_p6SaveFiles.clear(); g_p6SaveLast = 0;
    LeaveCriticalSection(&g_p6SaveLock);
    if (++g_p6Saves <= 300) logf("SAVE %d: %s (auto)", g_p6Saves, s.c_str());
    return true;
}
static void p6StartSaveWatch() {
    InitializeCriticalSection(&g_p6SaveLock);
    std::vector<std::wstring> roots;
    wchar_t steam[MAX_PATH] = L""; DWORD sz = sizeof steam;
    if (RegGetValueW(HKEY_CURRENT_USER, L"Software\\Valve\\Steam", L"SteamPath", RRF_RT_REG_SZ, nullptr, steam, &sz) == ERROR_SUCCESS && steam[0]) {
        for (wchar_t *c = steam; *c; c++) if (*c == L'/') *c = L'\\';
        roots.push_back(std::wstring(steam) + L"\\userdata");
    }
    // Proton: the Linux Steam folder, as the game sees it (Z: is the Linux root)
    wchar_t lin[MAX_PATH] = L"";
    if (GetEnvironmentVariableW(L"STEAM_COMPAT_CLIENT_INSTALL_PATH", lin, MAX_PATH) && lin[0] == L'/') {
        std::wstring z = L"Z:"; for (wchar_t *c = lin; *c; c++) z += *c == L'/' ? L'\\' : *c;
        roots.push_back(z + L"\\userdata");
    }
    int n = 0;
    for (auto &r : roots) {
        DWORD a = GetFileAttributesW(r.c_str());
        if (a == INVALID_FILE_ATTRIBUTES || !(a & FILE_ATTRIBUTE_DIRECTORY)) continue;
        wchar_t *copy = _wcsdup(r.c_str());
        HANDLE t = CreateThread(nullptr, 0, p6SaveThread, copy, 0, nullptr); if (t) { CloseHandle(t); n++; }
    }
    logf("probe6: saves: watching %d Steam save folder%s for MGSV (287700, 311340)%s", n, n == 1 ? "" : "s",
         n ? "" : ": none found, saves are not tracked this session");
}

// 8. Still-and-move routine (F11): what changes in the game's own writable memory while the player stands still and
//    while they move. The window shows STAND STILL, then MOVE, then STAND STILL again. Every 2 s the loader takes a
//    fingerprint of every 4 KB page in the exe's writable sections (.data2, .bss, .xdata, .xtls) and counts the
//    private memory the game holds. Pages that change only while moving are the first leads to where the player's
//    state lives. Positions and counts only, never the bytes. Read-only.
struct P6Plan { int still = 20, move = 20, snapMs = 2000; };
static P6Plan g_p6Plan;
struct P6Routine {
    volatile bool on = false; ULONGLONG start = 0, lastSnap = 0; int phase = -1;
    std::vector<uint32_t> rva; std::vector<uint64_t> prev; std::vector<uint16_t> still, move; int snapsStill = 0, snapsMove = 0, skip = 0;
    unsigned long long heapMin[3] = { ~0ULL, ~0ULL, ~0ULL }, heapMax[3] = {};
};
static P6Routine g_p6R;
static int p6RoutinePhase() {                               // 0 still, 1 move, 2 still again, 3 done
    if (!g_p6R.on) return -1;
    ULONGLONG s = (GetTickCount64() - g_p6R.start) / 1000;
    return s < (ULONGLONG)g_p6Plan.still ? 0 : s < (ULONGLONG)(g_p6Plan.still + g_p6Plan.move) ? 1 : s < (ULONGLONG)(2 * g_p6Plan.still + g_p6Plan.move) ? 2 : 3;
}
static int p6RoutineLeft() {
    ULONGLONG s = (GetTickCount64() - g_p6R.start) / 1000; int p = p6RoutinePhase();
    long end = p == 0 ? g_p6Plan.still : p == 1 ? g_p6Plan.still + g_p6Plan.move : 2 * g_p6Plan.still + g_p6Plan.move;
    return (int)(end - (long)s);
}
static float p6RoutineProgress() { return (GetTickCount64() - g_p6R.start) / 1000.f / (2 * g_p6Plan.still + g_p6Plan.move); }
static unsigned long long p6PrivateBytes() {
    unsigned long long t = 0;
    for (BYTE *p = (BYTE *)0x10000; (uintptr_t)p < 0x7FFFFFFF0000ULL;) {
        MEMORY_BASIC_INFORMATION mi; if (!VirtualQuery(p, &mi, sizeof mi)) break;
        if (mi.State == MEM_COMMIT && mi.Type == MEM_PRIVATE) t += mi.RegionSize;
        BYTE *nx = (BYTE *)mi.BaseAddress + mi.RegionSize; if (nx <= p) break; p = nx;
    }
    return t;
}
static void p6Snapshot(bool first) {
    BYTE *b = p6Base(); int ph = p6RoutinePhase();
    for (size_t i = 0; i < g_p6R.rva.size(); i++) {
        uint64_t h = 0; bool ok = p6Page(b + g_p6R.rva[i], &h); if (!ok) h = 0xDEADULL;
        if (!first && h != g_p6R.prev[i] && g_p6R.skip == 0) { if (ph == 1) { if (g_p6R.move[i] < 65535) g_p6R.move[i]++; } else if (ph == 0 || ph == 2) { if (g_p6R.still[i] < 65535) g_p6R.still[i]++; } }
        g_p6R.prev[i] = h;
    }
    if (!first && g_p6R.skip == 0) { if (ph == 1) g_p6R.snapsMove++; else g_p6R.snapsStill++; }
    if (g_p6R.skip > 0) g_p6R.skip--;
    unsigned long long pb = p6PrivateBytes();
    if (ph >= 0 && ph <= 2) { if (pb < g_p6R.heapMin[ph]) g_p6R.heapMin[ph] = pb; if (pb > g_p6R.heapMax[ph]) g_p6R.heapMax[ph] = pb; }
}
static void p6RoutineStart() {
    if (g_p6R.on) { logf("probe6: routine: already running"); return; }
    auto *nt = p6Nt(); if (!nt) return;
    IMAGE_SECTION_HEADER *sec = IMAGE_FIRST_SECTION(nt);
    g_p6R = P6Routine();
    for (unsigned i = 0; i < nt->FileHeader.NumberOfSections; i++) {
        if (!(sec[i].Characteristics & IMAGE_SCN_MEM_WRITE)) continue;
        DWORD size = sec[i].Misc.VirtualSize ? sec[i].Misc.VirtualSize : sec[i].SizeOfRawData;
        for (DWORD off = 0; off < size; off += 4096) g_p6R.rva.push_back(sec[i].VirtualAddress + off);
    }
    g_p6R.prev.assign(g_p6R.rva.size(), 0); g_p6R.still.assign(g_p6R.rva.size(), 0); g_p6R.move.assign(g_p6R.rva.size(), 0);
    g_p6R.start = GetTickCount64(); g_p6R.on = true; g_p6R.phase = 0;
    ULONGLONG t0 = GetTickCount64(); p6Snapshot(true);
    logf("probe6: routine: started (F11): stand still %d s, move %d s, stand still %d s; %zu writable pages, one look every %d ms (a look takes %llu ms)",
         g_p6Plan.still, g_p6Plan.move, g_p6Plan.still, g_p6R.rva.size(), g_p6Plan.snapMs, GetTickCount64() - t0);
    g_p6R.lastSnap = GetTickCount64();
}
static const char *p6SecOf(uint32_t rva, char out[9]) {
    auto *nt = p6Nt(); strcpy(out, "?"); if (!nt) return out;
    IMAGE_SECTION_HEADER *sec = IMAGE_FIRST_SECTION(nt);
    for (unsigned i = 0; i < nt->FileHeader.NumberOfSections; i++) {
        DWORD size = sec[i].Misc.VirtualSize ? sec[i].Misc.VirtualSize : sec[i].SizeOfRawData;
        if (rva >= sec[i].VirtualAddress && rva < sec[i].VirtualAddress + size) { p6SecName(sec[i], out); break; }
    }
    return out;
}
// Called every 100 ms by the worker. Returns true on a phase change (for the sound).
static bool p6RoutineTick() {
    if (!g_p6R.on) return false;
    int ph = p6RoutinePhase(); bool changed = ph != g_p6R.phase;
    if (changed && ph <= 2) { logf("probe6: routine: %s", ph == 1 ? "MOVE now" : "STAND STILL again"); g_p6R.skip = 1; }   // the first look of a phase mixes both
    g_p6R.phase = ph;
    if (ph <= 2 && GetTickCount64() - g_p6R.lastSnap >= (ULONGLONG)g_p6Plan.snapMs) { g_p6R.lastSnap = GetTickCount64(); p6Snapshot(false); }
    if (ph == 3) {
        int always = 0, moveOnly = 0, stillOnly = 0, both = 0; std::string list; int listed = 0;
        struct Sec { char n[9]; int moveOnly, always; }; std::vector<Sec> secs;
        auto bump = [&](uint32_t rva, bool mo) { char n[9]; p6SecOf(rva, n); for (auto &x : secs) if (!strcmp(x.n, n)) { (mo ? x.moveOnly : x.always)++; return; } Sec s; strcpy(s.n, n); s.moveOnly = mo; s.always = !mo; secs.push_back(s); };
        for (size_t i = 0; i < g_p6R.rva.size(); i++) {
            int m = g_p6R.move[i], s = g_p6R.still[i];
            if (!m && !s) continue;
            if (m >= 3 && s == 0) {
                moveOnly++; bump(g_p6R.rva[i], true);
                if (listed < 40) { char it[24]; snprintf(it, sizeof it, "%s+0x%x", list.empty() ? "" : " ", g_p6R.rva[i]); list += it; listed++; }
            } else if (s * 2 >= g_p6R.snapsStill && s) { always++; bump(g_p6R.rva[i], false); }
            else if (!m) stillOnly++; else both++;
        }
        std::string bysec; for (auto &x : secs) { char it[64]; snprintf(it, sizeof it, "%s%s %d/%d", bysec.empty() ? "" : ", ", x.n, x.moveOnly, x.always); bysec += it; }
        logf("probe6: routine: done, %d still and %d moving looks; pages changing all the time %d, only while moving %d, now and then %d (by section, moving/always: %s)",
             g_p6R.snapsStill, g_p6R.snapsMove, always, moveOnly, stillOnly + both, bysec.empty() ? "none" : bysec.c_str());
        if (moveOnly) logf("probe6: routine: pages changing only while moving: %s%s", list.c_str(), moveOnly > 40 ? " ..." : "");
        logf("probe6: routine: private memory still %llu-%llu MB, moving %llu-%llu MB, still again %llu-%llu MB",
             g_p6R.heapMin[0] >> 20, g_p6R.heapMax[0] >> 20, g_p6R.heapMin[1] >> 20, g_p6R.heapMax[1] >> 20, g_p6R.heapMin[2] >> 20, g_p6R.heapMax[2] >> 20);
        g_p6R.on = false; g_p6R.rva.clear(); g_p6R.prev.clear(); g_p6R.still.clear(); g_p6R.move.clear();
        g_p6R.rva.shrink_to_fit(); g_p6R.prev.shrink_to_fit(); g_p6R.still.shrink_to_fit(); g_p6R.move.shrink_to_fit();
    }
    return changed;
}

// 9. The probe plan: timings that can change without a new loader (JointOps\probe-plan.ini, written by the Workbench)
struct P6Times { std::vector<int> fpAt{ 10, 30, 60, 300 }; int fpEvery = 900, busy = 30, runtime = 60, rhythm = 10; };
static P6Times g_p6T;
static void p6ReadPlan(const wchar_t *dir) {
    wchar_t ini[MAX_PATH]; swprintf(ini, MAX_PATH, L"%ls\\probe-plan.ini", dir);
    if (GetFileAttributesW(ini) == INVALID_FILE_ATTRIBUTES) { logf("probe6: plan: no probe-plan.ini, using the built-in timings"); return; }
    auto num = [&](const wchar_t *k, int d, int lo, int hi) { int v = (int)GetPrivateProfileIntW(L"plan", k, d, ini); return v < lo ? lo : v > hi ? hi : v; };
    g_p6T.fpEvery = num(L"fingerprint_every", 900, 60, 3600); g_p6T.busy = num(L"busy_every", 30, 5, 600);
    g_p6T.runtime = num(L"runtime_every", 60, 10, 600); g_p6T.rhythm = num(L"rhythm_every", 10, 5, 120);
    g_p6Plan.still = num(L"routine_still", 20, 5, 120); g_p6Plan.move = num(L"routine_move", 20, 5, 120); g_p6Plan.snapMs = num(L"routine_look_ms", 2000, 500, 10000);
    wchar_t at[200] = L""; GetPrivateProfileStringW(L"plan", L"fingerprint_at", L"", at, 200, ini);
    if (at[0]) { g_p6T.fpAt.clear(); for (wchar_t *c = at; *c;) { int v = (int)wcstol(c, &c, 10); if (v > 0 && v < 3600) g_p6T.fpAt.push_back(v); while (*c && (*c < L'0' || *c > L'9')) c++; } }
    std::string at8; for (int v : g_p6T.fpAt) { if (!at8.empty()) at8 += ","; at8 += std::to_string(v); }
    logf("probe6: plan: fingerprint at %s s and every %d s, busy threads every %d s, runtime code every %d s, rhythm every %d s, routine %d/%d/%d s, a look every %d ms",
         at8.c_str(), g_p6T.fpEvery, g_p6T.busy, g_p6T.runtime, g_p6T.rhythm, g_p6Plan.still, g_p6Plan.move, g_p6Plan.still, g_p6Plan.snapMs);
}
