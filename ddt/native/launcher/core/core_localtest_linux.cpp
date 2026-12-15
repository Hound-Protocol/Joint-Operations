// SPDX-License-Identifier: GPL-3.0-or-later
// Joint Operations launcher core, native Linux build: the developer's "local two-window test" needs to move and close
// Windows game windows, which a native Linux program cannot do. The host says so; the Settings page keeps the test off.
#include "core_localtest.hpp"

namespace ddt::core {

namespace {
class UnavailableLocalHost final : public LocalHost {
public:
    bool StartGame(const std::wstring&, const std::wstring&, std::uint32_t& pid, std::int64_t& start_ms, std::string& error) override {
        pid = 0;
        start_ms = 0;
        error = "The local two-window test is only available in the Windows launcher.";
        return false;
    }
    std::wstring ProcessImage(std::uint32_t) override { return {}; }
    bool StartHelper(const std::wstring&, const std::string&, std::uint32_t& pid, std::int64_t& start_ms) override {
        pid = 0;
        start_ms = 0;
        return false;
    }
    bool WorkArea(LocalRect&, int&) override { return false; }
    std::vector<LocalWindow> Windows(std::uint32_t) override { return {}; }
    bool PlaceWindow(std::uint64_t, const LocalRect&) override { return false; }
    void CloseGame(std::uint32_t, unsigned) override {}
    bool PortFree(int, bool) override { return false; }
};
}  // namespace

std::shared_ptr<LocalHost> MakeWin32LocalHost() { return std::make_shared<UnavailableLocalHost>(); }

}  // namespace ddt::core
