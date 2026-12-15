// Cases for native/launcher/core/core_steam_locate: finding Steam and MGSV on a fake disk.
// Included by tests/ddt_core_tests.cpp (Windows, CI) and by tests/steam_locate_host.cpp
// (any compiler, same cases). The includer defines CHECK(expr) and CHECK_EQ(a, b) (std::string arguments).
#pragma once
#include <algorithm>
#include <atomic>
#include <map>
#include <set>
#include <string>
#include <vector>

#include "core_steam_locate.hpp"

namespace steam_locate_cases {

using namespace ddt::core;

// A disk made of folders and text files. Names compare ignoring ASCII case; separators are '\'.
class FakeDisk {
public:
    void Dir(const std::wstring& path) { AddDirs(Norm(path)); }
    void File(const std::wstring& path, const std::string& text = "x") {
        const std::wstring n = Norm(path);
        const std::size_t cut = n.rfind(L'\\');
        if (cut != std::wstring::npos) AddDirs(n.substr(0, cut));
        files_[n] = text;
    }
    LocateFs Fs() {
        LocateFs fs;
        fs.is_dir = [this](const std::wstring& p) { return dirs_.count(Norm(p)) != 0; };
        fs.is_file = [this](const std::wstring& p) { return files_.count(Norm(p)) != 0; };
        fs.read_text = [this](const std::wstring& p, std::string& out) {
            auto it = files_.find(Norm(p));
            if (it == files_.end()) return false;
            out = it->second;
            return true;
        };
        fs.list_dirs = [this](const std::wstring& p) {
            ++lists;
            std::vector<std::wstring> names;
            const std::wstring base = Norm(p);
            const std::wstring prefix = base.empty() || base.back() == L'\\' ? base : base + L"\\";
            for (const std::wstring& d : dirs_) {
                if (d.size() <= prefix.size() || d.compare(0, prefix.size(), prefix) != 0) continue;
                const std::wstring rest = d.substr(prefix.size());
                if (rest.find(L'\\') == std::wstring::npos) names.push_back(original_[d]);
            }
            return names;
        };
        return fs;
    }
    std::size_t lists = 0;

private:
    static std::wstring Norm(std::wstring p) {
        for (wchar_t& c : p) {
            if (c == L'/') c = L'\\';
            if (c >= L'A' && c <= L'Z') c = static_cast<wchar_t>(c - L'A' + L'a');
        }
        while (p.size() > 3 && p.back() == L'\\') p.pop_back();
        return p;
    }
    void AddDirs(const std::wstring& n) {
        // Remember the spelling of the last name for list_dirs (tests use consistent spelling).
        std::wstring cur;
        std::size_t start = 0;
        while (start <= n.size()) {
            const std::size_t next = n.find(L'\\', start);
            const std::wstring part = n.substr(start, next == std::wstring::npos ? std::wstring::npos : next - start);
            cur = cur.empty() ? part : cur + L"\\" + part;
            dirs_.insert(cur);
            original_[cur] = part;
            if (next == std::wstring::npos) break;
            start = next + 1;
        }
    }
    std::set<std::wstring> dirs_;
    std::map<std::wstring, std::string> files_;
    std::map<std::wstring, std::wstring> original_;   // folder (normalised) -> its own name, lower case
};

inline bool Contains(const std::vector<std::wstring>& list, const std::wstring& item) {
    for (const std::wstring& e : list) {
        std::wstring a = e, b = item;
        for (wchar_t& c : a) if (c >= L'A' && c <= L'Z') c = static_cast<wchar_t>(c - L'A' + L'a');
        for (wchar_t& c : b) if (c >= L'A' && c <= L'Z') c = static_cast<wchar_t>(c - L'A' + L'a');
        if (a == b) return true;
    }
    return false;
}
inline bool Contains(const std::vector<SteamPlace>& list, const std::wstring& item, std::string* how = nullptr) {
    std::vector<std::wstring> paths;
    for (const SteamPlace& p : list) paths.push_back(p.path);
    if (!Contains(paths, item)) return false;
    if (how)
        for (const SteamPlace& p : list)
            if (Contains(std::vector<std::wstring>{p.path}, item)) *how = p.how;
    return true;
}

// A Steam folder with a userdata folder, the MGSV game folder with its exe, and the app manifest.
inline void AddSteam(FakeDisk& d, const std::wstring& root, const std::string& installdir = "MGS_TPP") {
    d.Dir(root + L"\\userdata\\39734273");
    d.File(root + L"\\steamapps\\appmanifest_287700.acf", "\"AppState\"\n{\n\t\"installdir\"\t\t\"" + installdir + "\"\n}\n");
    d.File(root + L"\\steamapps\\common\\" + std::wstring(installdir.begin(), installdir.end()) + L"\\mgsvtpp.exe");
}

inline void TestSteamLocate() {
    // ---- Linux and Windows spellings ----
    CHECK(UnixToWindowsPath("/home/forge/.steam/steam") == L"Z:\\home\\forge\\.steam\\steam");
    CHECK(UnixToWindowsPath("/") == L"Z:\\");
    CHECK(UnixToWindowsPath("/mnt/games/SteamLibrary/") == L"Z:\\mnt\\games\\SteamLibrary");
    CHECK(UnixToWindowsPath("relative/path").empty() && UnixToWindowsPath("").empty() && UnixToWindowsPath("C:\\x").empty());
    CHECK_EQ(WindowsToUnixPath(L"Z:\\var\\home\\forge\\Steam"), "/var/home/forge/Steam");
    CHECK_EQ(WindowsToUnixPath(L"z:\\"), "/");
    CHECK(WindowsToUnixPath(L"C:\\Games").empty() && WindowsToUnixPath(L"").empty());

    // ---- the account Steam logged in last ----
    const std::string users =
        "\"users\"\n{\n\t\"76561197960265729\"\n\t{\n\t\t\"AccountName\"\t\t\"old\"\n\t\t\"MostRecent\"\t\t\"0\"\n\t}\n"
        "\t\"76561198000000001\"\n\t{\n\t\t\"AccountName\"\t\t\"new\"\n\t\t\"MostRecent\"\t\t\"1\"\n\t}\n}\n";
    CHECK(SteamMostRecentAccount(users) == 39734273u);
    CHECK(SteamMostRecentAccount("\"users\"\n{\n}\n") == 0u && SteamMostRecentAccount("") == 0u);

    // ---- what a folder is ----
    {
        FakeDisk d;
        AddSteam(d, L"Z:\\home\\forge\\.local\\share\\Steam");
        d.Dir(L"Z:\\mnt\\lib\\SteamLibrary\\steamapps");
        d.Dir(L"Z:\\empty");
        const LocateFs fs = d.Fs();
        CHECK(IsSteamRoot(L"Z:\\home\\forge\\.local\\share\\Steam", fs));
        CHECK(!IsSteamRoot(L"Z:\\mnt\\lib\\SteamLibrary", fs));
        CHECK(IsSteamLibrary(L"Z:\\mnt\\lib\\SteamLibrary", fs));
        CHECK(IsMgsvFolder(L"Z:\\home\\forge\\.local\\share\\Steam\\steamapps\\common\\MGS_TPP", fs));
        CHECK(ClassifyFolder(L"Z:\\home\\forge\\.local\\share\\Steam", fs) == FolderKind::steam_root);
        CHECK(ClassifyFolder(L"Z:\\mnt\\lib\\SteamLibrary", fs) == FolderKind::library);
        CHECK(ClassifyFolder(L"Z:\\home\\forge\\.local\\share\\Steam\\steamapps\\common\\MGS_TPP", fs) == FolderKind::game_folder);
        CHECK(ClassifyFolder(L"Z:\\empty", fs) == FolderKind::unknown && ClassifyFolder(L"Z:\\missing", fs) == FolderKind::unknown);
    }

    // ---- the launcher sits in the game folder and the registry says nothing (the Proton case) ----
    {
        FakeDisk d;
        const std::wstring root = L"Z:\\var\\home\\forge\\.local\\share\\Steam";
        const std::wstring game = root + L"\\steamapps\\common\\MGS_TPP";
        AddSteam(d, root);
        SteamHints h;
        h.launcher_dir = game;
        const auto roots = LocateSteamRoots(h, d.Fs());
        std::string how;
        CHECK(roots.size() == 1 && Contains(roots, root, &how) && how.find("next to the game") != std::string::npos);
        const auto games = LocateMgsvFolders(h, d.Fs());
        CHECK(games.size() == 1 && Contains(games, game));
    }

    // ---- usual Linux places in a home folder, and Flatpak ----
    {
        FakeDisk d;
        AddSteam(d, L"Z:\\home\\deck\\.local\\share\\Steam");
        d.Dir(L"Z:\\home\\other\\.var\\app\\com.valvesoftware.Steam\\.local\\share\\Steam\\userdata");
        SteamHints h;
        h.homes = {L"Z:\\home\\deck", L"Z:\\home\\other", L"Z:\\home\\nobody"};
        const auto roots = LocateSteamRoots(h, d.Fs());
        CHECK(roots.size() == 2);
        CHECK(Contains(roots, L"Z:\\home\\deck\\.local\\share\\Steam"));
        CHECK(Contains(roots, L"Z:\\home\\other\\.var\\app\\com.valvesoftware.Steam\\.local\\share\\Steam"));
        CHECK(LocateMgsvFolders(h, d.Fs()).size() == 1);
    }

    // ---- a library on another disk named in Linux spelling; a custom install folder name ----
    {
        FakeDisk d;
        const std::wstring root = L"Z:\\home\\forge\\.steam\\steam";
        d.Dir(root + L"\\userdata\\39734273");
        d.File(root + L"\\steamapps\\libraryfolders.vdf",
               "\"libraryfolders\"\n{\n\t\"0\"\n\t{\n\t\t\"path\"\t\t\"/home/forge/.steam/steam\"\n\t}\n"
               "\t\"1\"\n\t{\n\t\t\"path\"\t\t\"/mnt/games/SteamLibrary\"\n\t}\n"
               "\t\"2\"\n\t{\n\t\t\"path\"\t\t\"/mnt/gone/SteamLibrary\"\n\t}\n}\n");
        AddSteam(d, L"Z:\\mnt\\games\\SteamLibrary", "MGSV");
        SteamHints h;
        h.registry_roots = {root};
        const auto libs = SteamLibraries(root, d.Fs());
        CHECK(libs.size() == 2 && Contains(libs, root) && Contains(libs, L"Z:\\mnt\\games\\SteamLibrary"));   // the missing disk is left out
        const auto games = LocateMgsvFolders(h, d.Fs());
        CHECK(games.size() == 1 && Contains(games, L"Z:\\mnt\\games\\SteamLibrary\\steamapps\\common\\MGSV"));
    }

    // ---- the player's choice comes first and any kind of folder works ----
    {
        FakeDisk d;
        AddSteam(d, L"Z:\\home\\a\\.local\\share\\Steam");
        AddSteam(d, L"Z:\\opt\\MySteam");
        SteamHints h;
        h.homes = {L"Z:\\home\\a"};
        h.saved = L"Z:\\opt\\MySteam";
        const auto roots = LocateSteamRoots(h, d.Fs());
        std::string how;
        CHECK(roots.size() == 2 && roots[0].path == L"Z:\\opt\\MySteam" && Contains(roots, L"Z:\\opt\\MySteam", &how) &&
              how.find("you chose") != std::string::npos);
        SteamHints g;
        g.saved = L"Z:\\opt\\MySteam\\steamapps\\common\\MGS_TPP";   // the player picked the game folder itself
        const auto games = LocateMgsvFolders(g, d.Fs());
        CHECK(games.size() == 1 && Contains(games, g.saved));
    }

    // ---- other drives and the registry ----
    {
        FakeDisk d;
        AddSteam(d, L"D:\\Steam");
        AddSteam(d, L"C:\\Program Files (x86)\\Steam");
        SteamHints h;
        h.drives = {L"C:\\", L"D:\\", L"E:\\"};
        h.registry_roots = {L"C:\\Program Files (x86)\\Steam"};
        const auto roots = LocateSteamRoots(h, d.Fs());
        CHECK(roots.size() == 2 && roots[0].path == L"C:\\Program Files (x86)\\Steam" && Contains(roots, L"D:\\Steam"));
    }

    // ---- nothing found: empty, no crash ----
    {
        FakeDisk d;
        SteamHints h;
        h.homes = {L"Z:\\home\\x"};
        h.drives = {L"C:\\"};
        CHECK(LocateSteamRoots(h, d.Fs()).empty() && LocateMgsvFolders(h, d.Fs()).empty());
    }

    // ---- Search this PC ----
    {
        FakeDisk d;
        AddSteam(d, L"Z:\\mnt\\disk2\\stuff\\deep\\Steam");
        d.Dir(L"Z:\\proc\\1\\fd");
        d.Dir(L"Z:\\home\\forge\\.cache\\huge\\Steam\\userdata");   // inside a skipped cache folder
        d.Dir(L"Z:\\mnt\\disk2\\stuff\\deep\\Steam\\steamapps\\common\\OtherGame\\data\\more\\Steam\\userdata");   // game data: not entered
        std::atomic<bool> cancel{false};
        std::string last;
        const SearchResult r = SearchForSteam({L"Z:\\mnt", L"Z:\\home", L"Z:\\proc"}, d.Fs(), SearchLimits{}, cancel,
                                               [&](const std::wstring& p) { last = std::string(p.begin(), p.end()); },
                                               [] { return false; });
        CHECK(r.steam_roots.size() == 1 && Contains(r.steam_roots, L"Z:\\mnt\\disk2\\stuff\\deep\\Steam"));
        CHECK(r.game_folders.size() == 1 && Contains(r.game_folders, L"Z:\\mnt\\disk2\\stuff\\deep\\Steam\\steamapps\\common\\MGS_TPP"));
        CHECK(!r.cancelled && !r.truncated && r.visited > 0 && !last.empty());

        // A library without a Steam root still yields its game folder.
        FakeDisk lib;
        lib.File(L"Z:\\run\\media\\forge\\SD\\SteamLibrary\\steamapps\\common\\MGS_TPP\\mgsvtpp.exe");
        const SearchResult lr = SearchForSteam({L"Z:\\run\\media"}, lib.Fs(), SearchLimits{}, cancel, nullptr, [] { return false; });
        CHECK(lr.game_folders.size() == 1 && lr.steam_roots.empty());

        // Cancel, time limit, depth and entry limits.
        std::atomic<bool> stop{true};
        const SearchResult c = SearchForSteam({L"Z:\\mnt"}, d.Fs(), SearchLimits{}, stop, nullptr, [] { return false; });
        CHECK(c.cancelled && c.steam_roots.empty());
        const SearchResult t = SearchForSteam({L"Z:\\mnt"}, d.Fs(), SearchLimits{}, cancel, nullptr, [] { return true; });
        CHECK(t.truncated && t.steam_roots.empty());
        SearchLimits shallow;
        shallow.max_depth = 2;
        const SearchResult s = SearchForSteam({L"Z:\\mnt"}, d.Fs(), shallow, cancel, nullptr, [] { return false; });
        CHECK(s.steam_roots.empty() && s.truncated);
        SearchLimits few;
        few.max_entries = 2;
        const SearchResult f = SearchForSteam({L"Z:\\mnt"}, d.Fs(), few, cancel, nullptr, [] { return false; });
        CHECK(f.truncated && f.steam_roots.empty());
    }

    // ---- where Search this PC starts ----
    {
        FakeDisk d;
        d.Dir(L"Z:\\mnt\\games");
        d.Dir(L"Z:\\media\\forge");
        d.Dir(L"Z:\\run\\media\\forge");
        d.Dir(L"Z:\\opt");
        d.Dir(L"Z:\\home\\forge");
        d.Dir(L"Z:\\var\\home\\forge");
        d.Dir(L"Z:\\proc\\1");
        d.Dir(L"C:\\");
        SteamHints h;
        h.homes = {L"Z:\\home\\forge", L"Z:\\var\\home\\forge"};
        h.drives = {L"C:\\", L"Z:\\"};
        const auto starts = SearchStartFolders(h, L"Z:\\", d.Fs());
        CHECK(Contains(starts, L"Z:\\home\\forge") && Contains(starts, L"Z:\\var\\home\\forge") && Contains(starts, L"Z:\\mnt") &&
              Contains(starts, L"Z:\\media") && Contains(starts, L"Z:\\run\\media") && Contains(starts, L"Z:\\opt") && Contains(starts, L"C:\\"));
        CHECK(!Contains(starts, L"Z:\\proc") && !Contains(starts, L"Z:\\"));
    }
}

}  // namespace steam_locate_cases
