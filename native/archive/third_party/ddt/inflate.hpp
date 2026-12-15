// Adapted from Diamond Dogs Together (https://github.com/TrollTaylor/diamond-dogs-together, commit 047e87ed43fc66a620dcdc921ed1c6d240ee9a4c),
// code written by its author Taylor (TrollTaylor), used with his permission (ADR 0040). No licence file upstream.
// Changes by Hound Protocol: include paths; Win32/BCrypt helpers replaced by the portable ones in ../../fileio and ../../digest
// (qar only: paths are UTF-8 std::string). Logic unchanged. See ../NOTICE.md.
// Project-authored DEFLATE decoder written from RFC 1951 (raw deflate) and
// RFC 1950 (zlib wrapper). No third-party code.
#pragma once
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace ddt {

// Decodes a raw DEFLATE stream and appends the result to `out`. Refuses to
// produce more than `max_output` bytes (bomb guard). `consumed`, when given,
// receives the number of input bytes used up to the end of the final block.
bool InflateRaw(const std::uint8_t* src, std::size_t size, std::vector<std::uint8_t>& out, std::size_t max_output,
                std::string& error, std::size_t* consumed = nullptr);

// Decodes a zlib stream (RFC 1950): checks the header, refuses a preset
// dictionary and verifies the Adler-32 trailer.
bool ZlibDecompress(const std::uint8_t* src, std::size_t size, std::vector<std::uint8_t>& out, std::size_t max_output,
                    std::string& error);

}  // namespace ddt
