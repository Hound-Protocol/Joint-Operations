// Joint Operations launcher core: "Install into my game folder" (see core_package_install.hpp).
#include "core_package_install.hpp"

#include <algorithm>

#include "core_install.hpp"
#include "core_json.hpp"
#include "core_log.hpp"
#include "core_paths.hpp"
#include "core_session.hpp"
#include "core_util.hpp"

namespace ddt::core {

namespace {

struct Row {
    std::string target;        // as in package.json ("mgs-coop/README.txt")
    std::wstring relative;     // the same with '\'
    std::string sha256;        // upper case
    bool is_launcher = false;  // the launcher exe: its hash is not held against the manifest (an update may have replaced it)
};

#ifdef DDT_LINUX_NATIVE
constexpr char kLauncherName[] = "jo-launcher";   // the native Linux launcher (the Windows exe name stays the same on Windows)
#else
constexpr char kLauncherName[] = "DiamondDogsTogether.exe";
#endif

// A package row's target: a plain relative path with letters, digits and a few signs; only the launcher, the loader or
// something below mgs-coop.
bool SafeTarget(const std::string& t) {
    if (t.empty() || t.size() > 120 || t.front() == '/' || t.back() == '/') return false;
    std::size_t start = 0;
    while (start <= t.size()) {
        const std::size_t end = t.find('/', start);
        const std::string seg = t.substr(start, end == std::string::npos ? std::string::npos : end - start);
        if (seg.empty() || seg == "." || seg == "..") return false;
        for (char c : seg) {
            const bool ok = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '.' || c == '_' || c == '-' || c == ' ';
            if (!ok) return false;
        }
        if (end == std::string::npos) break;
        start = end + 1;
    }
    return t == "dinput8.dll" || t == kLauncherName || StartsWith(t, "mgs-coop/");
}

// The files to copy, from the package.json in the source folder; false with a sentence when it is missing or damaged.
bool ReadRows(const std::wstring& source_dir, std::vector<Row>& rows, std::string& problem) {
    const InstancePaths src = GetInstancePaths(source_dir);
    const PackageInfo package = ReadPackage(src);
    if (!package.ok) {
        problem = package.problem.empty() ? "This folder does not hold the complete Joint Operations download." : package.problem;
        return false;
    }
    std::string text;
    json::Value v;
    if (!ReadTextShared(src.package_json, text, 1u << 20) || !json::Parse(text, v) || !v.is_object() || !v.Find("files")) {
        problem = "mgs-coop\\package.json is missing or damaged. Extract the whole Joint Operations zip again.";
        return false;
    }
    rows.clear();
    for (const json::Value& r : v.Find("files")->Elements()) {
        const std::string target = r.Str("target");
        if (EndsWith(LowerAscii(target), ".dat")) continue;   // the runtime archive is built on this PC by the setup
        if (!SafeTarget(target)) {
            problem = "mgs-coop\\package.json names a file that cannot be installed (" + target + "). Download Joint Operations again.";
            return false;
        }
        Row row;
        row.target = target;
        row.relative = Wide(target);
        std::replace(row.relative.begin(), row.relative.end(), L'/', L'\\');
        row.sha256 = UpperAscii(r.Str("sha256"));
        row.is_launcher = target == kLauncherName;
        if (!row.is_launcher && !IsHexText(row.sha256, 64)) {
            problem = "mgs-coop\\package.json has no checksum for " + target + ". Download Joint Operations again.";
            return false;
        }
        rows.push_back(row);
    }
    const bool has_loader = std::any_of(rows.begin(), rows.end(), [](const Row& r) { return r.target == "dinput8.dll"; });
    const bool has_launcher = std::any_of(rows.begin(), rows.end(), [](const Row& r) { return r.is_launcher; });
    if (!has_loader || !has_launcher) {
        problem = "mgs-coop\\package.json does not list the launcher and the loader. Download Joint Operations again.";
        return false;
    }
    return true;
}

}  // namespace

bool CheckInstallHere(Env& env, const std::wstring& source_dir, const std::wstring& game_dir, std::string& problem) {
    problem.clear();
    const InstancePaths src = GetInstancePaths(source_dir);
    const InstancePaths dst = GetInstancePaths(game_dir);
    if (IEquals(src.game, dst.game)) {
        problem = "This copy is already in the game folder.";
        return false;
    }
    std::vector<Row> rows;
    if (!ReadRows(source_dir, rows, problem)) return false;
    for (const Row& r : rows)
        if (!IsFile(JoinPath2(src.game, r.relative))) {
            problem = "The download is incomplete: " + r.target + " is missing next to this program. Keep the whole extracted folder together.";
            return false;
        }
    if (!IsFile(dst.exe)) {
        problem = "mgsvtpp.exe is not in " + Utf8(dst.game) + ", so it is not the MGSV game folder.";
        return false;
    }
    const std::string path_problem = GamePathProblem(dst.game);
    if (!path_problem.empty()) {
        problem = path_problem;
        return false;
    }
    if (IsDir(dst.mod) && HasReparsePoint(dst.mod, dst.game)) {
        problem = "The mgs-coop folder in the game folder is a link; that is not supported.";
        return false;
    }
    if (AnyGameRunningIn(env, dst.game)) {
        problem = "Metal Gear Solid V is running from that folder. Close it first, then try again.";
        return false;
    }
    if (PlaySessionLive(env, dst)) {
        problem = "Co-op is still on for a game started from that folder. Quit MGSV first, then try again.";
        return false;
    }
    if (IsFile(dst.loader)) {
        std::string have, want;
        for (const Row& r : rows)
            if (r.target == "dinput8.dll") want = r.sha256;
        const bool same = Sha256FileHex(dst.loader, have) && have == want;
        // A loader that is not this package's must come from an earlier Joint Operations install (its package.json says so).
        std::string text;
        json::Value v;
        const bool ours_before = ReadTextShared(dst.package_json, text, 1u << 20) && json::Parse(text, v) && v.is_object() &&
                                 v.Str("product") == kPackageProduct;
        if (!same && !ours_before) {
            problem = "The game folder already has a dinput8.dll that belongs to another mod. Joint Operations does not replace it. "
                      "Remove that mod's file yourself if you want to use Joint Operations.";
            return false;
        }
    }
    return true;
}

bool InstallPackageInto(Env& env, const std::wstring& source_dir, const std::wstring& game_dir, std::string& message) {
    message.clear();
    std::string problem;
    if (!CheckInstallHere(env, source_dir, game_dir, problem)) {
        message = problem;
        return false;
    }
    std::vector<Row> rows;
    if (!ReadRows(source_dir, rows, problem)) {
        message = problem;
        return false;
    }
    const InstancePaths src = GetInstancePaths(source_dir);
    const InstancePaths dst = GetInstancePaths(game_dir);
    // The files that are not the launcher are checked against package.json before anything is copied.
    for (const Row& r : rows) {
        if (r.is_launcher) continue;
        std::string have;
        if (!Sha256FileHex(JoinPath2(src.game, r.relative), have) || have != r.sha256) {
            message = "The download is damaged: " + Utf8(LeafOf(r.relative)) + " is not the file the package describes. Download Joint Operations again.";
            return false;
        }
    }
    // mgs-coop files first, the loader next, the launcher last, package.json the very last (it marks a complete install).
    std::stable_sort(rows.begin(), rows.end(), [](const Row& a, const Row& b) {
        auto rank = [](const Row& r) { return r.is_launcher ? 2 : r.target == "dinput8.dll" ? 1 : 0; };
        return rank(a) < rank(b);
    });
    struct Done {
        std::wstring dest, aside;   // aside: where the file that was there is kept until the end
    };
    std::vector<Done> done;
    auto undo = [&]() {
        for (auto it = done.rbegin(); it != done.rend(); ++it) {
            DeleteFileChecked(it->dest);
            std::string ignored;
            if (!it->aside.empty()) MovePath(it->aside, it->dest, ignored);
        }
        done.clear();
    };
    auto put = [&](const std::wstring& from, const std::wstring& to, const std::string& label) {
        std::string error;
        std::string want;
        if (!Sha256FileHex(from, want)) {
            message = "Could not read " + label + " from the download.";
            return false;
        }
        if (!CreateDirectories(ParentOf(to))) {
            message = "Could not create the folder for " + label + ".";
            return false;
        }
        Done d;
        d.dest = to;
        if (PathExists(to)) {
            d.aside = UniquePath(to, L".before-install");
            if (!MovePath(to, d.aside, error)) {
                message = "Could not replace " + label + " in the game folder (" + error + "). Close programs that use it, then try again.";
                return false;
            }
        }
        done.push_back(d);
        if (!CopyFileChecked(from, to, false, error)) {
            message = "Could not copy " + label + " into the game folder (" + error + ").";
            return false;
        }
        std::string have;
        if (!Sha256FileHex(to, have) || have != want) {
            message = "The copy of " + label + " does not match the original. Nothing was changed.";
            return false;
        }
        return true;
    };
    for (const Row& r : rows)
        if (!put(JoinPath2(src.game, r.relative), JoinPath2(dst.game, r.relative), r.target)) {
            undo();
            return false;
        }
    if (!put(src.package_json, dst.package_json, "package.json")) {
        undo();
        return false;
    }
    // Complete: the files that were replaced are not needed any more.
    for (const Done& d : done)
        if (!d.aside.empty()) DeleteFileChecked(d.aside);
    LauncherLog(env, dst, "install_here=ok; files=" + std::to_string(done.size()));
    message = "Joint Operations is now in your game folder.";
    return true;
}

bool StartInstalledCopy(Env& env, const std::wstring& game_dir, std::string& message) {
    message.clear();
    const std::wstring exe = JoinPath2(FullPath(game_dir), Wide(kLauncherName));
    if (!IsFile(exe)) {
        message = "The installed copy was not found in the game folder.";
        return false;
    }
    if (!env.StartProgram(exe, FullPath(game_dir))) {
        message = "The installed copy could not be started. Open it from the game folder yourself.";
        return false;
    }
    return true;
}

}  // namespace ddt::core
