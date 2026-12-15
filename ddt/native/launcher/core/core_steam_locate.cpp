// Joint Operations launcher core: finding Steam and the MGSV game folder (see core_steam_locate.hpp).
// No Win32 code here.
#include "core_steam_locate.hpp"

#include <algorithm>
#include <deque>

namespace ddt::core {

namespace {

constexpr std::uint64_t kSteamIdBase = 76561197960265728ull;

std::wstring Lower(std::wstring s) {
    for (wchar_t& c : s)
        if (c >= L'A' && c <= L'Z') c = static_cast<wchar_t>(c - L'A' + L'a');
    return s;
}

bool SameFolder(const std::wstring& a, const std::wstring& b) { return Lower(a) == Lower(b); }

bool AddUnique(std::vector<std::wstring>& list, const std::wstring& item) {
    for (const std::wstring& e : list)
        if (SameFolder(e, item)) return false;
    list.push_back(item);
    return true;
}

std::wstring Join(const std::wstring& a, const std::wstring& b) {
    if (a.empty()) return b;
    if (a.back() == L'\\' || a.back() == L'/') return a + b;
    return a + L"\\" + b;
}

std::wstring TrimEnd(std::wstring p) {
    while (p.size() > 3 && (p.back() == L'\\' || p.back() == L'/')) p.pop_back();
    return p;
}

// The folder above `p`; "" at a drive root or when there is none.
std::wstring Parent(const std::wstring& path) {
    const std::wstring p = TrimEnd(path);
    const std::size_t cut = p.find_last_of(L"\\/");
    if (cut == std::wstring::npos || cut == 0) return {};
    if (cut == 2 && p[1] == L':') return p.size() > 3 ? p.substr(0, 3) : std::wstring();
    return p.substr(0, cut);
}

std::wstring Leaf(const std::wstring& path) {
    const std::wstring p = TrimEnd(path);
    const std::size_t cut = p.find_last_of(L"\\/");
    return cut == std::wstring::npos ? p : p.substr(cut + 1);
}

// The library above a path inside "<library>\steamapps\...": the parent of the nearest ancestor named steamapps.
std::wstring LibraryAbove(const std::wstring& path) {
    for (std::wstring p = TrimEnd(path); !p.empty(); p = Parent(p))
        if (Lower(Leaf(p)) == L"steamapps") return Parent(p);
    return {};
}

void AppendUtf8(std::string& out, std::uint32_t cp) {
    if (cp < 0x80) {
        out.push_back(static_cast<char>(cp));
    } else if (cp < 0x800) {
        out.push_back(static_cast<char>(0xC0 | (cp >> 6)));
        out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
    } else if (cp < 0x10000) {
        out.push_back(static_cast<char>(0xE0 | (cp >> 12)));
        out.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
        out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
    } else {
        out.push_back(static_cast<char>(0xF0 | (cp >> 18)));
        out.push_back(static_cast<char>(0x80 | ((cp >> 12) & 0x3F)));
        out.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
        out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
    }
}

void AppendWide(std::wstring& out, std::uint32_t cp) {
    if constexpr (sizeof(wchar_t) == 2) {
        if (cp > 0xFFFF) {
            cp -= 0x10000;
            out.push_back(static_cast<wchar_t>(0xD800 + (cp >> 10)));
            out.push_back(static_cast<wchar_t>(0xDC00 + (cp & 0x3FF)));
            return;
        }
    }
    out.push_back(static_cast<wchar_t>(cp));
}

std::wstring DecodeUtf8(const std::string& s) {
    std::wstring out;
    for (std::size_t i = 0; i < s.size();) {
        const unsigned char c = static_cast<unsigned char>(s[i]);
        std::uint32_t cp = c;
        std::size_t n = 1;
        if (c >= 0xF0 && i + 3 < s.size()) {
            cp = ((c & 0x07u) << 18) | ((static_cast<unsigned char>(s[i + 1]) & 0x3Fu) << 12) | ((static_cast<unsigned char>(s[i + 2]) & 0x3Fu) << 6) |
                 (static_cast<unsigned char>(s[i + 3]) & 0x3Fu);
            n = 4;
        } else if (c >= 0xE0 && i + 2 < s.size()) {
            cp = ((c & 0x0Fu) << 12) | ((static_cast<unsigned char>(s[i + 1]) & 0x3Fu) << 6) | (static_cast<unsigned char>(s[i + 2]) & 0x3Fu);
            n = 3;
        } else if (c >= 0xC0 && i + 1 < s.size()) {
            cp = ((c & 0x1Fu) << 6) | (static_cast<unsigned char>(s[i + 1]) & 0x3Fu);
            n = 2;
        }
        AppendWide(out, cp);
        i += n;
    }
    return out;
}

std::string EncodeUtf8(const std::wstring& w) {
    std::string out;
    for (std::size_t i = 0; i < w.size(); ++i) {
        std::uint32_t cp = static_cast<std::uint32_t>(w[i]);
        if constexpr (sizeof(wchar_t) == 2) {
            if (cp >= 0xD800 && cp < 0xDC00 && i + 1 < w.size()) {
                const std::uint32_t lo = static_cast<std::uint32_t>(w[i + 1]);
                cp = 0x10000 + ((cp - 0xD800) << 10) + (lo - 0xDC00);
                ++i;
            }
        }
        AppendUtf8(out, cp);
    }
    return out;
}

// The quoted words of one vdf line.
std::vector<std::string> QuotedWords(const std::string& line) {
    std::vector<std::string> words;
    std::size_t i = 0;
    while (i < line.size()) {
        if (line[i] != '"') {
            ++i;
            continue;
        }
        std::string word;
        ++i;
        while (i < line.size() && line[i] != '"') {
            if (line[i] == '\\' && i + 1 < line.size()) ++i;
            word.push_back(line[i]);
            ++i;
        }
        words.push_back(word);
        ++i;
    }
    return words;
}

std::vector<std::string> Lines(const std::string& text) {
    std::vector<std::string> out;
    std::string cur;
    for (char c : text) {
        if (c == '\n') {
            out.push_back(cur);
            cur.clear();
        } else if (c != '\r') {
            cur.push_back(c);
        }
    }
    if (!cur.empty()) out.push_back(cur);
    return out;
}

bool AllDigits(const std::string& s) {
    if (s.empty()) return false;
    for (char c : s)
        if (c < '0' || c > '9') return false;
    return true;
}

// A library path from libraryfolders.vdf: Windows or Linux spelling.
std::wstring LibraryPathFromVdfValue(const std::string& value) {
    if (value.size() >= 3 && ((value[0] >= 'A' && value[0] <= 'Z') || (value[0] >= 'a' && value[0] <= 'z')) && value[1] == ':' &&
        (value[2] == '\\' || value[2] == '/')) {
        std::wstring w = DecodeUtf8(value);
        std::replace(w.begin(), w.end(), L'/', L'\\');
        return TrimEnd(w);
    }
    if (!value.empty() && value[0] == '/') return UnixToWindowsPath(value);
    return {};
}

std::string InstallDirFromManifest(const std::string& text) {
    for (const std::string& line : Lines(text)) {
        const std::vector<std::string> w = QuotedWords(line);
        if (w.size() >= 2 && w[0] == "installdir" && !w[1].empty() && w[1].find_first_of("\\/:*?<>|") == std::string::npos) return w[1];
    }
    return {};
}

const wchar_t* const kHomePlaces[] = {
    L".local\\share\\Steam",
    L".steam\\steam",
    L".steam\\root",
    L".steam\\debian-installation",
    L".var\\app\\com.valvesoftware.Steam\\.local\\share\\Steam",
    L".var\\app\\com.valvesoftware.Steam\\data\\Steam",
    L"snap\\steam\\common\\.local\\share\\Steam",
    L"Steam",
    L"Games\\Steam",
};
const wchar_t* const kDrivePlaces[] = {L"Program Files (x86)\\Steam", L"Program Files\\Steam", L"Steam", L"Games\\Steam"};

bool SkippedInSearch(const std::wstring& lower_name) {
    static const wchar_t* const names[] = {L"proc",     L"sys",       L"dev",           L"node_modules", L".cache",    L"cache",
                                           L".git",     L"$recycle.bin", L"system volume information", L"windows", L"winsxs",
                                           L"compatdata", L"shadercache", L"dosdevices", L"steamapps", L"lost+found", L"appdata",
                                           L"proton", L".thumbnails", L"trash", L".trash"};
    for (const wchar_t* n : names)
        if (lower_name == n) return true;
    return false;
}

}  // namespace

std::wstring UnixToWindowsPath(const std::string& unix_path) {
    if (unix_path.empty() || unix_path[0] != '/') return {};
    std::string p = unix_path;
    while (p.size() > 1 && p.back() == '/') p.pop_back();
    std::wstring w = DecodeUtf8(p);
    std::replace(w.begin(), w.end(), L'/', L'\\');
    return L"Z:" + w;
}

std::string WindowsToUnixPath(const std::wstring& windows_path) {
    if (windows_path.size() < 2 || (windows_path[0] != L'Z' && windows_path[0] != L'z') || windows_path[1] != L':') return {};
    std::wstring rest = windows_path.substr(2);
    if (!rest.empty() && rest[0] != L'\\' && rest[0] != L'/') return {};
    std::replace(rest.begin(), rest.end(), L'\\', L'/');
    while (rest.size() > 1 && rest.back() == L'/') rest.pop_back();
    return rest.empty() ? std::string("/") : EncodeUtf8(rest);
}

std::uint32_t SteamMostRecentAccount(const std::string& loginusers_vdf) {
    std::uint64_t current = 0;
    for (const std::string& line : Lines(loginusers_vdf)) {
        const std::vector<std::string> w = QuotedWords(line);
        if (w.size() == 1 && AllDigits(w[0]) && w[0].size() == 17) {
            current = std::stoull(w[0]);
        } else if (w.size() >= 2 && w[0] == "MostRecent" && w[1] == "1" && current > kSteamIdBase && current - kSteamIdBase <= 0xFFFFFFFFull) {
            return static_cast<std::uint32_t>(current - kSteamIdBase);
        }
    }
    return 0;
}

bool IsSteamRoot(const std::wstring& folder, const LocateFs& fs) {
    if (folder.empty() || !fs.is_dir(folder)) return false;
    return fs.is_dir(Join(folder, L"userdata")) || fs.is_file(Join(folder, L"config\\loginusers.vdf")) || fs.is_file(Join(folder, L"steam.exe")) ||
           fs.is_file(Join(folder, L"steam.sh"));
}

bool IsSteamLibrary(const std::wstring& folder, const LocateFs& fs) { return !folder.empty() && fs.is_dir(Join(folder, L"steamapps")); }

bool IsMgsvFolder(const std::wstring& folder, const LocateFs& fs) { return !folder.empty() && fs.is_file(Join(folder, L"mgsvtpp.exe")); }

FolderKind ClassifyFolder(const std::wstring& folder, const LocateFs& fs) {
    if (folder.empty() || !fs.is_dir(folder)) return FolderKind::unknown;
    if (IsMgsvFolder(folder, fs)) return FolderKind::game_folder;
    if (IsSteamRoot(folder, fs)) return FolderKind::steam_root;
    if (IsSteamLibrary(folder, fs)) return FolderKind::library;
    return FolderKind::unknown;
}

std::vector<SteamPlace> LocateSteamRoots(const SteamHints& hints, const LocateFs& fs) {
    std::vector<SteamPlace> out;
    auto add = [&](const std::wstring& folder, const char* how) {
        if (folder.empty() || !IsSteamRoot(folder, fs)) return;
        for (const SteamPlace& e : out)
            if (SameFolder(e.path, folder)) return;
        out.push_back({TrimEnd(folder), how});
    };
    if (!hints.saved.empty()) {
        add(hints.saved, "the folder you chose");
        const std::wstring lib = LibraryAbove(hints.saved);
        if (!lib.empty()) add(lib, "the folder you chose (Steam is above it)");
    }
    for (const std::wstring& r : hints.registry_roots) add(r, "the Windows registry");
    if (!hints.launcher_dir.empty()) add(LibraryAbove(hints.launcher_dir), "next to the game");
    for (const std::wstring& r : hints.env_roots) add(r, "Steam's own settings");
    for (const std::wstring& home : hints.homes)
        for (const wchar_t* place : kHomePlaces) add(Join(home, place), "the usual place in your home folder");
    for (const std::wstring& drive : hints.drives)
        for (const wchar_t* place : kDrivePlaces) add(Join(drive, place), "the usual place on a drive");
    return out;
}

std::vector<std::wstring> SteamLibraries(const std::wstring& root, const LocateFs& fs) {
    std::vector<std::wstring> libs;
    if (root.empty()) return libs;
    AddUnique(libs, TrimEnd(root));
    for (const wchar_t* vdf : {L"steamapps\\libraryfolders.vdf", L"config\\libraryfolders.vdf"}) {
        std::string text;
        if (!fs.read_text(Join(root, vdf), text)) continue;
        for (const std::string& line : Lines(text)) {
            const std::vector<std::string> w = QuotedWords(line);
            if (w.size() < 2) continue;
            if (w[0] != "path" && !AllDigits(w[0])) continue;
            const std::wstring lib = LibraryPathFromVdfValue(w[1]);
            if (!lib.empty() && fs.is_dir(lib)) AddUnique(libs, lib);
        }
    }
    return libs;
}

std::vector<std::wstring> MgsvFoldersInLibraries(const std::vector<std::wstring>& libraries, const LocateFs& fs) {
    std::vector<std::wstring> found;
    for (const std::wstring& lib : libraries) {
        std::string manifest;
        std::vector<std::string> names;
        if (fs.read_text(Join(lib, L"steamapps\\appmanifest_287700.acf"), manifest)) {
            const std::string dir = InstallDirFromManifest(manifest);
            if (!dir.empty()) names.push_back(dir);
        }
        names.push_back("MGS_TPP");
        for (const std::string& n : names) {
            const std::wstring game = Join(Join(lib, L"steamapps\\common"), DecodeUtf8(n));
            if (IsMgsvFolder(game, fs)) {
                AddUnique(found, game);
                break;
            }
        }
    }
    return found;
}

std::vector<std::wstring> LocateMgsvFolders(const SteamHints& hints, const LocateFs& fs) {
    std::vector<std::wstring> games, libraries;
    if (IsMgsvFolder(hints.saved, fs)) AddUnique(games, TrimEnd(hints.saved));
    if (IsMgsvFolder(hints.launcher_dir, fs)) AddUnique(games, TrimEnd(hints.launcher_dir));
    for (const SteamPlace& p : LocateSteamRoots(hints, fs))
        for (const std::wstring& lib : SteamLibraries(p.path, fs)) AddUnique(libraries, lib);
    for (const std::wstring* extra : {&hints.saved, &hints.launcher_dir}) {
        const std::wstring lib = LibraryAbove(*extra);
        if (!lib.empty() && IsSteamLibrary(lib, fs)) AddUnique(libraries, lib);
    }
    if (IsSteamLibrary(hints.saved, fs)) AddUnique(libraries, TrimEnd(hints.saved));
    for (const std::wstring& g : MgsvFoldersInLibraries(libraries, fs)) AddUnique(games, g);
    return games;
}

SearchResult SearchForSteam(const std::vector<std::wstring>& roots, const LocateFs& fs, const SearchLimits& limits,
                            const std::atomic<bool>& cancel, const std::function<void(const std::wstring&)>& progress,
                            const std::function<bool()>& out_of_time) {
    SearchResult result;
    struct Item {
        std::wstring path;
        int depth;
    };
    std::deque<Item> queue;
    for (const std::wstring& r : roots)
        if (!r.empty() && fs.is_dir(r)) queue.push_back({TrimEnd(r), 0});
    while (!queue.empty()) {
        if (cancel.load()) {
            result.cancelled = true;
            break;
        }
        if ((out_of_time && out_of_time()) || result.visited >= limits.max_entries) {
            result.truncated = true;
            break;
        }
        const Item item = queue.front();
        queue.pop_front();
        if (SkippedInSearch(Lower(Leaf(item.path)))) continue;
        ++result.visited;
        if (progress) progress(item.path);
        if (IsSteamRoot(item.path, fs)) AddUnique(result.steam_roots, item.path);
        if (IsSteamLibrary(item.path, fs))
            for (const std::wstring& g : MgsvFoldersInLibraries({item.path}, fs)) AddUnique(result.game_folders, g);
        if (item.depth >= limits.max_depth) {
            result.truncated = true;
            continue;
        }
        for (const std::wstring& name : fs.list_dirs(item.path))
            if (!SkippedInSearch(Lower(name))) queue.push_back({Join(item.path, name), item.depth + 1});
    }
    return result;
}

std::vector<std::wstring> SearchStartFolders(const SteamHints& hints, const std::wstring& unix_root, const LocateFs& fs) {
    std::vector<std::wstring> out;
    for (const std::wstring& home : hints.homes)
        if (fs.is_dir(home)) AddUnique(out, TrimEnd(home));
    for (const wchar_t* place : {L"mnt", L"media", L"run\\media", L"opt", L"var\\mnt"}) {
        const std::wstring p = Join(unix_root, place);
        if (fs.is_dir(p)) AddUnique(out, p);
    }
    for (const std::wstring& drive : hints.drives) {
        if (SameFolder(TrimEnd(drive), TrimEnd(unix_root))) continue;
        if (fs.is_dir(drive)) AddUnique(out, drive);
    }
    return out;
}

}  // namespace ddt::core
