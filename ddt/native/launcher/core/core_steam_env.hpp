// Joint Operations launcher core: the real-disk side of the Steam / game folder search
// (core_steam_locate.hpp). Read-only; nothing here writes anywhere.
#pragma once
#include <atomic>
#include <functional>
#include <string>
#include <vector>

#include "core_env.hpp"
#include "core_steam_locate.hpp"

namespace ddt::core {

// Process-wide choices the search starts from (the player's chosen folder, where this program runs). Thread safe.
void SetSteamChoice(const std::wstring& folder);   // "" = none
std::wstring SteamChoice();
void SetLauncherFolder(const std::wstring& folder);
std::wstring LauncherFolder();

// True when both paths are the same folder on the disk, whatever their spelling (Z:\home\me and Z:\var\home\me on
// Fedora-style systems, links, upper and lower case). The first of two equal folders is the one kept by DistinctFolders.
bool SameFolderOnDisk(const std::wstring& a, const std::wstring& b);
std::vector<std::wstring> DistinctFolders(const std::vector<std::wstring>& folders);

// LocateFs on the real disk. Reparse points and links are not entered by list_dirs.
LocateFs DiskLocateFs();
// The registry, environment, home folders and drives of this PC as search hints. The Linux side of the disk (Z:) is
// only looked at under Wine.
SteamHints GatherSteamHints(Env& env);

// Steam folders this PC leads to (registry first, then every other place), and the MGSV folders in them.
std::vector<SteamPlace> FindSteamPlaces(Env& env);
std::vector<std::wstring> FindMgsvFolders(Env& env);

// The account Steam logged in last when the registry does not say (loginusers.vdf MostRecent in the located Steam
// folder); 0 when unknown. Cached for a few seconds: callers may ask every frame.
std::uint32_t LocatedSteamUser(Env& env);

// "Search this PC": a bounded walk (about a minute at most) through home folders, mounted disks and drives.
SearchResult SearchThisPc(Env& env, const std::atomic<bool>& cancel, const std::function<void(const std::wstring&)>& progress);

}  // namespace ddt::core
