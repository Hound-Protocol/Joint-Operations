// SPDX-License-Identifier: GPL-3.0-or-later
// Joint Operations: jo-launcher, the native Linux window (SDL2 + OpenGL 3 + Dear ImGui) around the same pages
// (launcher_app.cpp) and the same launcher core as the Windows DiamondDogsTogether.exe. Command-line modes are the
// same too (launcher_ui_logic.hpp). Rendering is event driven like the Windows build: a frame on input, otherwise on a
// timer (1 s idle, 4-10 Hz while setup or a game runs).
#include <windows.h>

#include <fcntl.h>
#include <sys/wait.h>
#include <unistd.h>

#include <SDL2/SDL.h>
#include <SDL2/SDL_opengl.h>

#include <chrono>
#include <cwctype>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <memory>
#include <string>
#include <vector>

#include "backends/imgui_impl_opengl3.h"
#include "backends/imgui_impl_sdl2.h"
#include "core/core_env.hpp"
#include "ddt_asset_logo.hpp"
#include "imgui.h"
#include "launcher_app.hpp"
#include "launcher_entry.hpp"
#include "launcher_model_mock.hpp"
#include "launcher_theme.hpp"
#include "launcher_ui_logic.hpp"
#include "png_io.hpp"

namespace {
using ddt::ui::Options;
using ddt::core::Utf8;
using ddt::core::Wide;

constexpr char kWindowTitle[] = "Joint Operations";
constexpr int kClientWidth = 760;
constexpr int kClientHeight = 520;

// The few GL 1.1 calls the window itself needs, through SDL (the GL library is loaded by SDL when the window opens).
struct Gl {
    void (*GenTextures)(GLsizei, GLuint*) = nullptr;
    void (*BindTexture)(GLenum, GLuint) = nullptr;
    void (*TexParameteri)(GLenum, GLenum, GLint) = nullptr;
    void (*TexImage2D)(GLenum, GLint, GLint, GLsizei, GLsizei, GLint, GLenum, GLenum, const void*) = nullptr;
    void (*DeleteTextures)(GLsizei, const GLuint*) = nullptr;
    void (*Viewport)(GLint, GLint, GLsizei, GLsizei) = nullptr;
    void (*ClearColor)(GLfloat, GLfloat, GLfloat, GLfloat) = nullptr;
    void (*Clear)(GLbitfield) = nullptr;
    void (*ReadPixels)(GLint, GLint, GLsizei, GLsizei, GLenum, GLenum, void*) = nullptr;
    void (*PixelStorei)(GLenum, GLint) = nullptr;
    bool Load() {
        auto get = [](const char* name) { return SDL_GL_GetProcAddress(name); };
#define DDT_GL(field, name) field = reinterpret_cast<decltype(field)>(get(name))
        DDT_GL(GenTextures, "glGenTextures");
        DDT_GL(BindTexture, "glBindTexture");
        DDT_GL(TexParameteri, "glTexParameteri");
        DDT_GL(TexImage2D, "glTexImage2D");
        DDT_GL(DeleteTextures, "glDeleteTextures");
        DDT_GL(Viewport, "glViewport");
        DDT_GL(ClearColor, "glClearColor");
        DDT_GL(Clear, "glClear");
        DDT_GL(ReadPixels, "glReadPixels");
        DDT_GL(PixelStorei, "glPixelStorei");
#undef DDT_GL
        return GenTextures && BindTexture && TexParameteri && TexImage2D && DeleteTextures && Viewport && ClearColor && Clear && ReadPixels && PixelStorei;
    }
};

struct App {
    SDL_Window* window = nullptr;
    SDL_GLContext gl_context = nullptr;
    Gl gl;
    GLuint logo = 0;
    float scale = 1.0f;
    bool forced_scale = false;
    float pending_scale = 0.0f;
    bool in_frame = false;
    bool ready = false;
    bool interactive = true;
    double last_input = -10.0;
    std::chrono::steady_clock::time_point start = std::chrono::steady_clock::now();
    std::unique_ptr<ddt::LauncherModel> model;
    ddt::MockModel* mock = nullptr;
    std::unique_ptr<ddt::LauncherUi> ui;
};
App* g_app = nullptr;

double Now() { return std::chrono::duration<double>(std::chrono::steady_clock::now() - g_app->start).count(); }

void Print(const std::wstring& text) {
    const std::string s = Utf8(text);
    std::fwrite(s.data(), 1, s.size(), stdout);
    std::fflush(stdout);
}

std::wstring ExeDir() {
    std::wstring path(1024, L'\0');
    for (;;) {
        const DWORD n = GetModuleFileNameW(nullptr, path.data(), static_cast<DWORD>(path.size()));
        if (n == 0) return {};
        if (n < path.size()) {
            path.resize(n);
            break;
        }
        path.resize(path.size() * 2);
    }
    const std::size_t slash = path.find_last_of(L"\\/");
    return slash == std::wstring::npos ? std::wstring() : path.substr(0, slash);
}

bool Exists(const std::wstring& path, bool directory) {
    const DWORD a = GetFileAttributesW(path.c_str());
    return a != INVALID_FILE_ATTRIBUTES && ((a & FILE_ATTRIBUTE_DIRECTORY) != 0) == directory;
}

// Runs a program and returns its output (no shell); false when it cannot start or exits with an error.
bool RunCapture(const std::vector<std::string>& args, std::string& out) {
    out.clear();
    std::vector<std::string> a = args;
    std::vector<char*> argv;
    for (std::string& s : a) argv.push_back(s.data());
    argv.push_back(nullptr);
    int fds[2];
    if (::pipe(fds) != 0) return false;
    const pid_t pid = ::fork();
    if (pid < 0) {
        ::close(fds[0]);
        ::close(fds[1]);
        return false;
    }
    if (pid == 0) {
        ::dup2(fds[1], 1);
        const int null = ::open("/dev/null", O_RDWR);
        if (null >= 0) { ::dup2(null, 0); ::dup2(null, 2); }
        ::close(fds[0]);
        ::close(fds[1]);
        ::execvp(argv[0], argv.data());
        _exit(127);
    }
    ::close(fds[1]);
    char buf[1024];
    for (ssize_t n; (n = ::read(fds[0], buf, sizeof buf)) > 0;) out.append(buf, static_cast<std::size_t>(n));
    ::close(fds[0]);
    int status = 0;
    ::waitpid(pid, &status, 0);
    while (!out.empty() && (out.back() == '\n' || out.back() == '\r')) out.pop_back();
    return WIFEXITED(status) && WEXITSTATUS(status) == 0 && !out.empty();
}

bool OnPath(const char* name) {
    std::string unused;
    return RunCapture({"sh", "-c", std::string("command -v ") + name}, unused);
}

// ---- Graphics --------------------------------------------------------------
ddt::LogoTexture LoadLogo(App& app) {
    ddt::LogoTexture logo;
    int w = 0, h = 0;
    std::vector<std::uint8_t> rgba;
    std::string error;
    if (!ddt::linuxui::DecodePng(ddt::assets::kLogoPng, sizeof(ddt::assets::kLogoPng), w, h, rgba, error)) return logo;
    app.gl.GenTextures(1, &app.logo);
    app.gl.BindTexture(GL_TEXTURE_2D, app.logo);
    app.gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    app.gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    app.gl.PixelStorei(GL_UNPACK_ALIGNMENT, 1);
    app.gl.TexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, rgba.data());
    logo.id = static_cast<ImTextureID>(app.logo);
    logo.width = static_cast<float>(w);
    logo.height = static_cast<float>(h);
    if (app.window) {   // the same emblem as the window icon
        SDL_Surface* icon = SDL_CreateRGBSurfaceFrom(rgba.data(), w, h, 32, w * 4, 0x000000FFu, 0x0000FF00u, 0x00FF0000u, 0xFF000000u);
        if (icon) {
            SDL_SetWindowIcon(app.window, icon);
            SDL_FreeSurface(icon);
        }
    }
    return logo;
}

