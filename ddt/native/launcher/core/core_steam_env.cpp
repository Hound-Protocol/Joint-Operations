// Joint Operations launcher core: the real-disk side of the Steam / game folder search.
#define WIN32_LEAN_AND_MEAN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include "core_steam_env.hpp"

#include <algorithm>
#include <cwctype>
#include <mutex>

#include "core_util.hpp"

namespace ddt::core {

namespace {

struct Context {
    std::mutex lock;
    std::wstring choice, launcher;
    std::uint32_t user = 0;
    std::int64_t user_at_ms = -1000000;
    std::wstring user_for;   // the choice and folder the cached user was found for
};
Context& Ctx() {
    static Context c;
    return c;
}

void AddRoot(std::vector<std::wstring>& list, std::wstring v) {
    if (v.empty()) return;
    std::replace(v.begin(), v.end(), L'/', L'\\');
    for (const std::wstring& e : list)
        if (IEquals(e, v)) return;
    list.push_back(v);
}

}  // namespace

void SetSteamChoice(const std::wstring& folder) {
    Context& c = Ctx();
    std::lock_guard<std::mutex> g(c.lock);
    c.choice = folder;
    c.user_at_ms = -1000000;
}
std::wstring SteamChoice() {
    Context& c = Ctx();
    std::lock_guard<std::mutex> g(c.lock);
    return c.choice;
}
void SetLauncherFolder(const std::wstring& folder) {
    Context& c = Ctx();
    std::lock_guard<std::mutex> g(c.lock);
    c.launcher = folder;
    c.user_at_ms = -1000000;
}
std::wstring LauncherFolder() {
    Context& c = Ctx();
    std::lock_guard<std::mutex> g(c.lock);
    return c.launcher;
}

LocateFs DiskLocateFs() {
    LocateFs fs;
    fs.is_dir = [](const std::wstring& p) { return IsDir(p); };
    fs.is_file = [](const std::wstring& p) { return IsFile(p); };
    fs.read_text = [](const std::wstring& p, std::string& out) { return ReadTextShared(p, out, 4u << 20); };
    fs.list_dirs = [](const std::wstring& p) {
        std::vector<std::wstring> names;
        for (const DirEntry& e : ListDirectory(p))
            if (e.directory && !e.reparse) names.push_back(e.name);
        return names;
    };
    return fs;
}

SteamHints GatherSteamHints(Env& env) {
    SteamHints h;
    h.saved = SteamChoice();
    h.launcher_dir = LauncherFolder();
    const wchar_t* const keys[][2] = {{L"0", L"Software\\Valve\\Steam"}, {L"1", L"SOFTWARE\\WOW6432Node\\Valve\\Steam"}, {L"1", L"SOFTWARE\\Valve\\Steam"}};
    for (const auto& k : keys)
        for (const wchar_t* name : {L"SteamPath", L"InstallPath"}) {
            std::wstring v;
            if (env.RegString(k[0][0] == L'1', k[1], name, v)) AddRoot(h.registry_roots, v);
        }
    h.drives = env.LogicalDrives();
    const bool wine = env.RunningUnderWine();
    std::wstring v;
    if (env.GetEnvVar(L"STEAM_COMPAT_CLIENT_INSTALL_PATH", v)) AddRoot(h.env_roots, wine ? UnixToWindowsPath(Utf8(v)) : v);
    if (env.GetEnvVar(L"USERPROFILE", v) && !wine) AddRoot(h.homes, v);
    if (wine) {
        const LocateFs fs = DiskLocateFs();
        if (env.GetEnvVar(L"HOME", v)) AddRoot(h.homes, UnixToWindowsPath(Utf8(v)));
        for (const wchar_t* base : {L"Z:\\home", L"Z:\\var\\home"})
            for (const std::wstring& name : fs.list_dirs(base)) AddRoot(h.homes, std::wstring(base) + L"\\" + name);
        AddRoot(h.homes, L"Z:\\root");
    }
    return h;
}

namespace {
std::wstring LowerPath(std::wstring p) {
    std::replace(p.begin(), p.end(), L'/', L'\\');
    while (p.size() > 3 && p.back() == L'\\') p.pop_back();
    for (wchar_t& c : p) c = static_cast<wchar_t>(std::towlower(c));
    return p;
}
// Volume and file index of a folder (the same folder gives the same pair however it was reached); false when unreadable.
bool FolderIdentity(const std::wstring& folder, std::uint64_t& volume, std::uint64_t& index) {
    HANDLE h = CreateFileW(folder.c_str(), 0, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING,
                           FILE_FLAG_BACKUP_SEMANTICS, nullptr);
    if (h == INVALID_HANDLE_VALUE) return false;
    BY_HANDLE_FILE_INFORMATION info{};
    const bool ok = GetFileInformationByHandle(h, &info) != 0;
    CloseHandle(h);
    if (!ok) return false;
    volume = info.dwVolumeSerialNumber;
    index = (static_cast<std::uint64_t>(info.nFileIndexHigh) << 32) | info.nFileIndexLow;
    return true;
}
}  // namespace

bool SameFolderOnDisk(const std::wstring& a, const std::wstring& b) {
    const std::wstring la = LowerPath(a), lb = LowerPath(b);
    if (la == lb) return true;
    std::uint64_t va = 0, ia = 0, vb = 0, ib = 0;
    if (FolderIdentity(a, va, ia) && FolderIdentity(b, vb, ib) && (ia != 0 || ib != 0)) return va == vb && ia == ib;
    // No file index (some layers): Fedora-style \var\home is the same place as \home.
    auto strip = [](std::wstring p) {
        const std::size_t at = p.find(L":\\var\\home\\");
        if (at != std::wstring::npos) p.erase(at + 1, 4);
        return p;
    };
    return strip(la) == strip(lb);
}

std::vector<std::wstring> DistinctFolders(const std::vector<std::wstring>& folders) {
    std::vector<std::wstring> out;
    for (const std::wstring& f : folders) {
        bool seen = false;
        for (const std::wstring& o : out)
            if (SameFolderOnDisk(o, f)) seen = true;
        if (!seen) out.push_back(f);
    }
    return out;
}

std::vector<SteamPlace> FindSteamPlaces(Env& env) {
    std::vector<SteamPlace> out;
    for (const SteamPlace& p : LocateSteamRoots(GatherSteamHints(env), DiskLocateFs())) {
        bool seen = false;
        for (const SteamPlace& o : out)
            if (SameFolderOnDisk(o.path, p.path)) seen = true;
        if (!seen) out.push_back(p);
    }
    return out;
}

std::vector<std::wstring> FindMgsvFolders(Env& env) {
    return DistinctFolders(LocateMgsvFolders(GatherSteamHints(env), DiskLocateFs()));
}

std::uint32_t LocatedSteamUser(Env& env) {
    Context& c = Ctx();
    const std::int64_t now = env.NowMs();
    {
        std::lock_guard<std::mutex> g(c.lock);
        if (now - c.user_at_ms < 5000 && c.user_at_ms >= 0) return c.user;
    }
    std::uint32_t user = 0;
    const LocateFs fs = DiskLocateFs();
    for (const SteamPlace& p : LocateSteamRoots(GatherSteamHints(env), fs)) {
        std::string text;
        if (!fs.read_text(p.path + L"\\config\\loginusers.vdf", text)) continue;
        user = SteamMostRecentAccount(text);
        if (user) break;
    }
    if (!user) {
        // loginusers.vdf says nothing (or cannot be read): the one account folder in userdata that holds MGSV saves, or
        // the only account folder there is.
        for (const SteamPlace& p : LocateSteamRoots(GatherSteamHints(env), fs)) {
            std::vector<std::uint32_t> all, with_saves;
            for (const std::wstring& name : fs.list_dirs(p.path + L"\\userdata")) {
                if (name.empty() || name.size() > 10 || !std::all_of(name.begin(), name.end(), [](wchar_t ch) { return ch >= L'0' && ch <= L'9'; })) continue;
                const std::uint64_t id = std::stoull(name);
                if (id == 0 || id > 0xFFFFFFFFull) continue;
                all.push_back(static_cast<std::uint32_t>(id));
                if (fs.is_dir(p.path + L"\\userdata\\" + name + L"\\287700\\local")) with_saves.push_back(static_cast<std::uint32_t>(id));
            }
            if (with_saves.size() == 1) user = with_saves.front();
            else if (with_saves.empty() && all.size() == 1) user = all.front();
            if (user) break;
        }
    }
    std::lock_guard<std::mutex> g(c.lock);
    c.user = user;
    c.user_at_ms = now;
    return user;
}

SearchResult SearchThisPc(Env& env, const std::atomic<bool>& cancel, const std::function<void(const std::wstring&)>& progress) {
    const LocateFs fs = DiskLocateFs();
    const SteamHints hints = GatherSteamHints(env);
    const std::wstring unix_root = env.RunningUnderWine() ? L"Z:\\" : L"";
    std::vector<std::wstring> starts;
    if (!unix_root.empty()) {
        starts = SearchStartFolders(hints, unix_root, fs);
    } else {
        for (const std::wstring& h : hints.homes)
            if (IsDir(h)) starts.push_back(h);
        for (const std::wstring& d : hints.drives) starts.push_back(d);
    }
    const std::int64_t begin = env.NowMs();
    SearchLimits limits;
    SearchResult r = SearchForSteam(starts, fs, limits, cancel, progress, [&]() { return env.NowMs() - begin > 90000; });
    r.steam_roots = DistinctFolders(r.steam_roots);
    r.game_folders = DistinctFolders(r.game_folders);
    return r;
}

}  // namespace ddt::core
