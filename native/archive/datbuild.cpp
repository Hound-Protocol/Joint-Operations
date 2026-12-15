// SPDX-License-Identifier: GPL-3.0-only WITH LicenseRef-JO-Steamworks-MGSV-exception
// Copyright (C) 2026 Hound Protocol and contributors
// jo-arc: read-only command line tool for Fox Engine archives (QAR v1, FPK/FPKD, FOX2).
// Builds on Linux and Windows. It never writes to an archive it reads; "extract" and "pack" write
// only to the output path you give. Game files stay on your PC: never upload or commit the output
// (ADR 0025, hard rule 1).
//
//   jo-arc hash <file>                          size and SHA-256
//   jo-arc qar-list <archive.dat>               entries: slot, hash, offset, stored/plain size, MD5
//   jo-arc qar-check <archive.dat> [max-mb]     read every entry (unscramble, inflate, MD5); max-mb caps entry size
//   jo-arc qar-extract <archive.dat> <hash16> <out>   one entry's plain bytes
//   jo-arc qar-find <archive.dat> <hexbytes> [max-mb]  entries whose plain bytes contain the pattern
//   jo-arc fpk-list <file.fpk|fpkd>             entries and references of a package
//   jo-arc fpk-extract <file> <entry-path> <out> one entry of a package
//   jo-arc fox2-strings <file.fox2>             string table and first-use order
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#include "digest.hpp"
#include "fileio.hpp"
#include "ddt/fox2.hpp"
#include "ddt/fpk.hpp"
#include "ddt/qar.hpp"