bool SaveFramePng(App& app, const std::wstring& path) {
    int w = 0, h = 0;
    SDL_GL_GetDrawableSize(app.window, &w, &h);
    if (w <= 0 || h <= 0) return false;
    std::vector<std::uint8_t> bottom_up(static_cast<std::size_t>(w) * h * 4), top_down(bottom_up.size());
    app.gl.PixelStorei(GL_PACK_ALIGNMENT, 1);
    app.gl.ReadPixels(0, 0, w, h, GL_RGBA, GL_UNSIGNED_BYTE, bottom_up.data());
    for (int y = 0; y < h; ++y)
        std::memcpy(&top_down[static_cast<std::size_t>(y) * w * 4], &bottom_up[static_cast<std::size_t>(h - 1 - y) * w * 4], static_cast<std::size_t>(w) * 4);
    for (std::size_t i = 3; i < top_down.size(); i += 4) top_down[i] = 255;
    const std::vector<std::uint8_t> png = ddt::linuxui::EncodePng(top_down.data(), w, h);
    // Paths inside the launcher are Windows-style ("Z:\\a\\b"); the file system wants "/a/b".
    std::string unix_path = Utf8(path);
    if (unix_path.size() > 1 && unix_path[1] == ':') unix_path.erase(0, 2);
    for (char& c : unix_path)
        if (c == '\\') c = '/';
    std::FILE* f = std::fopen(unix_path.c_str(), "wb");
    if (!f) return false;
    const bool ok = std::fwrite(png.data(), 1, png.size(), f) == png.size();
    std::fclose(f);
    return ok;
}

