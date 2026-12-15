// Host test for the tier tags of the update feed (core_tier): g++ -std=c++17 -I native/launcher/core tests/tier_host.cpp native/launcher/core/core_tier.cpp
#include <cstdio>
#include <string>

#include "core_tier.hpp"

static int g_fail = 0;
static int g_checks = 0;
#define CHECK(c) do { ++g_checks; if (!(c)) { ++g_fail; std::printf("FAIL: %s (line %d)\n", #c, __LINE__); } } while (0)

int main() {
    using namespace ddt::core;
    Tier t;
    CHECK(ParseTierTag("silver-1d", t) && t.rank == 2 && t.number == 1 && t.hotfix == 4);
    CHECK(ParseTierTag("Silver-1A", t) && t.hotfix == 1);          // case does not matter
    CHECK(ParseTierTag("bronze-2", t) && t.rank == 1 && t.number == 2 && t.hotfix == 0);
    CHECK(ParseTierTag("platinum-1b", t) && t.rank == 3);
    CHECK(!ParseTierTag("", t));
    CHECK(!ParseTierTag("v0.15.4", t));
    CHECK(!ParseTierTag("0.15.4+455ff00", t));
    CHECK(!ParseTierTag("silver-", t));
    CHECK(!ParseTierTag("silver-1dd", t));
    CHECK(!ParseTierTag("gold-1a", t));
    CHECK(!ParseTierTag("silver-1a ", t));
    CHECK(!ParseTierTag("silver-1000a", t));

    // Order: tier, then number, then the hotfix letter.
    CHECK(IsTierNewer("silver-1d", "silver-1c"));
    CHECK(!IsTierNewer("silver-1c", "silver-1d"));
    CHECK(!IsTierNewer("silver-1d", "silver-1d"));
    CHECK(IsTierNewer("silver-2", "silver-1z"));
    CHECK(IsTierNewer("platinum-1", "silver-9z"));
    CHECK(IsTierNewer("silver-1a", "silver-1"));                  // a hotfix letter is newer than the plain tier
    CHECK(IsTierNewer("release-1", "platinum-9"));
    CHECK(!IsTierNewer("bronze-1a", "silver-1a"));
    CHECK(!IsTierNewer("junk", "silver-1a"));
    CHECK(!IsTierNewer("silver-1a", "junk"));

    CHECK(TierTitle("silver-1d") == "Silver 1-D");
    CHECK(TierTitle("bronze-1") == "Bronze 1");
    CHECK(TierTitle("platinum-2b") == "Platinum 2-B");
    CHECK(TierTitle("junk") == "junk");

    CHECK(TierPlayerZip("silver-1d") == "JointOperations-silver-1d-windows.zip");
    CHECK(TierSourceZip("Silver-1D") == "JointOperations-source-silver-1d.zip");

    CHECK(IsValidTierTag("silver-1d") && !IsValidTierTag("silver-1d; rm"));

    std::printf("%d checks, %d failures\n", g_checks, g_fail);
    return g_fail ? 1 : 0;
}
