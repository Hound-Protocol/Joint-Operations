// Joint Operations launcher core: tier tags (ADR 0028) for the update check. Portable: no Win32.
// A tag is <tier>-<number>[<hotfix letter>]: silver-1, silver-1a, silver-1d, platinum-2b. Order: tier (bronze < silver <
// platinum < release), then the number, then the hotfix letter (none < a < b ...).
#pragma once
#include <string>

namespace ddt::core {

struct Tier {
    int rank = 0;     // bronze 1, silver 2, platinum 3, release 4
    int number = 0;
    int hotfix = 0;   // 0 = no letter, a = 1, b = 2 ...
};

bool ParseTierTag(const std::string& tag, Tier& out);   // case does not matter; no spaces, no extra text
bool IsValidTierTag(const std::string& tag);
bool IsTierNewer(const std::string& candidate, const std::string& current);   // false when either is not a tier tag
std::string TierTitle(const std::string& tag);          // "silver-1d" -> "Silver 1-D"; a non-tag comes back unchanged
std::string TierPlayerZip(const std::string& tag);      // JointOperations-<tag>-windows.zip (the tag in lower case)
std::string TierSourceZip(const std::string& tag);      // JointOperations-source-<tag>.zip

}  // namespace ddt::core