void RenderFrame(App& app, bool present, const std::wstring* capture_path = nullptr, bool* captured = nullptr) {
    if (app.in_frame || !app.ready) return;
    app.in_frame = true;
    if (app.pending_scale > 0.0f) {
        app.scale = app.pending_scale;
        app.pending_scale = 0.0f;
        ddt::theme::Apply(app.scale);
    }
    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplSDL2_NewFrame();
    // The hidden screenshot run renders frames back to back: give each one a normal frame time so fades settle.
    if (capture_path || !app.interactive) ImGui::GetIO().DeltaTime = 0.1f;
    ImGui::NewFrame();
    app.ui->Frame(Now());
    ImGui::Render();
    int w = 0, h = 0;
    SDL_GL_GetDrawableSize(app.window, &w, &h);
    const ImVec4 bg = ImGui::ColorConvertU32ToFloat4(ddt::theme::col::kWindow);
    app.gl.Viewport(0, 0, w, h);
    app.gl.ClearColor(bg.x, bg.y, bg.z, 1.0f);
    app.gl.Clear(GL_COLOR_BUFFER_BIT);
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
    if (capture_path && captured) *captured = SaveFramePng(app, *capture_path);
    if (present) SDL_GL_SwapWindow(app.window);
    app.in_frame = false;
}

// ---- Shell services --------------------------------------------------------
ddt::ShellServices MakeServices(bool interactive) {
    ddt::ShellServices s;
    if (!interactive) return s;   // the screenshot driver never opens a file manager or a dialog
    static std::shared_ptr<ddt::core::Env> env = ddt::core::MakeWin32Env();
    s.open_url = [](const std::string& url) {
        if (!url.empty()) env->OpenUrl(Wide(url));
    };
    s.open_folder = [](const std::string& folder) {
        const std::wstring w = Wide(folder);
        if (!Exists(w, true)) return;
        std::string note;
        env->OpenFolder(w, note);
    };
    s.close_window = []() {
        SDL_Event quit{};
        quit.type = SDL_QUIT;
        SDL_PushEvent(&quit);
    };
    s.reveal_file = [](const std::string& file) {
        const std::wstring w = Wide(file);
        const std::size_t slash = w.find_last_of(L"\\/");
        std::string note;
        if (slash != std::wstring::npos && Exists(w.substr(0, slash), true)) env->OpenFolder(w.substr(0, slash), note);
    };
    s.pick_folder = [](const std::string& title, std::string& out) {
        std::string unix_path;
        bool ok = false;
        if (OnPath("zenity")) ok = RunCapture({"zenity", "--file-selection", "--directory", "--title=" + title}, unix_path);
        else if (OnPath("kdialog")) ok = RunCapture({"kdialog", "--title", title, "--getexistingdirectory", "/"}, unix_path);
        if (!ok) return false;
        std::wstring w = Wide(unix_path);
        for (wchar_t& c : w)
            if (c == L'/') c = L'\\';
        out = Utf8(L"Z:" + w);
        return true;
    };
    s.pick_save_zip = [](std::string& out) {
        std::string unix_path;
        bool ok = false;
        if (OnPath("zenity")) ok = RunCapture({"zenity", "--file-selection", "--file-filter=Co-op save | *.zip", "--title=Load your partner's co-op save"}, unix_path);
        else if (OnPath("kdialog")) ok = RunCapture({"kdialog", "--title", "Load your partner's co-op save", "--getopenfilename", ".", "*.zip"}, unix_path);
        if (!ok) return false;
        std::wstring w = Wide(unix_path);
        for (wchar_t& c : w)
            if (c == L'/') c = L'\\';
        out = Utf8(L"Z:" + w);
        return true;
    };
    return s;
}

