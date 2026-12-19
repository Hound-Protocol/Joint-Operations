// SPDX-License-Identifier: GPL-3.0-only
// Copyright (c) 2026 Hound Protocol
//
// Host checks of the overlay colour conversion (srgb_color.hpp): colours are authored in sRGB (the HUD simulator) and an
// sRGB game frame reads them as linear light, so they must be converted first.
#include <cstdint>
#include <cstdio>

#include "mgscoop/srgb_color.hpp"

namespace {
int failed = 0, total = 0;
void Check(bool ok, const char* what) { ++total; if (!ok) { ++failed; std::printf("failed check %d: %s\n", total, what); } }
}  // namespace

int main() {
    using namespace mgscoop::srgb_color;
    Check(SrgbToLinear8(0) == 0 && SrgbToLinear8(255) == 255, "ends stay");
    // The HUD panel fill (10,18,20) over a sRGB frame: linear values are about (1,1,2)/255 of full light... in 8 bits.
    Check(SrgbToLinear8(10) == 1 && SrgbToLinear8(18) == 2 && SrgbToLinear8(20) == 2, "panel fill is much darker in linear");
    Check(SrgbToLinear8(128) == 55 && SrgbToLinear8(233) == 208 && SrgbToLinear8(242) == 226, "mid and light values");
    bool mono = true;
    for (int i = 1; i < 256; ++i) if (SrgbToLinear8(static_cast<std::uint8_t>(i)) < SrgbToLinear8(static_cast<std::uint8_t>(i - 1))) mono = false;
    Check(mono, "monotonic");
    // ImGui packs ABGR: alpha is never changed.
    const std::uint32_t in = (184u << 24) | (20u << 16) | (18u << 8) | 10u;
    const std::uint32_t out = LinearizeColor(in);
    Check((out >> 24) == 184u, "alpha kept");
    Check((out & 0xFFu) == 1u && ((out >> 8) & 0xFFu) == 2u && ((out >> 16) & 0xFFu) == 2u, "rgb converted");
    Check(LinearizeColor(0u) == 0u && LinearizeColor(0xFFFFFFFFu) == 0xFFFFFFFFu, "black and white");
    std::printf("%d srgb colour checks passed; pure function, no game calls\n", total - failed);
    return failed ? 1 : 0;
}
