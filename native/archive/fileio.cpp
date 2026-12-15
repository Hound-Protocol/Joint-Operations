// SPDX-License-Identifier: GPL-3.0-only WITH LicenseRef-JO-Steamworks-MGSV-exception
// Copyright (C) 2026 Hound Protocol and contributors
#include "fileio.hpp"

#include <cstdio>
#include <filesystem>

namespace ddt {

bool ReadOnlyFile::Open(const std::string& path, std::string& error) {
    Close();
    in_.open(std::filesystem::u8path(path), std::ios::binary);
    if (!in_) {
        error = "cannot open " + path;
        return false;
    }
    in_.seekg(0, std::ios::end);
    const std::streamoff end = in_.tellg();
    if (end < 0) {
        error = "cannot get the size of " + path;
        Close();
        return false;
    }
    size_ = static_cast<std::uint64_t>(end);
    in_.clear();
    return true;
}

void ReadOnlyFile::Close() {
    if (in_.is_open()) in_.close();
    in_.clear();
    size_ = 0;
}

bool ReadOnlyFile::ReadAt(std::uint64_t offset, void* buffer, std::size_t size, std::string& error) const {
    if (!in_.is_open()) {
        error = "file is not open";
        return false;
    }
    if (offset > size_ || size > size_ - offset) {
        error = "read past the end of the file";
        return false;
    }
    if (size == 0) return true;
    in_.clear();
    in_.seekg(static_cast<std::streamoff>(offset), std::ios::beg);
    in_.read(static_cast<char*>(buffer), static_cast<std::streamsize>(size));
    if (static_cast<std::size_t>(in_.gcount()) != size) {
        in_.clear();
        error = "short read";
        return false;
    }
    return true;
}

bool FileExists(const std::string& path) {
    std::error_code ec;
    return std::filesystem::is_regular_file(std::filesystem::u8path(path), ec);
}

bool ReadWholeFile(const std::string& path, std::vector<std::uint8_t>& out, std::uint64_t max_size, std::string& error) {
    out.clear();
    ReadOnlyFile file;
    if (!file.Open(path, error)) return false;
    if (file.size() > max_size) {
        error = path + " is larger than allowed";
        return false;
    }
    out.resize(static_cast<std::size_t>(file.size()));
    if (!out.empty() && !file.ReadAt(0, out.data(), out.size(), error)) {
        out.clear();
        return false;
    }
    return true;
}

bool WriteWholeFile(const std::string& path, const void* data, std::size_t size, std::string& error) {
    const std::string temp = path + ".tmp";
    {
        std::ofstream o(std::filesystem::u8path(temp), std::ios::binary | std::ios::trunc);
        if (!o) {
            error = "cannot create " + temp;
            return false;
        }
        if (size) o.write(static_cast<const char*>(data), static_cast<std::streamsize>(size));
        o.flush();
        if (!o) {
            error = "cannot write " + temp;
            o.close();
            std::remove(temp.c_str());
            return false;
        }
    }
    std::error_code ec;
    std::filesystem::rename(std::filesystem::u8path(temp), std::filesystem::u8path(path), ec);
    if (ec) {
        // Windows will not rename over an existing file with some libraries: remove then retry.
        std::filesystem::remove(std::filesystem::u8path(path), ec);
        ec.clear();
        std::filesystem::rename(std::filesystem::u8path(temp), std::filesystem::u8path(path), ec);
        if (ec) {
            error = "cannot move " + temp + " into place";
            std::remove(temp.c_str());
            return false;
        }
    }
    return true;
}

}  // namespace ddt