// ---- Startup / shutdown ----------------------------------------------------
bool InitWindow(App& app, const Options& o, bool visible) {
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_EVENTS) != 0) return false;
    SDL_SetHint(SDL_HINT_VIDEO_X11_NET_WM_BYPASS_COMPOSITOR, "0");
    SDL_SetHint(SDL_HINT_APP_NAME, kWindowTitle);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
    float dpi = 96.0f;
    if (SDL_GetDisplayDPI(0, &dpi, nullptr, nullptr) != 0 || dpi < 48.0f) dpi = 96.0f;
    app.forced_scale = o.scale > 0.0f;
    app.scale = app.forced_scale ? o.scale : std::min(3.0f, std::max(1.0f, dpi / 96.0f));
    const int width = static_cast<int>(kClientWidth * app.scale + 0.5f), height = static_cast<int>(kClientHeight * app.scale + 0.5f);
    Uint32 flags = SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE | (visible ? SDL_WINDOW_SHOWN : SDL_WINDOW_HIDDEN);
    app.window = SDL_CreateWindow(kWindowTitle, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, width, height, flags);
    if (!app.window) return false;
    app.gl_context = SDL_GL_CreateContext(app.window);
    if (!app.gl_context) return false;
    SDL_GL_MakeCurrent(app.window, app.gl_context);
    SDL_GL_SetSwapInterval(1);
    if (!app.gl.Load()) return false;

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.IniFilename = nullptr;
    io.LogFilename = nullptr;
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    io.ConfigInputTextCursorBlink = false;   // a steady caret: no timer redraws while typing
    io.ConfigErrorRecoveryEnableTooltip = false;
    io.ConfigErrorRecoveryEnableDebugLog = !visible;
    ddt::theme::LoadFonts();
    ddt::theme::Apply(app.scale);
    ImGui_ImplSDL2_InitForOpenGL(app.window, app.gl_context);
    ImGui_ImplOpenGL3_Init("#version 130");
    return true;
}

void Shutdown(App& app) {
    app.ready = false;
    app.ui.reset();
    if (ImGui::GetCurrentContext()) {
        ImGui_ImplOpenGL3_Shutdown();
        ImGui_ImplSDL2_Shutdown();
        ImGui::DestroyContext();
    }
    if (app.logo && app.gl.DeleteTextures) app.gl.DeleteTextures(1, &app.logo);
    if (app.gl_context) SDL_GL_DeleteContext(app.gl_context);
    if (app.window) SDL_DestroyWindow(app.window);
    app.gl_context = nullptr;
    app.window = nullptr;
    SDL_Quit();
}

std::unique_ptr<ddt::MockModel> MakeMock(const Options& o, std::wstring& error) {
    ddt::MockOptions mo;
    mo.speed = o.mock_speed;
    if (!o.scenario.empty() && !ddt::ParseMockScenario(Utf8(o.scenario), mo.scenario)) {
        error = L"Unknown --mock-scenario: " + o.scenario;
        return nullptr;
    }
    return std::make_unique<ddt::MockModel>(mo);
}

