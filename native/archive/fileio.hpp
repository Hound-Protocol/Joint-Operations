// SPDX-License-Identifier: GPL-3.0-only WITH LicenseRef-JO-Steamworks-MGSV-exception
// Copyright (C) 2026 Hound Protocol and contributors
// Portable file helpers (Linux and Windows): read-only positioned reads with 64-bit offsets
// (game archives are larger than 2 GB) and whole-file read/write. Paths are UTF-8.
// Written for this project; the interface follows the one the adopted QAR code expects.
#pragma once
#include <cstddef>
#include <cstdint>
#include <fstream>
#include <string>
#include <vector>

namespace ddt {

// Read-only. Never opens for writing.
class ReadOnlyFile {
public:
    bool Open(const std::string& path, std::string& error);
    void Close();
    bool is_open() const { return in_.is_open(); }
    std::uint64_t size() const { return size_; }
    // Reads exactly `size` bytes at `offset`; fails on a short read.
    bool ReadAt(std::uint64_t offset, void* buffer, std::size_t size, std::string& error) const;

private:
    mutable std::ifstream in_;
    std::uint64_t size_ = 0;
};

bool FileExists(const std::string& path);
bool ReadWholeFile(const std::string& path, std::vector<std::uint8_t>& out, std::uint64_t max_size, std::string& error);
// Writes to "<path>.tmp", then renames over `path`. Never leaves a half-written `path`.
bool WriteWholeFile(const std::string& path, const void* data, std::size_t size, std::string& error);

}  // namespace ddt
