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

// 3. Code fingerprint: every runnable section in 64 KB blocks (FNV-1a). Compared with the first look, so we see
//    whether the code changes while the game runs (unpacking, self-checks, patching).
struct P6Block { uint32_t rva; uint64_t h; bool ok; };
static std::vector<P6Block> g_p6First;
static uint64_t p6Fnv(const BYTE *p, size_t n) { uint64_t h = 1469598103934665603ULL; for (size_t i = 0; i < n; i++) { h ^= p[i]; h *= 1099511628211ULL; } return h; }
static void p6Fingerprint(const char *why) {
    auto *nt = p6Nt(); if (!nt) return;
    BYTE *b = p6Base(); IMAGE_SECTION_HEADER *sec = IMAGE_FIRST_SECTION(nt);
    std::vector<P6Block> now; const DWORD BLK = 65536;
    ULONGLONG t0 = GetTickCount64();
    for (unsigned i = 0; i < nt->FileHeader.NumberOfSections; i++) {
        if (!(sec[i].Characteristics & IMAGE_SCN_MEM_EXECUTE)) continue;
        DWORD size = sec[i].Misc.VirtualSize ? sec[i].Misc.VirtualSize : sec[i].SizeOfRawData;
        for (DWORD off = 0; off < size; off += BLK) {
            DWORD rva = sec[i].VirtualAddress + off, n = size - off < BLK ? size - off : BLK;
            P6Block blk = { rva, 0, false };
            // read only what Windows says is there and readable, region by region (never a guard or empty page)
            BYTE *p = b + rva, *e = p + n; uint64_t h = 1469598103934665603ULL; bool ok = true;
            while (p < e) {
                MEMORY_BASIC_INFORMATION mi; if (!VirtualQuery(p, &mi, sizeof mi)) { ok = false; break; }
                BYTE *re = (BYTE *)mi.BaseAddress + mi.RegionSize; if (re > e) re = e;
                if (mi.State != MEM_COMMIT || !p6Readable(mi.Protect)) { ok = false; p = re; continue; }
                for (BYTE *q = p; q < re; q++) { h ^= *q; h *= 1099511628211ULL; }
                p = re;
            }
            blk.h = h; blk.ok = ok; now.push_back(blk);
        }
    }
    int unread = 0; for (auto &x : now) if (!x.ok) unread++;
    uint64_t all = p6Fnv((const BYTE *)now.data(), now.size() * sizeof(P6Block));
    if (g_p6First.empty()) {
        g_p6First = now;
        logf("probe6: code fingerprint (%s): %zu blocks of 64 KB, %d not readable, overall %016llx, %llu ms", why, now.size(), unread, (unsigned long long)all, GetTickCount64() - t0);
        return;
    }
    int changed = 0; std::string first;
    for (size_t i = 0; i < now.size() && i < g_p6First.size(); i++) {
        if (now[i].h == g_p6First[i].h && now[i].ok == g_p6First[i].ok) continue;
        if (++changed <= 6) { char it[24]; snprintf(it, sizeof it, "%s+0x%x", first.empty() ? "" : " ", now[i].rva); first += it; }
    }
    logf("probe6: code fingerprint (%s): %d of %zu blocks changed since the first look%s%s, %d not readable, overall %016llx, %llu ms",
         why, changed, now.size(), changed ? ", first at " : "", first.c_str(), unread, (unsigned long long)all, GetTickCount64() - t0);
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

// 7. Save moments: file names the game writes in its Steam save folders (287700 and 311340), with the time.
//    Only the file name and its folder number are logged, never the account folder.
static wchar_t g_p6SaveRoot[MAX_PATH] = L"";
static DWORD WINAPI p6SaveThread(LPVOID) {
    HANDLE d = CreateFileW(g_p6SaveRoot, FILE_LIST_DIRECTORY, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING, FILE_FLAG_BACKUP_SEMANTICS, nullptr);
    if (d == INVALID_HANDLE_VALUE) { logf("probe6: saves: cannot watch the Steam save folders (error %lu)", GetLastError()); return 0; }
    logf("probe6: saves: watching Steam's save folders for MGSV (287700, 311340)");
    alignas(DWORD) static BYTE buf[16384]; wchar_t lastName[MAX_PATH] = L""; ULONGLONG lastAt = 0; int n = 0;
    for (;;) {
        DWORD got = 0;
        if (!ReadDirectoryChangesW(d, buf, sizeof buf, TRUE, FILE_NOTIFY_CHANGE_LAST_WRITE | FILE_NOTIFY_CHANGE_FILE_NAME | FILE_NOTIFY_CHANGE_SIZE, &got, nullptr, nullptr)) {
            logf("probe6: saves: watch stopped (error %lu)", GetLastError()); break; }
        if (!got) continue;
        for (FILE_NOTIFY_INFORMATION *fi = (FILE_NOTIFY_INFORMATION *)buf;; fi = (FILE_NOTIFY_INFORMATION *)((BYTE *)fi + fi->NextEntryOffset)) {
            wchar_t rel[MAX_PATH]; size_t len = fi->FileNameLength / sizeof(wchar_t); if (len >= MAX_PATH) len = MAX_PATH - 1;
            wmemcpy(rel, fi->FileName, len); rel[len] = 0;
            const wchar_t *app = wcsstr(rel, L"\\287700\\"); if (!app) app = wcsstr(rel, L"\\311340\\");
            if (app && (fi->Action == FILE_ACTION_ADDED || fi->Action == FILE_ACTION_MODIFIED || fi->Action == FILE_ACTION_RENAMED_NEW_NAME)) {
                ULONGLONG t = GetTickCount64();
                if (wcscmp(app, lastName) || t - lastAt > 3000) {                         // one line per save, not per write
                    if (++n <= 400) logf("SAVE %ls (auto)", app + 1);
                    wcsncpy(lastName, app, MAX_PATH - 1); lastName[MAX_PATH - 1] = 0;
                }
                lastAt = t;
            }
            if (!fi->NextEntryOffset) break;
        }
    }
    CloseHandle(d); return 0;
}
static void p6StartSaveWatch() {
    wchar_t steam[MAX_PATH] = L""; DWORD sz = sizeof steam;
    if (RegGetValueW(HKEY_CURRENT_USER, L"Software\\Valve\\Steam", L"SteamPath", RRF_RT_REG_SZ, nullptr, steam, &sz) != ERROR_SUCCESS || !steam[0]) {
        logf("probe6: saves: Steam's folder is not in the registry; not watched"); return; }
    for (wchar_t *c = steam; *c; c++) if (*c == L'/') *c = L'\\';
    swprintf(g_p6SaveRoot, MAX_PATH, L"%ls\\userdata", steam);
    HANDLE t = CreateThread(nullptr, 0, p6SaveThread, nullptr, 0, nullptr); if (t) CloseHandle(t);
}