// One launcher window per game folder: a second start finds the folder held and ends (the first window stays).
std::uint64_t FolderHash() {
    std::wstring dir = ExeDir();
    for (wchar_t& c : dir) c = static_cast<wchar_t>(std::towupper(static_cast<wint_t>(c)));
    std::uint64_t h = 1469598103934665603ull;
    for (wchar_t c : dir) {
        h ^= static_cast<std::uint64_t>(c);
        h *= 1099511628211ull;
    }
    return h;
}

HANDLE ClaimSingleInstance(std::uint64_t hash, int wait_ms) {
    wchar_t name[96];
    std::swprintf(name, 96, L"Local\\DiamondDogsTogether-ui-%016llx", static_cast<unsigned long long>(hash));
    // There is no window to raise from here: the first window simply stays where it is.
    return static_cast<HANDLE>(ddt::ClaimFolderInstance(name, wait_ms, ddt::kInstanceNoWindowWaitMs, [] { return false; }));
}

int RunWindow(const Options& o) {
    std::wstring error;
    std::unique_ptr<ddt::LauncherModel> model;
    ddt::MockModel* mock_ptr = nullptr;
    if (o.mock) {
        std::unique_ptr<ddt::MockModel> mock = MakeMock(o, error);
        if (!mock) {
            Print(error + L"\n");
            return 2;
        }
        mock_ptr = mock.get();
        model = std::move(mock);
    }
    const std::uint64_t hash = FolderHash();
    const bool old_exe_recent = !o.mock && ddt::OldLauncherFromRecentUpdate(ExeDir());
    const int claim_wait = ddt::ui::InstanceClaimWaitMs(o.after_update, old_exe_recent);
    HANDLE instance = nullptr;
    if (o.after_update && !o.mock) {
        ddt::TakeOverAfterUpdate(o.after_update, [&](int ms) {
            instance = ClaimSingleInstance(hash, ms > claim_wait ? ms : claim_wait);
            return instance != nullptr;
        });
    } else {
        instance = ClaimSingleInstance(hash, o.mock ? 0 : claim_wait);
    }
    if (!instance) return 0;
    if (!model) {
        ddt::ModelStart start;
        start.after_update = o.after_update;
        start.update_feed = Utf8(o.update_feed);
        start.update_now = o.update_now;
        start.old_exe_recent = old_exe_recent;
        model = ddt::MakeRealModel(ExeDir(), start);
    }
    App app;
    g_app = &app;
    if (!InitWindow(app, o, true)) {
        std::fprintf(stderr, "Joint Operations could not open its window (SDL2 with OpenGL 3 is needed): %s\n", SDL_GetError());
        Shutdown(app);
        ReleaseMutex(instance);
        CloseHandle(instance);
        return 3;
    }
    app.mock = mock_ptr;
    app.model = std::move(model);
    app.ui = std::make_unique<ddt::LauncherUi>(*app.model, MakeServices(true), LoadLogo(app));
    app.ready = true;
    app.model->tick();
    RenderFrame(app, true);

    bool done = false;
    while (!done) {
        const bool recent_input = Now() - app.last_input < 0.6;
        int wait = ddt::ui::IdleWaitMs(app.model->phase(), recent_input);
        if (!recent_input && app.ui->Animating() && wait > 100) wait = 100;
        const Uint32 window_flags = SDL_GetWindowFlags(app.window);
        const bool minimized = (window_flags & SDL_WINDOW_MINIMIZED) != 0;
        if (minimized) wait = 250;
        SDL_Event ev;
        bool got = SDL_WaitEventTimeout(&ev, wait) != 0;
        while (got) {
            ImGui_ImplSDL2_ProcessEvent(&ev);
            switch (ev.type) {
                case SDL_QUIT: done = true; break;
                case SDL_WINDOWEVENT:
                    if (ev.window.event == SDL_WINDOWEVENT_CLOSE) done = true;
                    app.last_input = Now();
                    break;
                case SDL_MOUSEMOTION: case SDL_MOUSEBUTTONDOWN: case SDL_MOUSEBUTTONUP: case SDL_MOUSEWHEEL:
                case SDL_KEYDOWN: case SDL_KEYUP: case SDL_TEXTINPUT: case SDL_TEXTEDITING: case SDL_FINGERDOWN: case SDL_FINGERMOTION:
                    app.last_input = Now();
                    break;
                default: break;
            }
            got = SDL_PollEvent(&ev) != 0;
        }
        if (done) break;
        app.model->tick();
        // The updated launcher runs and waits for this window: close it.
        if (ddt::ui::CloseForUpdate(app.model->update_info())) break;
        if (minimized) continue;
        RenderFrame(app, true);
    }
    const bool hold = ddt::ui::HoldFolderWhileClosing(app.model->update_info(), app.model->local_test(), app.model->phase());
    Shutdown(app);
    if (hold) app.model.reset();
    g_app = nullptr;
    ReleaseMutex(instance);
    CloseHandle(instance);
    return 0;
}

