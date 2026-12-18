// SPDX-License-Identifier: GPL-3.0-only
// Copyright (c) 2026 Hound Protocol
#include "mgscoop/hud_lean.hpp"
#include <cmath>
#include <cstdio>
#include <cstdlib>

namespace {
unsigned checks = 0;
void Check(bool value, const char* what) {
    ++checks;
    if (!value) { std::fprintf(stderr, "failed check %u: %s\n", checks, what); std::exit(1); }
}
bool Near(float a, float b, float eps = 0.01f) { return std::fabs(a - b) <= eps; }
using mgscoop::hud_lean::Warp;
using mgscoop::hud_lean::Apply;
} // namespace

int main() {
    // The series sin and cos agree with the library at the shipped angle.
    {
        const Warp w{0.0f, false, 0.0f, 1.0f, 9.0f};
        float x = 1000.0f, y = 0.0f;
        Apply(w, x, y);
        const float a = 9.0f * mgscoop::hud_lean::kPi / 180.0f;
        const float s = 1.0f / (1.0f + 1000.0f * std::sin(a) / 1000.0f);
        Check(Near(x, 1000.0f * std::cos(a) * s, 0.05f), "x matches the closed form at 9 degrees");
    }
    // A point on the outer edge and on the pivot line stays where it is.
    {
        const Warp w{48.0f, false, 300.0f, 0.8f, 9.0f};
        float x = 48.0f, y = 300.0f;
        Apply(w, x, y);
        Check(Near(x, 48.0f) && Near(y, 300.0f), "edge point on the pivot stays");
        x = 48.0f; y = 100.0f;
        Apply(w, x, y);
        Check(Near(x, 48.0f) && Near(y, 100.0f), "outer edge keeps its full height");
    }
    // The CSS numbers: SYNC 262 units wide at u = 1: inner edge x = 248.6, height ratio 0.9606.
    {
        const Warp w{0.0f, false, 100.0f, 1.0f, 9.0f};
        float x = 262.0f, y = 0.0f;
        Apply(w, x, y);
        Check(Near(x, 248.6f, 0.2f), "SYNC inner edge x");
        Check(Near(y, 100.0f - 100.0f * 0.9606f, 0.2f), "SYNC inner edge above the pivot moves toward it");
        float x2 = 262.0f, y2 = 200.0f;
        Apply(w, x2, y2);
        Check(Near(y2 - 100.0f, 100.0f * 0.9606f, 0.2f), "SYNC inner edge below the pivot moves toward it");
    }
    // Zero angle and a bad scale are the identity.
    {
        float x = 300.0f, y = 40.0f;
        Apply(Warp{0.0f, false, 0.0f, 1.0f, 0.0f}, x, y);
        Check(x == 300.0f && y == 40.0f, "zero angle");
        Apply(Warp{0.0f, false, 0.0f, 0.0f, 9.0f}, x, y);
        Check(x == 300.0f && y == 40.0f, "zero scale");
    }
    // Right panels mirror left panels.
    {
        const Warp l{100.0f, false, 50.0f, 1.0f, 9.0f}, r{1820.0f, true, 50.0f, 1.0f, 9.0f};
        float lx = 100.0f + 400.0f, ly = 0.0f, rx = 1820.0f - 400.0f, ry = 0.0f;
        Apply(l, lx, ly);
        Apply(r, rx, ry);
        Check(Near(lx - 100.0f, 1820.0f - rx) && Near(ly, ry), "right panel mirrors the left one");
        Check(rx > 1420.0f, "a right panel's inner point moves toward its outer edge");
    }
    // The warp scales with the HUD unit: twice the unit and twice the distances give twice the result.
    {
        float x1 = 200.0f, y1 = 30.0f, x2 = 400.0f, y2 = 60.0f;
        Apply(Warp{0.0f, false, 50.0f, 1.0f, 9.0f}, x1, y1);
        Apply(Warp{0.0f, false, 100.0f, 2.0f, 9.0f}, x2, y2);
        Check(Near(x2, x1 * 2.0f, 0.05f) && Near(y2, y1 * 2.0f, 0.05f), "warp is scale-invariant");
    }
    // Monotone: a point farther inside never ends up farther out than a nearer one.
    {
        const Warp w{0.0f, false, 0.0f, 1.0f, 9.0f};
        float prev = -1.0f;
        for (int i = 0; i <= 640; i += 8) {
            float x = static_cast<float>(i), y = 0.0f;
            Apply(w, x, y);
            Check(x > prev, "x stays in order");
            prev = x;
        }
    }
    std::printf("hud_lean_tests: %u checks passed\n", checks);
    return 0;
}
