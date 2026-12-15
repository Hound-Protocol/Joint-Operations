// Joint Operations launcher core: finding Steam and the MGSV game folder in places
// the Windows registry does not name (Wine, Proton, Bottles, Steam on another
// drive, a Steam Deck or desktop Linux). Read-only. This file has no Win32
// code: every file system question goes through LocateFs, so the tests run the
// same logic on a fake disk. core_steam_locate_win32.cpp builds the real one.
#pragma once
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <string>
#include <vector>

namespace ddt::core {

// The only things the search asks the disk. All paths use Windows spelling
// (Z:\home\me\.steam\steam under Wine).
struct LocateFs {
    std::function<bool(const std::wstring&)> is_dir;
    std::function<bool(const std::wstring&)> is_file;
    std::function<std::vector<std::wstring>(const std::wstring&)> list_dirs;   // names of the sub-folders (not paths)
    std::function<bool(const std::wstring&, std::string&)> read_text;           // whole small text file
};

// "/home/me/Steam" -> "Z:\home\me\Steam" (Wine maps the Linux root to Z:). "" when the text is not an absolute Linux path.
std::wstring UnixToWindowsPath(const std::string& unix_path);
// "Z:\home\me\Steam" -> "/home/me/Steam" for showing and copying. "" when the path is not on Z:.
std::string WindowsToUnixPath(const std::wstring& windows_path);
// The account id (SteamID64 minus the base) of the loginusers.vdf entry marked MostRecent; 0 when none.
std::uint32_t SteamMostRecentAccount(const std::string& loginusers_vdf);

// A folder found, and in a few plain words how.
struct SteamPlace {
    std::wstring path;
    std::string how;
};

struct SteamHints {
    std::wstring saved;                       // the folder the player chose (any of: Steam, library or game folder)
    std::wstring launcher_dir;                // where this program runs
    std::vector<std::wstring> registry_roots; // SteamPath / InstallPath from the registry (may be empty)
    std::vector<std::wstring> env_roots;      // Steam folders named by environment variables, already in Windows spelling
    std::vector<std::wstring> homes;          // home folders ("Z:\home\me"), already in Windows spelling
    std::vector<std::wstring> drives;         // "C:\", "D:\", ...
};

// Steam's own folder: has userdata, config\loginusers.vdf, steam.exe or steam.sh.
bool IsSteamRoot(const std::wstring& folder, const LocateFs& fs);
// A game library: has a steamapps folder.
bool IsSteamLibrary(const std::wstring& folder, const LocateFs& fs);
// Contains mgsvtpp.exe.
bool IsMgsvFolder(const std::wstring& folder, const LocateFs& fs);

enum class FolderKind { unknown, steam_root, library, game_folder };
// What a folder the player picked is. A Steam root that is also a library counts as steam_root.
FolderKind ClassifyFolder(const std::wstring& folder, const LocateFs& fs);

// Steam folders in the order they are trusted: the player's choice, the registry, the folder this program sits in,
// environment variables, the usual places in each home folder and on each drive. Only folders that look like Steam
// (IsSteamRoot) are returned; each once.
std::vector<SteamPlace> LocateSteamRoots(const SteamHints& hints, const LocateFs& fs);
// The root itself and every library libraryfolders.vdf names (Windows or Linux spelling), existing folders only.
std::vector<std::wstring> SteamLibraries(const std::wstring& root, const LocateFs& fs);
// MGSV folders in the given libraries (appmanifest installdir, else MGS_TPP).
std::vector<std::wstring> MgsvFoldersInLibraries(const std::vector<std::wstring>& libraries, const LocateFs& fs);
// Every MGSV folder these hints lead to, each once: the player's choice (when it is a game folder), the folder this
// program sits in (when it is one), the libraries of every Steam found and the library this program sits in.
std::vector<std::wstring> LocateMgsvFolders(const SteamHints& hints, const LocateFs& fs);

// ---- "Search this PC" -------------------------------------------------------------------
struct SearchLimits {
    int max_depth = 7;
    std::size_t max_entries = 300000;   // folders listed, then it stops and says so
};
struct SearchResult {
    std::vector<std::wstring> steam_roots;
    std::vector<std::wstring> game_folders;
    std::size_t visited = 0;
    bool cancelled = false;
    bool truncated = false;   // the limits ended it
};
// Walks `roots` breadth first, looking for Steam folders and MGSV folders. Skips folders that cannot hold them
// (system, cache, game data). `cancel` is checked between folders; `progress` gets the folder being listed now (may be
// empty); `out_of_time` returns true when the time limit passed.
SearchResult SearchForSteam(const std::vector<std::wstring>& roots, const LocateFs& fs, const SearchLimits& limits,
                            const std::atomic<bool>& cancel, const std::function<void(const std::wstring&)>& progress,
                            const std::function<bool()>& out_of_time);

// The places "Search this PC" starts from: home folders, /mnt, /media, /run/media, /opt and the Linux
// side of Z:, plus every drive. `unix_root` is "Z:\" under Wine.
std::vector<std::wstring> SearchStartFolders(const SteamHints& hints, const std::wstring& unix_root, const LocateFs& fs);

}  // namespace ddt::core
