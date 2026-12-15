// SPDX-License-Identifier: GPL-3.0-only WITH LicenseRef-JO-Steamworks-MGSV-exception
// Copyright (C) 2026 Hound Protocol and contributors
// Host tests for native/archive: digests, CRC-32/Adler-32, inflate, FPK/FPKD, FOX2 strings, QAR v1.
// Synthetic data only: no game file is read. The zlib vectors in vectors.inc were made with Python's zlib.
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <string>
#include <vector>

#include "digest.hpp"
#include "fileio.hpp"
#include "ddt/crc32.hpp"
#include "ddt/fox2.hpp"
#include "ddt/fpk.hpp"
#include "ddt/inflate.hpp"
#include "ddt/qar.hpp"

#include "vectors.inc"

namespace {

int g_pass = 0, g_fail = 0;

void Check(bool ok, const char* what) {
    if (ok) {
        ++g_pass;
    } else {
        ++g_fail;
        std::printf("FAIL: %s\n", what);
    }
}

std::string Sha(const std::vector<std::uint8_t>& v) {
    ddt::Sha256Digest d{};
    ddt::Sha256(v.data(), v.size(), d);
    return ddt::ToHex(d);
}
std::string Md5Hex(const std::string& s) {
    ddt::Md5Digest d{};
    ddt::Md5(s.data(), s.size(), d);
    return ddt::ToHex(d);
}
std::string Sha256Hex(const std::string& s) {
    ddt::Sha256Digest d{};
    ddt::Sha256(s.data(), s.size(), d);
    return ddt::ToHex(d);
}

void TestDigests() {
    Check(Md5Hex("") == "d41d8cd98f00b204e9800998ecf8427e", "md5 empty");
    Check(Md5Hex("abc") == "900150983cd24fb0d6963f7d28e17f72", "md5 abc");
    Check(Md5Hex("12345678901234567890123456789012345678901234567890123456789012345678901234567890") ==
              "57edf4a22be3c955ac49da2e2107b67a",
          "md5 80 digits (two blocks)");
    Check(Sha256Hex("") == "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855", "sha256 empty");
    Check(Sha256Hex("abc") == "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad", "sha256 abc");
    Check(Sha256Hex("abcdbcdecdefdefgefghfghighijhijkijkljklmklmnlmnomnopnopq") ==
              "248d6a61d20638b8e5c026930c3e6039a33ce45964ff2167f6ecedd419db06c1",
          "sha256 two-block message");
    std::uint8_t bytes[3] = {};
    Check(ddt::FromHex("00ff7A", bytes, 3) && bytes[0] == 0 && bytes[1] == 0xFF && bytes[2] == 0x7A, "hex decode");
    Check(!ddt::FromHex("00f", bytes, 3) && !ddt::FromHex("00ffzz", bytes, 3), "hex decode refuses bad input");
}

void TestChecksums() {
    Check(ddt::Crc32("123456789", 9) == 0xCBF43926u, "crc32 check value");
    const std::uint32_t part = ddt::Crc32("1234", 4);
    Check(ddt::Crc32("56789", 5, part) == 0xCBF43926u, "crc32 running");
    Check(ddt::Adler32("Wikipedia", 9) == 0x11E60398u, "adler32 Wikipedia");
}

bool Inflates(const std::uint8_t* z, std::size_t zsize, const char* sha, std::size_t plain_len, bool zlib_wrapper) {
    std::vector<std::uint8_t> out;
    std::string error;
    const bool ok = zlib_wrapper ? ddt::ZlibDecompress(z, zsize, out, plain_len, error)
                                 : ddt::InflateRaw(z, zsize, out, plain_len, error);
    return ok && out.size() == plain_len && Sha(out) == sha;
}

void TestInflate() {
    Check(Inflates(kZFixed, sizeof(kZFixed), kZFixedSha, kZFixedLen, true), "zlib fixed-Huffman block");
    Check(Inflates(kZDyn, sizeof(kZDyn), kZDynSha, kZDynLen, true), "zlib dynamic-Huffman block");
    Check(Inflates(kZStored, sizeof(kZStored), kZStoredSha, kZStoredLen, true), "zlib stored block");
    Check(Inflates(kRawDyn, sizeof(kRawDyn), kRawDynSha, kRawDynLen, false), "raw deflate dynamic block");
    std::vector<std::uint8_t> out;
    std::string error;
    Check(!ddt::ZlibDecompress(kZDyn, sizeof(kZDyn), out, kZDynLen - 1, error), "output cap is enforced");
    std::vector<std::uint8_t> broken(kZDyn, kZDyn + sizeof(kZDyn));
    broken[broken.size() - 1] ^= 0x55;  // Adler-32 trailer
    out.clear();
    Check(!ddt::ZlibDecompress(broken.data(), broken.size(), out, kZDynLen, error), "bad Adler-32 is refused");
    out.clear();
    Check(!ddt::ZlibDecompress(kZDyn, 10, out, kZDynLen, error), "truncated stream is refused");
}

void TestFpk() {
    ddt::FpkFile in;
    in.is_fpkd = true;
    ddt::FpkEntry a, b;
    a.data = {1, 2, 3, 4, 5};
    b.data = {};
    Check(ddt::SetFpkEntryPath(a, "/Assets/tpp/pack/test/a.fox2") && ddt::SetFpkEntryPath(b, "/Assets/tpp/pack/test/b.fox2"),
          "set entry path");
    in.entries = {a, b};
    in.references = {"/Assets/tpp/pack/resident/resident00.fpk"};
    std::vector<std::uint8_t> bytes;
    std::string error;
    Check(ddt::WriteFpk(in, bytes, error), "write FPK");
    Check(bytes.size() % 16 == 0, "FPK size is a multiple of 16");
    ddt::FpkFile out;
    Check(ddt::ParseFpk(bytes.data(), bytes.size(), out, error), "parse FPK");
    Check(out.is_fpkd && out.entries.size() == 2 && out.references == in.references, "FPK fields round trip");
    Check(out.entries[0].path == a.path && out.entries[0].data == a.data && out.entries[1].data.empty(), "FPK entries round trip");
    Check(out.entries[0].path_md5 == a.path_md5, "FPK path MD5 kept");
    std::vector<std::uint8_t> again;
    Check(ddt::WriteFpk(out, again, error) && again == bytes, "FPK rewrite is byte for byte the same");
    // Renaming an entry recomputes its MD5.
    ddt::FpkEntry renamed = a;
    ddt::SetFpkEntryPath(renamed, "/Assets/tpp/pack/test/renamed.fox2");
    Check(renamed.path_md5 != a.path_md5, "rename changes the path MD5");
    // Refusals.
    std::vector<std::uint8_t> bad = bytes;
    bad[0] = 'x';
    Check(!ddt::ParseFpk(bad.data(), bad.size(), out, error), "bad magic refused");
    bad = bytes;
    bad[10] ^= 1;
    Check(!ddt::ParseFpk(bad.data(), bad.size(), out, error), "wrong size field refused");
    Check(!ddt::ParseFpk(bytes.data(), 20, out, error), "short file refused");
    ddt::FpkFile empty_path;
    empty_path.entries.push_back(ddt::FpkEntry{});
    Check(!ddt::WriteFpk(empty_path, bytes, error), "empty entry path refused on write");
}

// --- FOX2: one entity, one String property, strings stored in the wrong (non first-use) order.
void Put16(std::vector<std::uint8_t>& v, std::size_t at, std::uint16_t x) {
    v[at] = static_cast<std::uint8_t>(x);
    v[at + 1] = static_cast<std::uint8_t>(x >> 8);
}
void Put32(std::vector<std::uint8_t>& v, std::size_t at, std::uint32_t x) {
    for (int i = 0; i < 4; ++i) v[at + i] = static_cast<std::uint8_t>(x >> (8 * i));
}
void Put64(std::vector<std::uint8_t>& v, std::size_t at, std::uint64_t x) {
    Put32(v, at, static_cast<std::uint32_t>(x));
    Put32(v, at + 4, static_cast<std::uint32_t>(x >> 32));
}
void AppendString(std::vector<std::uint8_t>& v, std::uint64_t hash, const std::string& text) {
    const std::size_t at = v.size();
    v.resize(at + 12 + text.size());
    Put64(v, at, hash);
    Put32(v, at + 8, static_cast<std::uint32_t>(text.size()));
    std::memcpy(v.data() + at + 12, text.data(), text.size());
}

constexpr std::uint64_t kHashClass = 0x1111, kHashProp = 0x2222, kHashValue = 0x3333;

std::vector<std::uint8_t> MakeFox2() {
    const std::size_t entity_at = 0x20, entity_size = 0x34 + 24;
    std::vector<std::uint8_t> v(entity_at + entity_size, 0);
    Put32(v, 0, 0x786F62F2);
    Put32(v, 4, 0x35);
    Put32(v, 8, 1);
    Put32(v, 12, static_cast<std::uint32_t>(v.size()));  // string table follows the entity
    Put32(v, 16, static_cast<std::uint32_t>(entity_at));
    std::uint8_t* e = v.data() + entity_at;
    Put16(v, entity_at, 0x34);
    std::memcpy(e + 6, "ent", 4);
    Put64(v, entity_at + 0x1C, kHashClass);
    Put16(v, entity_at + 0x24, 1);  // one static property
    Put32(v, entity_at + 0x28, 0x34);
    Put32(v, entity_at + 0x30, static_cast<std::uint32_t>(entity_size));
    const std::size_t prop = entity_at + 0x34;
    Put64(v, prop, kHashProp);
    v[prop + 8] = 11;  // String
    v[prop + 9] = 0;   // static array
    Put16(v, prop + 10, 1);
    Put16(v, prop + 12, 16);
    Put16(v, prop + 14, 24);
    Put64(v, prop + 16, kHashValue);
    // String table in "alphabetical" order: value, class, prop. First use is class, prop, value.
    AppendString(v, kHashValue, "Val");
    AppendString(v, kHashClass, "Cls");
    AppendString(v, kHashProp, "Prop");
    const std::size_t end0 = v.size();
    v.resize(end0 + 8, 0);
    v.resize((v.size() + 15) / 16 * 16, 0);
    const std::size_t marker = v.size();
    v.resize(marker + 5, 0);
    std::memcpy(v.data() + marker + 2, "end", 3);
    v.resize((v.size() + 15) / 16 * 16, 0);
    return v;
}

void TestFox2() {
    const std::vector<std::uint8_t> fox = MakeFox2();
    ddt::Fox2Strings strings;
    std::string error;
    Check(ddt::ParseFox2Strings(fox.data(), fox.size(), strings, error), "parse FOX2");
    Check(strings.table.size() == 3 && strings.first_use.size() == 3, "FOX2 counts");
    Check(strings.first_use == std::vector<std::uint64_t>({kHashClass, kHashProp, kHashValue}), "first-use order");
    std::vector<std::uint8_t> out;
    Check(ddt::RewriteFox2StringTable(fox.data(), fox.size(), out, error), "rewrite FOX2 string table");
    Check(out.size() == fox.size(), "rewrite keeps the size");
    Check(std::memcmp(out.data(), fox.data(), strings.table_offset) == 0, "entity data is byte for byte kept");
    ddt::Fox2Strings after;
    Check(ddt::ParseFox2Strings(out.data(), out.size(), after, error), "parse the rewritten FOX2");
    Check(after.table.size() == 3 && after.table[0].second == "Cls" && after.table[1].second == "Prop" &&
              after.table[2].second == "Val",
          "table is now in first-use order");
    std::vector<std::uint8_t> twice;
    Check(ddt::RewriteFox2StringTable(out.data(), out.size(), twice, error) && twice == out, "rewrite is idempotent");
    // A table string no entity uses is refused.
    std::vector<std::uint8_t> extra = fox;
    extra.resize(extra.size());  // rebuild with one more string before the terminator
    std::vector<std::uint8_t> head(fox.begin(), fox.begin() + strings.table_offset);
    AppendString(head, kHashValue, "Val");
    AppendString(head, kHashClass, "Cls");
    AppendString(head, kHashProp, "Prop");
    AppendString(head, 0x9999, "Orphan");
    head.resize(head.size() + 8, 0);
    head.resize((head.size() + 15) / 16 * 16, 0);
    const std::size_t m = head.size();
    head.resize(m + 5, 0);
    std::memcpy(head.data() + m + 2, "end", 3);
    head.resize((head.size() + 15) / 16 * 16, 0);
    Check(!ddt::RewriteFox2StringTable(head.data(), head.size(), out, error), "unreferenced string refused");
    std::vector<std::uint8_t> bad = fox;
    bad[0] = 0;
    Check(!ddt::ParseFox2Strings(bad.data(), bad.size(), strings, error), "bad FOX2 magic refused");
}

void TestQar(const char* keep_path) {
    const std::string text(2000, 'x');
    ddt::QarWriteEntry stored, packed, tiny;
    stored.hash = 0x522b497af5579ed6ull;
    for (int i = 0; i < 700; ++i) stored.plain.push_back(static_cast<std::uint8_t>((i * 7 + 3) % 251));
    packed.hash = 0xed53497af5579ed6ull;
    packed.plain.assign(kZFixedLen, 0);  // plain bytes are filled below from the vector
    {
        std::vector<std::uint8_t> out;
        std::string error;
        ddt::ZlibDecompress(kZFixed, sizeof(kZFixed), out, kZFixedLen, error);
        packed.plain = out;
        packed.zlib.assign(kZFixed, kZFixed + sizeof(kZFixed));
    }
    tiny.hash = 0x18e19c9e359926d7ull;  // same section key family is not needed; just a third entry
    tiny.plain = {'o', 'k'};
    std::vector<ddt::QarWriteEntry> entries = {stored, packed, tiny};
    std::vector<std::uint8_t> bytes;
    std::string error;
    Check(ddt::WriteQar(entries, ddt::kQarRuntimeFlags, bytes, error), "write QAR");
    Check(bytes.size() % 1024 == 0, "QAR size is 1024-aligned");
    // Made by test/qar_reference.py, an independent writer: a wrong constant cannot hide behind a round trip.
    Check(Sha(bytes) == "984bb43508c6274e357d77a1734dd1d8318c617a3c4f1e44231da5c91fd9fea2", "writer output equals the independent reference");

    ddt::QarReader reader;
    Check(reader.OpenMemory(bytes, error), "open QAR from memory");
    Check(reader.version() == 1 && reader.flags() == ddt::kQarRuntimeFlags && reader.entry_count() == 3, "QAR header");
    for (const auto& want : entries) {
        ddt::QarEntryInfo info;
        Check(reader.Find(want.hash, info, error) == ddt::QarReader::Lookup::found, "find entry by hash");
        std::vector<std::uint8_t> plain;
        Check(reader.Read(info, plain, 1u << 20, error) && plain == want.plain, "read entry back");
        Check(info.plain_size == want.plain.size() && (want.zlib.empty() ? info.stored_size == info.plain_size
                                                                          : info.stored_size == want.zlib.size()),
              "entry sizes");
    }
    ddt::QarEntryInfo info;
    Check(reader.Find(0x1234, info, error) == ddt::QarReader::Lookup::not_found, "missing hash is not_found");

    // The data on disk is scrambled: the plain bytes must not appear in the file.
    const std::string needle(reinterpret_cast<const char*>(stored.plain.data()), 16);
    const std::string haystack(reinterpret_cast<const char*>(bytes.data()), bytes.size());
    Check(haystack.find(needle) == std::string::npos, "entry data is scrambled on disk");

    // Scramble is its own inverse and works piecewise.
    std::vector<std::uint8_t> a(100);
    for (std::size_t i = 0; i < a.size(); ++i) a[i] = static_cast<std::uint8_t>(i);
    std::vector<std::uint8_t> whole = a, parts = a;
    ddt::QarScramble(whole.data(), whole.size(), 0xDA547CB2u, 0);
    ddt::QarScramble(parts.data(), 13, 0xDA547CB2u, 0);
    ddt::QarScramble(parts.data() + 13, 87, 0xDA547CB2u, 13);
    Check(whole == parts && whole != a, "scramble in pieces equals scramble at once");
    ddt::QarScramble(whole.data(), whole.size(), 0xDA547CB2u, 0);
    Check(whole == a, "scramble is its own inverse");

    // A damaged byte is caught by the MD5 check.
    std::vector<std::uint8_t> damaged = bytes;
    ddt::QarEntryInfo si;
    reader.Find(stored.hash, si, error);
    damaged[si.offset + 32 + 5] ^= 0x01;
    ddt::QarReader damaged_reader;
    std::vector<std::uint8_t> plain;
    Check(damaged_reader.OpenMemory(damaged, error) && damaged_reader.Find(stored.hash, si, error) == ddt::QarReader::Lookup::found &&
              !damaged_reader.Read(si, plain, 1u << 20, error),
          "damaged entry fails the MD5 check");
    Check(!reader.Read(si, plain, 100, error), "plain size above the cap is refused");

    // Writer refusals.
    std::vector<ddt::QarWriteEntry> dup = {stored, stored};
    Check(!ddt::WriteQar(dup, ddt::kQarRuntimeFlags, bytes, error), "duplicate hash refused");
    Check(!ddt::WriteQar(entries, 0x800, bytes, error), "unsupported layout flag refused");

    // Through a real file.
    std::vector<std::uint8_t> good;
    ddt::WriteQar(entries, ddt::kQarRuntimeFlags, good, error);
    const std::string path = (std::filesystem::temp_directory_path() / "jo-archive-test.dat").string();
    Check(ddt::WriteWholeFile(path, good.data(), good.size(), error), "write the archive to a file");
    ddt::QarReader from_file;
    Check(from_file.OpenFile(path, error), "open QAR from a file");
    Check(from_file.Find(tiny.hash, info, error) == ddt::QarReader::Lookup::found && from_file.Read(info, plain, 64, error) &&
              plain == tiny.plain,
          "read an entry through the file");
    std::vector<std::uint8_t> back;
    Check(ddt::ReadWholeFile(path, back, 1u << 20, error) && back == good, "whole-file read matches");
    Check(!ddt::ReadWholeFile(path, back, 10, error), "whole-file read honours the size cap");
    if (keep_path) ddt::WriteWholeFile(keep_path, good.data(), good.size(), error);  // sample for the CLI smoke test
    std::filesystem::remove(path);
    ddt::QarReader missing;
    Check(!missing.OpenFile((std::filesystem::temp_directory_path() / "jo-archive-no-such.dat").string(), error),
          "missing file is an error");
    Check(!reader.OpenMemory(std::vector<std::uint8_t>(64, 0), error), "not a QAR is refused");
}

}  // namespace

int main(int argc, char** argv) {
    TestDigests();
    TestChecksums();
    TestInflate();
    TestFpk();
    TestFox2();
    TestQar(argc > 1 ? argv[1] : nullptr);
    std::printf("archive tests: %d passed, %d failed\n", g_pass, g_fail);
    return g_fail ? 1 : 0;
}