int RunScreenshots(const Options& o) {
    std::wstring error;
    std::unique_ptr<ddt::MockModel> mock = MakeMock(o, error);
    if (!mock) {
        Print(error + L"\n");
        return 2;
    }
    const std::wstring dir = o.screenshot_dir;
    if (!Exists(dir, true) && !CreateDirectoryW(dir.c_str(), nullptr) && !Exists(dir, true)) {
        Print(L"Cannot create " + dir + L"\n");
        return 2;
    }
    Options shot = o;
    if (shot.scale <= 0.0f) shot.scale = 1.0f;
    App app;
    g_app = &app;
    if (!InitWindow(app, shot, false)) {
        Print(L"OpenGL 3 is not available.\n");
        Shutdown(app);
        return 3;
    }
    ddt::MockModel& m = *mock;
    app.interactive = false;
    app.mock = mock.get();
    app.model = std::move(mock);
    app.ui = std::make_unique<ddt::LauncherUi>(*app.model, MakeServices(false), LoadLogo(app));
    app.ready = true;
    int failures = 0;
    for (int i = 0; i < ddt::LauncherUi::SceneCount(); ++i) {
        app.ui->PrepareScene(i, m);
        const std::string name = ddt::LauncherUi::SceneName(i);
        const std::wstring path = dir + L"\\" + Wide(name) + L".png";
        Print(L"scene " + Wide(name) + L"\n");
        bool saved = false;
        for (int frame = 0; frame < 5; ++frame) RenderFrame(app, true, frame == 4 ? &path : nullptr, &saved);
        if (!saved) {
            ++failures;
            Print(L"FAIL: " + path + L"\n");
        }
    }
    Print(std::to_wstring(ddt::LauncherUi::SceneCount() - failures) + L" screenshots written to " + dir + L"\n");
    Shutdown(app);
    g_app = nullptr;
    return failures ? 1 : 0;
}
}  // namespace

int main(int argc, char** argv) {
    std::vector<std::wstring> args;
    for (int i = 1; i < argc; ++i) args.push_back(Wide(argv[i]));
    const Options o = ddt::ui::ParseCommandLine(args);
    if (!o.error.empty()) {
        Print(o.error + L"\n" + ddt::ui::UsageText());
        return 2;
    }
    switch (o.mode) {
    case Options::Mode::help: Print(ddt::ui::UsageText()); return 0;
    case Options::Mode::watch: return ddt::RunWatch(o.watch_session);
    case Options::Mode::local_watch: return ddt::RunLocalWatch(o.local_run);
    case Options::Mode::write_session: {
        std::string report;
        const int code = ddt::RunWriteSession(o.game_dir, o.write_host, o.write_code, o.write_character, report);
        Print(Wide(report));
        return code;
    }
    case Options::Mode::end_session: {
        std::string report;
        const int code = ddt::RunEndSession(o.game_dir, report);
        Print(Wide(report));
        return code;
    }
    case Options::Mode::selftest: {
        std::string report;
        const int code = ddt::RunSelfTest(report);
        Print(Wide(report));
        return code;
    }
    case Options::Mode::screenshots:
    case Options::Mode::gui: break;
    }
    return o.mode == Options::Mode::screenshots ? RunScreenshots(o) : RunWindow(o);
}
