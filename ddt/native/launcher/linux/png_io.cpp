// SPDX-License-Identifier: GPL-3.0-or-later
#include "png_io.hpp"

#include <cstdlib>
#include <cstring>

#include "launcher/crc32.hpp"
#include "launcher/inflate.hpp"

namespace ddt::linuxui {

namespace {
std::uint32_t Be32(const unsigned char* p) { return (std::uint32_t{p[0]} << 24) | (std::uint32_t{p[1]} << 16) | (std::uint32_t{p[2]} << 8) | p[3]; }
void PutBe32(std::vector<std::uint8_t>& v, std::uint32_t x) {
    for (int i = 3; i >= 0; --i) v.push_back(static_cast<std::uint8_t>(x >> (8 * i)));
}
void PutChunk(std::vector<std::uint8_t>& out, const char* type, const std::vector<std::uint8_t>& body) {
    PutBe32(out, static_cast<std::uint32_t>(body.size()));
    std::vector<std::uint8_t> typed(type, type + 4);
    typed.insert(typed.end(), body.begin(), body.end());
    out.insert(out.end(), typed.begin(), typed.end());
    PutBe32(out, Crc32(typed.data(), typed.size()));
}
int Paeth(int a, int b, int c) {
    const int p = a + b - c, pa = std::abs(p - a), pb = std::abs(p - b), pc = std::abs(p - c);
    return pa <= pb && pa <= pc ? a : (pb <= pc ? b : c);
}
}  // namespace

bool DecodePng(const unsigned char* data, std::size_t size, int& width, int& height, std::vector<std::uint8_t>& rgba, std::string& error) {
    static const unsigned char sig[8] = {0x89, 'P', 'N', 'G', 0x0D, 0x0A, 0x1A, 0x0A};
    if (size < 33 || std::memcmp(data, sig, 8) != 0) { error = "not a PNG"; return false; }
    std::vector<std::uint8_t> idat;
    int channels = 0;
    std::size_t at = 8;
    while (at + 12 <= size) {
        const std::uint32_t len = Be32(data + at);
        const char* type = reinterpret_cast<const char*>(data + at + 4);
        if (at + 12 + len > size) { error = "truncated PNG"; return false; }
        const unsigned char* body = data + at + 8;
        if (std::memcmp(type, "IHDR", 4) == 0 && len >= 13) {
            width = static_cast<int>(Be32(body));
            height = static_cast<int>(Be32(body + 4));
            if (body[8] != 8 || (body[9] != 2 && body[9] != 6) || body[12] != 0) { error = "unsupported PNG (need 8-bit RGB/RGBA, not interlaced)"; return false; }
            channels = body[9] == 6 ? 4 : 3;
        } else if (std::memcmp(type, "IDAT", 4) == 0) {
            idat.insert(idat.end(), body, body + len);
        } else if (std::memcmp(type, "IEND", 4) == 0) {
            break;
        }
        at += 12 + len;
    }
    if (width <= 0 || height <= 0 || width > 8192 || height > 8192 || channels == 0) { error = "bad PNG size"; return false; }
    const std::size_t stride = static_cast<std::size_t>(width) * channels;
    std::vector<std::uint8_t> raw;
    if (!ZlibDecompress(idat.data(), idat.size(), raw, (stride + 1) * static_cast<std::size_t>(height), error)) return false;
    if (raw.size() != (stride + 1) * static_cast<std::size_t>(height)) { error = "PNG data has the wrong size"; return false; }
    std::vector<std::uint8_t> pixels(stride * static_cast<std::size_t>(height));
    for (int y = 0; y < height; ++y) {
        const std::uint8_t filter = raw[static_cast<std::size_t>(y) * (stride + 1)];
        const std::uint8_t* in = &raw[static_cast<std::size_t>(y) * (stride + 1) + 1];
        std::uint8_t* row = &pixels[static_cast<std::size_t>(y) * stride];
        const std::uint8_t* up = y ? row - stride : nullptr;
        for (std::size_t x = 0; x < stride; ++x) {
            const int a = x >= static_cast<std::size_t>(channels) ? row[x - channels] : 0;
            const int b = up ? up[x] : 0;
            const int c = (up && x >= static_cast<std::size_t>(channels)) ? up[x - channels] : 0;
            int v = in[x];
            switch (filter) {
                case 0: break;
                case 1: v += a; break;
                case 2: v += b; break;
                case 3: v += (a + b) / 2; break;
                case 4: v += Paeth(a, b, c); break;
                default: error = "bad PNG filter"; return false;
            }
            row[x] = static_cast<std::uint8_t>(v);
        }
    }
    rgba.assign(static_cast<std::size_t>(width) * height * 4, 255);
    for (std::size_t i = 0; i < static_cast<std::size_t>(width) * height; ++i)
        for (int k = 0; k < channels; ++k) rgba[i * 4 + k] = pixels[i * channels + k];
    return true;
}

std::vector<std::uint8_t> EncodePng(const std::uint8_t* rgba, int width, int height) {
    std::vector<std::uint8_t> raw;
    raw.reserve((static_cast<std::size_t>(width) * 4 + 1) * height);
    for (int y = 0; y < height; ++y) {
        raw.push_back(0);
        raw.insert(raw.end(), rgba + static_cast<std::size_t>(y) * width * 4, rgba + static_cast<std::size_t>(y + 1) * width * 4);
    }
    std::vector<std::uint8_t> z = {0x78, 0x01};
    for (std::size_t at = 0; at < raw.size() || at == 0;) {
        const std::size_t n = std::min<std::size_t>(65535, raw.size() - at);
        const bool last = at + n >= raw.size();
        z.push_back(last ? 1 : 0);
        z.push_back(static_cast<std::uint8_t>(n & 0xFF));
        z.push_back(static_cast<std::uint8_t>(n >> 8));
        z.push_back(static_cast<std::uint8_t>(~n & 0xFF));
        z.push_back(static_cast<std::uint8_t>((~n >> 8) & 0xFF));
        z.insert(z.end(), raw.begin() + static_cast<std::ptrdiff_t>(at), raw.begin() + static_cast<std::ptrdiff_t>(at + n));
        at += n;
        if (last) break;
    }
    PutBe32(z, Adler32(raw.data(), raw.size()));
    std::vector<std::uint8_t> out = {0x89, 'P', 'N', 'G', 0x0D, 0x0A, 0x1A, 0x0A};
    std::vector<std::uint8_t> ihdr;
    PutBe32(ihdr, static_cast<std::uint32_t>(width));
    PutBe32(ihdr, static_cast<std::uint32_t>(height));
    ihdr.insert(ihdr.end(), {8, 6, 0, 0, 0});
    PutChunk(out, "IHDR", ihdr);
    PutChunk(out, "IDAT", z);
    PutChunk(out, "IEND", {});
    return out;
}

}  // namespace ddt::linuxui
