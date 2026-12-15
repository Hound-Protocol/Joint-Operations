// Joint Operations launcher core: tier tags for the update check (see core_tier.hpp).
#include "core_tier.hpp"

namespace ddt::core {

namespace {
std::string Lower(std::string s) {
    for (char& c : s)
        if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
    return s;
}
}  // namespace

bool ParseTierTag(const std::string& tag, Tier& out) {
    const std::string t = Lower(tag);
    static const struct { const char* name; int rank; } kTiers[] = {{"bronze", 1}, {"silver", 2}, {"platinum", 3}, {"release", 4}};
    for (const auto& k : kTiers) {
        const std::string prefix = std::string(k.name) + "-";
        if (t.compare(0, prefix.size(), prefix) != 0) continue;
        std::size_t i = prefix.size();
        int number = 0;
        std::size_t digits = 0;
        while (i < t.size() && t[i] >= '0' && t[i] <= '9' && digits < 4) {
            number = number * 10 + (t[i] - '0');
            ++i;
            ++digits;
        }
        if (digits == 0 || digits > 3) return false;
        int hotfix = 0;
        if (i < t.size() && t[i] >= 'a' && t[i] <= 'z') {
            hotfix = t[i] - 'a' + 1;
            ++i;
        }
        if (i != t.size()) return false;
        out.rank = k.rank;
        out.number = number;
        out.hotfix = hotfix;
        return true;
    }
    return false;
}

bool IsValidTierTag(const std::string& tag) {
    Tier t;
    return ParseTierTag(tag, t);
}

bool IsTierNewer(const std::string& candidate, const std::string& current) {
    Tier a, b;
    if (!ParseTierTag(candidate, a) || !ParseTierTag(current, b)) return false;
    if (a.rank != b.rank) return a.rank > b.rank;
    if (a.number != b.number) return a.number > b.number;
    return a.hotfix > b.hotfix;
}

std::string TierTitle(const std::string& tag) {
    Tier t;
    if (!ParseTierTag(tag, t)) return tag;
    static const char* kNames[] = {"", "Bronze", "Silver", "Platinum", "Release"};
    std::string out = std::string(kNames[t.rank]) + " " + std::to_string(t.number);
    if (t.hotfix > 0) {
        out += '-';
        out += static_cast<char>('A' + t.hotfix - 1);
    }
    return out;
}

std::string TierPlayerZip(const std::string& tag) { return "JointOperations-" + Lower(tag) + "-windows.zip"; }
std::string TierSourceZip(const std::string& tag) { return "JointOperations-source-" + Lower(tag) + ".zip"; }

}  // namespace ddt::core
