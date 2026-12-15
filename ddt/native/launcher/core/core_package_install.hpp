// Joint Operations launcher core: "Install into my game folder". The launcher runs from the folder the zip was
// extracted to, finds the MGSV folder and copies the package's own files into it (the launcher, dinput8.dll and the
// mgs-coop licence and package files), each checked against mgs-coop\package.json. Nothing of the game is touched,
// a file of another mod is never replaced, and a failed copy is undone.
#pragma once
#include <string>

#include "core_env.hpp"

namespace ddt::core {

// Whether the package in `source_dir` can be installed into `game_dir` now. "" problem when it can; otherwise one
// plain sentence. Reads and hashes files (a moment): not for every frame.
bool CheckInstallHere(Env& env, const std::wstring& source_dir, const std::wstring& game_dir, std::string& problem);

// Copies the package files into `game_dir` (the checks of CheckInstallHere first). On failure everything it changed is
// put back and `message` says why. On success `message` says what was done.
bool InstallPackageInto(Env& env, const std::wstring& source_dir, const std::wstring& game_dir, std::string& message);

// Starts the installed copy of the launcher from the game folder.
bool StartInstalledCopy(Env& env, const std::wstring& game_dir, std::string& message);

}  // namespace ddt::core
