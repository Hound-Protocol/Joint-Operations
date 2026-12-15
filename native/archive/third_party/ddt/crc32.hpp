// Adapted from Diamond Dogs Together (https://github.com/TrollTaylor/diamond-dogs-together, commit 047e87ed43fc66a620dcdc921ed1c6d240ee9a4c),
// code written by its author Taylor (TrollTaylor), used with his permission (ADR 0040). No licence file upstream.
// Changes by Hound Protocol: include paths; Win32/BCrypt helpers replaced by the portable ones in ../../fileio and ../../digest
// (qar only: paths are UTF-8 std::string). Logic unchanged. See ../NOTICE.md.
// Project-authored. CRC-32 (ISO-HDLC / zip: reflected polynomial 0xEDB88320,
// initial value and final XOR 0xFFFFFFFF) and Adler-32 (RFC 1950).
#pragma once
#include <cstddef>
#include <cstdint>

namespace ddt {

// Pass the previous result as `crc` to continue a running checksum.
std::uint32_t Crc32(const void* data, std::size_t size, std::uint32_t crc = 0);
std::uint32_t Adler32(const void* data, std::size_t size, std::uint32_t adler = 1);

}  // namespace ddt