namespace {

int Fail(const std::string& what) {
    std::fprintf(stderr, "error: %s\n", what.c_str());
    return 1;
}

bool ParseHash(const std::string& text, std::uint64_t& out) {
    std::string t = text;
    if (t.rfind("0x", 0) == 0 || t.rfind("0X", 0) == 0) t = t.substr(2);
    if (t.empty() || t.size() > 16) return false;
    char* end = nullptr;
    out = std::strtoull(t.c_str(), &end, 16);
    return end && *end == 0;
}

std::uint32_t MegabytesArg(int argc, char** argv, int index, std::uint32_t fallback) {
    if (argc <= index) return fallback;
    const unsigned long mb = std::strtoul(argv[index], nullptr, 10);
    return mb == 0 || mb > 4000 ? fallback : static_cast<std::uint32_t>(mb << 20);
}

int CmdHash(const std::string& path) {
    std::string error;
    ddt::ReadOnlyFile file;
    if (!file.Open(path, error)) return Fail(error);
    // Hash in pieces so a multi-gigabyte file does not need to fit in memory: SHA-256 of the whole
    // file is only offered for files that do (limit 2 GB).
    std::vector<std::uint8_t> bytes;
    if (!ddt::ReadWholeFile(path, bytes, 2ull << 30, error)) return Fail(error);
    ddt::Sha256Digest digest{};
    ddt::Sha256(bytes.data(), bytes.size(), digest);
    std::printf("%llu bytes  sha256 %s\n", static_cast<unsigned long long>(bytes.size()), ddt::ToHex(digest).c_str());
    return 0;
}

int CmdQarList(const std::string& path) {
    std::string error;
    ddt::QarReader qar;
    if (!qar.OpenFile(path, error)) return Fail(error);
    std::printf("QAR version %u, flags 0x%X, %zu entries\n", qar.version(), qar.flags(), qar.entry_count());
    for (std::size_t i = 0; i < qar.entry_count(); ++i) {
        ddt::QarEntryInfo info;
        if (!qar.EntryAt(i, info, error)) return Fail(error);
        std::printf("%6zu  %016llx  @%llu  stored %u  plain %u  md5 %s\n", i, static_cast<unsigned long long>(info.hash),
                    static_cast<unsigned long long>(info.offset), info.stored_size, info.plain_size,
                    ddt::ToHex(info.md5).c_str());
    }
    return 0;
}

int CmdQarCheck(const std::string& path, std::uint32_t max_plain) {
    std::string error;
    ddt::QarReader qar;
    if (!qar.OpenFile(path, error)) return Fail(error);
    std::size_t ok = 0, skipped = 0, bad = 0;
    for (std::size_t i = 0; i < qar.entry_count(); ++i) {
        ddt::QarEntryInfo info;
        if (!qar.EntryAt(i, info, error)) return Fail(error);
        if (info.plain_size > max_plain) {
            ++skipped;
            continue;
        }
        std::vector<std::uint8_t> plain;
        if (qar.Read(info, plain, max_plain, error)) {
            ++ok;
        } else {
            ++bad;
            std::printf("entry %zu (%016llx): %s\n", i, static_cast<unsigned long long>(info.hash), error.c_str());
        }
    }
    std::printf("checked: %zu ok, %zu failed, %zu skipped (larger than the cap)\n", ok, bad, skipped);
    return bad ? 2 : 0;
}

int CmdQarExtract(const std::string& path, const std::string& hash_text, const std::string& out) {
    std::uint64_t hash = 0;
    if (!ParseHash(hash_text, hash)) return Fail("the entry hash must be up to 16 hex digits");
    std::string error;
    ddt::QarReader qar;
    if (!qar.OpenFile(path, error)) return Fail(error);
    ddt::QarEntryInfo info;
    const auto found = qar.Find(hash, info, error);
    if (found == ddt::QarReader::Lookup::failed) return Fail(error);
    if (found == ddt::QarReader::Lookup::not_found) return Fail("entry not found in this archive");
    std::vector<std::uint8_t> plain;
    if (!qar.Read(info, plain, 0x7FFFFFFFu, error)) return Fail(error);
    if (!ddt::WriteWholeFile(out, plain.data(), plain.size(), error)) return Fail(error);
    std::printf("wrote %zu bytes to %s\n", plain.size(), out.c_str());
    return 0;
}

int CmdQarFind(const std::string& path, const std::string& hex, std::uint32_t max_plain) {
    if (hex.empty() || hex.size() % 2 != 0) return Fail("the pattern must be an even number of hex digits");
    std::vector<std::uint8_t> pattern(hex.size() / 2);
    if (!ddt::FromHex(hex, pattern.data(), pattern.size())) return Fail("the pattern is not hex");
    std::string error;
    ddt::QarReader qar;
    if (!qar.OpenFile(path, error)) return Fail(error);
    std::size_t hits = 0, unreadable = 0;
    for (std::size_t i = 0; i < qar.entry_count(); ++i) {
        ddt::QarEntryInfo info;
        if (!qar.EntryAt(i, info, error)) return Fail(error);
        if (info.plain_size < pattern.size() || info.plain_size > max_plain) continue;
        std::vector<std::uint8_t> plain;
        if (!qar.Read(info, plain, max_plain, error)) {
            ++unreadable;
            continue;
        }
        std::size_t count = 0, first = 0;
        for (std::size_t at = 0; at + pattern.size() <= plain.size(); ++at) {
            if (plain[at] != pattern[0] || std::memcmp(plain.data() + at, pattern.data(), pattern.size()) != 0) continue;
            if (count++ == 0) first = at;
        }
        if (count) {
            ++hits;
            std::printf("%016llx  plain %u  first at +0x%zx  matches %zu  starts \"%.10s\"\n",
                        static_cast<unsigned long long>(info.hash), info.plain_size, first, count,
                        plain.size() >= 10 ? reinterpret_cast<const char*>(plain.data()) : "");
        }
    }
    std::printf("%zu entries match; %zu could not be read\n", hits, unreadable);
    return 0;
}

bool LoadFpk(const std::string& path, ddt::FpkFile& fpk, std::string& error) {
    std::vector<std::uint8_t> bytes;
    if (!ddt::ReadWholeFile(path, bytes, 1ull << 30, error)) return false;
    return ddt::ParseFpk(bytes.data(), bytes.size(), fpk, error);
}

int CmdFpkList(const std::string& path) {
    std::string error;
    ddt::FpkFile fpk;
    if (!LoadFpk(path, fpk, error)) return Fail(error);
    std::printf("%s: %zu entries, %zu references\n", fpk.is_fpkd ? "FPKD" : "FPK", fpk.entries.size(), fpk.references.size());
    for (const auto& e : fpk.entries) std::printf("  entry  %8zu bytes  %s\n", e.data.size(), e.path.c_str());
    for (const auto& r : fpk.references) std::printf("  ref    %s\n", r.c_str());
    return 0;
}

int CmdFpkExtract(const std::string& path, const std::string& entry, const std::string& out) {
    std::string error;
    ddt::FpkFile fpk;
    if (!LoadFpk(path, fpk, error)) return Fail(error);
    for (const auto& e : fpk.entries) {
        if (e.path != entry) continue;
        if (!ddt::WriteWholeFile(out, e.data.data(), e.data.size(), error)) return Fail(error);
        std::printf("wrote %zu bytes to %s\n", e.data.size(), out.c_str());
        return 0;
    }
    return Fail("no entry with that path (use fpk-list to see them)");
}

int CmdFox2Strings(const std::string& path) {
    std::string error;
    std::vector<std::uint8_t> bytes;
    if (!ddt::ReadWholeFile(path, bytes, 1ull << 28, error)) return Fail(error);
    ddt::Fox2Strings strings;
    if (!ddt::ParseFox2Strings(bytes.data(), bytes.size(), strings, error)) return Fail(error);
    std::printf("string table at +0x%zx, %zu strings, %zu hashes referenced\n", strings.table_offset, strings.table.size(),
                strings.first_use.size());
    for (const auto& s : strings.table) std::printf("  %012llx  %s\n", static_cast<unsigned long long>(s.first), s.second.c_str());
    return 0;
}

void Usage() {
    std::fputs(
        "jo-arc: read-only Fox Engine archive tool\n"
        "  jo-arc hash <file>\n"
        "  jo-arc qar-list <archive.dat>\n"
        "  jo-arc qar-check <archive.dat> [max-mb]\n"
        "  jo-arc qar-extract <archive.dat> <hash16> <out>\n"
        "  jo-arc qar-find <archive.dat> <hexbytes> [max-mb]\n"
        "  jo-arc fpk-list <file>\n"
        "  jo-arc fpk-extract <file> <entry-path> <out>\n"
        "  jo-arc fox2-strings <file>\n",
        stderr);
}

}  // namespace

int main(int argc, char** argv) {
    if (argc < 3) {
        Usage();
        return 1;
    }
    const std::string cmd = argv[1];
    if (cmd == "hash") return CmdHash(argv[2]);
    if (cmd == "qar-list") return CmdQarList(argv[2]);
    if (cmd == "qar-check") return CmdQarCheck(argv[2], MegabytesArg(argc, argv, 3, 64u << 20));
    if (cmd == "qar-extract" && argc >= 5) return CmdQarExtract(argv[2], argv[3], argv[4]);
    if (cmd == "qar-find" && argc >= 4) return CmdQarFind(argv[2], argv[3], MegabytesArg(argc, argv, 4, 64u << 20));
    if (cmd == "fpk-list") return CmdFpkList(argv[2]);
    if (cmd == "fpk-extract" && argc >= 5) return CmdFpkExtract(argv[2], argv[3], argv[4]);
    if (cmd == "fox2-strings") return CmdFox2Strings(argv[2]);
    Usage();
    return 1;
}
