// SPDX-License-Identifier: GPL-3.0-or-later
// Joint Operations launcher core, native Linux build: the real Env (processes, clock, shell, clipboard, folders).
// Paths are given to the core in the "Z:\home\me" form the shim understands (linux/compat/windows.h); the core's
// Wine-ready Steam search then works on a native Linux PC as it is: Z:\ is the Linux root.
#include <windows.h>

#include <dirent.h>
#include <fcntl.h>
#include <pwd.h>
#include <signal.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

#include <SDL2/SDL.h>

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <fstream>
#include <sstream>
#include <thread>

#include "core_env.hpp"

namespace ddt::core {

namespace {

std::string ToUnixPath(const std::wstring& w) {
    std::string s = Utf8(w);
    if (s.size() >= 2 && std::isalpha(static_cast<unsigned char>(s[0])) && s[1] == ':') s.erase(0, 2);
    for (char& c : s)
        if (c == '\\') c = '/';
    return s.empty() ? std::string("/") : s;
}
std::wstring ToWindowsPath(const std::string& unix_path) {
    std::wstring w = Wide(unix_path);
    for (wchar_t& c : w)
        if (c == L'/') c = L'\\';
    if (!w.empty() && w[0] == L'\\') w.insert(0, L"Z:");
    return w;
}

std::string ReadFileText(const std::string& path, std::size_t max = 1 << 16) {
    std::ifstream in(path, std::ios::binary);
    std::string out(max, '\0');
    in.read(out.data(), static_cast<std::streamsize>(max));
    out.resize(static_cast<std::size_t>(in.gcount()));
    return out;
}

// Starts a program, detached, and reaps it in the background so no zombie is left. Returns its pid (0 when it cannot start).
std::uint32_t Spawn(const std::vector<std::string>& args, const std::string& cwd) {
    if (args.empty()) return 0;
    std::vector<std::string> a = args;
    std::vector<char*> argv;
    for (std::string& s : a) argv.push_back(s.data());
    argv.push_back(nullptr);
    int ok[2];
    if (::pipe(ok) != 0) return 0;
    ::fcntl(ok[1], F_SETFD, FD_CLOEXEC);   // closes when the exec succeeds
    const pid_t pid = ::fork();
    if (pid < 0) {
        ::close(ok[0]);
        ::close(ok[1]);
        return 0;
    }
    if (pid == 0) {
        ::close(ok[0]);
        ::setsid();
        if (!cwd.empty() && ::chdir(cwd.c_str()) != 0) _exit(126);
        const int null = ::open("/dev/null", O_RDWR);
        if (null >= 0) { ::dup2(null, 0); ::dup2(null, 1); ::dup2(null, 2); }
        ::execvp(argv[0], argv.data());
        const char fail = 1;
        if (::write(ok[1], &fail, 1) < 0) {}
        _exit(127);
    }
    ::close(ok[1]);
    char flag = 0;
    const ssize_t got = ::read(ok[0], &flag, 1);   // 0 = exec worked
    ::close(ok[0]);
    std::thread([pid] { int st = 0; ::waitpid(pid, &st, 0); }).detach();
    return got > 0 ? 0 : static_cast<std::uint32_t>(pid);
}

bool OnPath(const char* name) {
    const char* path = std::getenv("PATH");
    if (!path) return false;
    std::stringstream ss(path);
    std::string dir;
    while (std::getline(ss, dir, ':')) {
        if (dir.empty()) continue;
        if (::access((dir + "/" + name).c_str(), X_OK) == 0) return true;
    }
    return false;
}

// The process start in UTC ms: boot time plus the start tick in /proc/<pid>/stat.
bool StartOf(std::uint32_t pid, std::int64_t& start_ms, bool& zombie) {
    const std::string stat = ReadFileText("/proc/" + std::to_string(pid) + "/stat");
    const std::size_t close = stat.rfind(')');
    if (close == std::string::npos || close + 2 >= stat.size()) return false;
    std::istringstream rest(stat.substr(close + 2));   // state ppid pgrp session tty tpgid flags minflt cminflt majflt cmajflt utime stime cutime cstime priority nice threads itrealvalue starttime
    std::string state;
    rest >> state;
    zombie = state == "Z" || state == "X";
    std::string skip;
    for (int i = 0; i < 18; ++i) rest >> skip;
    unsigned long long ticks = 0;
    rest >> ticks;
    std::int64_t boot = 0;
    std::istringstream sys(ReadFileText("/proc/stat"));
    for (std::string line; std::getline(sys, line);)
        if (line.rfind("btime ", 0) == 0) boot = std::strtoll(line.c_str() + 6, nullptr, 10);
    if (boot == 0) return false;
    const long hz = ::sysconf(_SC_CLK_TCK) > 0 ? ::sysconf(_SC_CLK_TCK) : 100;
    start_ms = boot * 1000 + static_cast<std::int64_t>(ticks) * 1000 / hz;
    return true;
}

std::string LowerAscii(std::string s) {
    for (char& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return s;
}

class LinuxEnv final : public Env {
public:
    std::int64_t NowMs() override {
        struct timespec t {};
        clock_gettime(CLOCK_REALTIME, &t);
        return static_cast<std::int64_t>(t.tv_sec) * 1000 + t.tv_nsec / 1000000;
    }
    void SleepMs(std::uint32_t ms) override { Sleep(ms); }
    Civil LocalTime(std::int64_t utc_ms) override {
        const time_t secs = static_cast<time_t>(utc_ms / 1000);
        struct tm local {};
        if (!localtime_r(&secs, &local)) return CivilFromMs(utc_ms);
        Civil c;
        c.year = local.tm_year + 1900;
        c.month = local.tm_mon + 1;
        c.day = local.tm_mday;
        c.hour = local.tm_hour;
        c.minute = local.tm_min;
        c.second = local.tm_sec;
        c.millisecond = static_cast<int>(((utc_ms % 1000) + 1000) % 1000);
        return c;
    }

    // No registry on Linux. (The Windows Steam keys are not there; the Steam search reads the files instead.)
    bool RegDword(bool, const std::wstring&, const std::wstring&, std::uint32_t&) override { return false; }
    bool RegString(bool, const std::wstring&, const std::wstring&, std::wstring&) override { return false; }

    std::vector<ProcessRow> GameProcesses() override {
        std::vector<ProcessRow> rows;
        DIR* d = ::opendir("/proc");
        if (!d) return rows;
        while (dirent* e = ::readdir(d)) {
            const std::uint32_t pid = static_cast<std::uint32_t>(std::strtoul(e->d_name, nullptr, 10));
            if (pid == 0 || !std::isdigit(static_cast<unsigned char>(e->d_name[0]))) continue;
            // Wine and Proton name every Windows process after its exe in the process name (comm).
            std::string comm = LowerAscii(ReadFileText("/proc/" + std::to_string(pid) + "/comm", 64));
            while (!comm.empty() && (comm.back() == '\n' || comm.back() == '\0')) comm.pop_back();
            if (comm != "mgsvtpp.exe" && comm != "mgsvmgo.exe") continue;
            ProcessRow row;
            row.pid = pid;
            // The command line holds the Windows path of the exe ("Z:\...\mgsvtpp.exe") when Wine kept it.
            const std::string cmd = ReadFileText("/proc/" + std::to_string(pid) + "/cmdline");
            std::size_t i = 0;
            while (i < cmd.size()) {
                const std::size_t j = cmd.find('\0', i);
                const std::string token = cmd.substr(i, j == std::string::npos ? std::string::npos : j - i);
                const std::string low = LowerAscii(token);
                if (low.size() > 11 && (low.compare(low.size() - 11, 11, "mgsvtpp.exe") == 0 || low.compare(low.size() - 11, 11, "mgsvmgo.exe") == 0)) {
                    row.path = token.find('\\') != std::string::npos ? Wide(token) : ToWindowsPath(token);
                    break;
                }
                if (j == std::string::npos) break;
                i = j + 1;
            }
            row.unknown = row.path.empty();
            rows.push_back(row);
        }
        ::closedir(d);
        return rows;
    }
    bool ProcessStartMs(std::uint32_t pid, std::int64_t& start_ms) override {
        bool zombie = false;
        return pid != 0 && StartOf(pid, start_ms, zombie) && !zombie;
    }
    bool ProcessAlive(std::uint32_t pid) override {
        if (pid == 0) return false;
        std::int64_t ms = 0;
        bool zombie = false;
        return StartOf(pid, ms, zombie) && !zombie;
    }
    std::uint32_t CurrentPid() override { return static_cast<std::uint32_t>(::getpid()); }
    std::int64_t CurrentStartMs() override {
        std::int64_t ms = 0;
        bool zombie = false;
        return StartOf(CurrentPid(), ms, zombie) ? ms : 0;
    }

    bool OpenUrl(const std::wstring& url) override {
        const std::string u = Utf8(url);
        if (u.empty() || u[0] == '-') return false;   // never an option for the opener
        if (OnPath("xdg-open") && Spawn({"xdg-open", u}, "")) return true;
        if (OnPath("gio") && Spawn({"gio", "open", u}, "")) return true;
        if (u.rfind("steam://", 0) == 0 && OnPath("steam")) return Spawn({"steam", u}, "") != 0;
        return false;
    }
    bool StartWatchdog(const std::wstring& game_dir, const std::string& session_id, std::uint32_t& pid_out) override {
        pid_out = 0;
        for (char c : session_id)
            if (!((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F'))) return false;
        wchar_t exe[4096];
        const DWORD n = GetModuleFileNameW(nullptr, exe, 4096);
        if (n == 0 || n >= 4096) return false;
        pid_out = Spawn({ToUnixPath(std::wstring(exe, n)), "--watch", session_id}, ToUnixPath(game_dir));
        return pid_out != 0;
    }

    // The clipboard is SDL's (the window is SDL's); it is only used from the window's own thread.
    bool SetClipboardText(const std::string& text) override { return SDL_SetClipboardText(text.c_str()) == 0; }
    bool GetClipboardText(std::string& text) override {
        text.clear();
        if (!SDL_HasClipboardText()) return false;
        char* p = SDL_GetClipboardText();
        if (!p) return false;
        text = p;
        SDL_free(p);
        return true;
    }
    bool ClearClipboard() override { return SDL_SetClipboardText("") == 0; }

    bool GetEnvVar(const std::wstring& name, std::wstring& out) override {
        out.clear();
        const char* v = std::getenv(Utf8(name).c_str());
        if (!v || !*v) return false;
        out = Wide(v);
        return true;
    }
    std::vector<std::wstring> LogicalDrives() override { return {L"Z:\\"}; }   // the Linux root, as under Wine
    bool RunningUnderWine() override { return true; }   // "Z:\ is the Unix root": the Steam search reads the Linux places
    bool StartProgram(const std::wstring& exe, const std::wstring& work_dir) override {
        const std::string program = ToUnixPath(exe);
        if (::access(program.c_str(), X_OK) != 0) return false;
        return Spawn({program}, work_dir.empty() ? std::string() : ToUnixPath(work_dir)) != 0;
    }
    bool OpenFolder(const std::wstring& folder, std::string& note) override {
        note.clear();
        const std::wstring full = FullPath(folder);
        if (full.empty() || !IsDir(full)) {
            note = "That folder does not exist.";
            return false;
        }
        const std::string unix = ToUnixPath(full);
        if (OnPath("xdg-open") && Spawn({"xdg-open", unix}, "")) return true;
        if (OnPath("gio") && Spawn({"gio", "open", unix}, "")) return true;
        note = "No file manager opener (xdg-open) was found. Copy the folder path below instead.";
        return false;
    }

    std::wstring DesktopDir() override {
        std::wstring home;
        const char* h = std::getenv("HOME");
        if (h && *h) return ToWindowsPath(std::string(h) + "/Desktop");
        if (const passwd* pw = ::getpwuid(::getuid())) return ToWindowsPath(std::string(pw->pw_dir) + "/Desktop");
        return {};
    }
    std::wstring TempDir() override {
        const char* t = std::getenv("TMPDIR");
        std::wstring out = ToWindowsPath(t && *t ? t : "/tmp");
        while (out.size() > 3 && (out.back() == L'\\' || out.back() == L'/')) out.pop_back();
        return out;
    }
    std::string OsVersion() override {
        std::istringstream in(ReadFileText("/etc/os-release"));
        for (std::string line; std::getline(in, line);)
            if (line.rfind("PRETTY_NAME=", 0) == 0) {
                std::string v = line.substr(12);
                v.erase(std::remove(v.begin(), v.end(), '"'), v.end());
                if (!v.empty()) return "Linux (" + v + ")";
            }
        return "Linux";
    }
};

}  // namespace

std::shared_ptr<Env> MakeWin32Env() { return std::make_shared<LinuxEnv>(); }

// Platform neutral helpers (the same text as core_env_win32.cpp).
std::vector<ProcessRow> GameProcessesIn(Env& env, const std::wstring& game_dir) {
    std::vector<ProcessRow> out;
    const std::wstring root = FullPath(game_dir);
    for (const ProcessRow& p : env.GameProcesses()) {
        if (p.unknown || p.path.empty()) {
            ProcessRow r = p;
            r.unknown = true;
            out.push_back(r);
            continue;
        }
        if (IEquals(ParentOf(FullPath(p.path)), root)) out.push_back(p);
    }
    return out;
}

bool AnyGameRunningIn(Env& env, const std::wstring& game_dir) { return !GameProcessesIn(env, game_dir).empty(); }

bool ProcessAliveSince(Env& env, std::uint32_t pid, std::int64_t start_ms) {
    if (pid == 0) return false;
    if (start_ms == 0) return env.ProcessAlive(pid);
    std::int64_t actual = 0;
    if (!env.ProcessStartMs(pid, actual)) return false;
    const std::int64_t d = actual > start_ms ? actual - start_ms : start_ms - actual;
    return d < 1000;
}

std::string StampNow(Env& env) { return FormatStamp(env.LocalTime(env.NowMs())); }

}  // namespace ddt::core
