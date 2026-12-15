// Joint Operations launcher core: the real-disk side of the Steam / game folder search.
#include "core_steam_env.hpp"

#include <algorithm>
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

std::vector<SteamPlace> FindSteamPlaces(Env& env) { return LocateSteamRoots(GatherSteamHints(env), DiskLocateFs()); }

std::vector<std::wstring> FindMgsvFolders(Env& env) { return LocateMgsvFolders(GatherSteamHints(env), DiskLocateFs()); }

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
    return SearchForSteam(starts, fs, limits, cancel, progress, [&]() { return env.NowMs() - begin > 90000; });
}

}  // namespace ddt::core
