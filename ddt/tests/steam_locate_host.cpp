// Runs tests/steam_locate_cases.hpp on any host (no Windows needed):
//   g++ -std=c++17 -Wall -Wextra -I native/launcher/core -I tests tests/steam_locate_host.cpp
//       native/launcher/core/core_steam_locate.cpp -o /tmp/steam_locate_host && /tmp/steam_locate_host
// (one command line; wrapped here)
// The same cases also run inside ddt_core_tests on Windows (case "SteamLocate").
#include <cstdio>
#include <string>

static unsigned g_checks = 0, g_failures = 0;
static void Check(bool ok, const char* what, int line) {
    ++g_checks;
    if (!ok) {
        ++g_failures;
        std::fprintf(stderr, "FAILED (line %d): %s\n", line, what);
    }
}
static void CheckEq(const std::string& a, const std::string& b, const char* what, int line) {
    ++g_checks;
    if (a != b) {
        ++g_failures;
        std::fprintf(stderr, "FAILED (line %d): %s\n  got:      [%s]\n  expected: [%s]\n", line, what, a.c_str(), b.c_str());
    }
}
#define CHECK(expr) Check((expr), #expr, __LINE__)
#define CHECK_EQ(a, b) CheckEq((a), (b), #a, __LINE__)

#include "steam_locate_cases.hpp"

int main() {
    steam_locate_cases::TestSteamLocate();
    std::printf("%u checks, %u failures\n", g_checks, g_failures);
    return g_failures ? 1 : 0;
}
