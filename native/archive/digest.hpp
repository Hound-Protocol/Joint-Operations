// SPDX-License-Identifier: GPL-3.0-only WITH LicenseRef-JO-Steamworks-MGSV-exception
// Copyright (C) 2026 Hound Protocol and contributors
// MD5 (RFC 1321) and SHA-256 (FIPS 180-4), written for this project, portable (no Windows API).
// The adopted archive code (third_party/ddt) calls Md5(); the tools use Sha256 and ToHex.
#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <string>

namespace ddt {

using Md5Digest = std::array<std::uint8_t, 16>;
using Sha256Digest = std::array<std::uint8_t, 32>;

bool Md5(const void* data, std::size_t size, Md5Digest& out);
bool Sha256(const void* data, std::size_t size, Sha256Digest& out);

std::string ToHex(const std::uint8_t* data, std::size_t size);  // lowercase
template <std::size_t N>
std::string ToHex(const std::array<std::uint8_t, N>& digest) { return ToHex(digest.data(), N); }
// Accepts upper or lower case; false unless `hex` is exactly 2*size hex digits.
bool FromHex(const std::string& hex, std::uint8_t* out, std::size_t size);

}  // namespace ddt
