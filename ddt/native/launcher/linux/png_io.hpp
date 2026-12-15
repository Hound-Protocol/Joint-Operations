// SPDX-License-Identifier: GPL-3.0-or-later
// Joint Operations launcher, native Linux build: the logo (PNG in, RGBA out) and the screenshots (RGBA in, PNG out),
// on the launcher's own inflate and CRC-32. No image library.
#pragma once
#include <cstdint>
#include <string>
#include <vector>

namespace ddt::linuxui {

// 8-bit RGB or RGBA, not interlaced. False (and `error`) for anything else.
bool DecodePng(const unsigned char* data, std::size_t size, int& width, int& height, std::vector<std::uint8_t>& rgba, std::string& error);
// Top-down RGBA to a PNG file's bytes (stored deflate blocks: big, but simple and exact).
std::vector<std::uint8_t> EncodePng(const std::uint8_t* rgba, int width, int height);

}  // namespace ddt::linuxui
