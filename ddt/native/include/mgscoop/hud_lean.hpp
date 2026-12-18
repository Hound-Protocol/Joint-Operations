// SPDX-License-Identifier: GPL-3.0-only
// Copyright (c) 2026 Hound Protocol
//
// MultiHUD lean: a gentle perspective tilt toward the screen centre, so the panels sit like the game's own cards.
// A pure function (no ImGui, no game): it maps a point of a panel as the HUD simulator's CSS does
// (`perspective(1000px) rotateY(a)`, panel units scaled by u). The overlay applies it to the vertices of a panel after
// the panel is drawn.
#pragma once

namespace mgscoop::hud_lean {

inline constexpr float kDefaultAngleDeg = 9.0f;     // SYNC, status, toasts, chat
inline constexpr float kPerspective = 1000.0f;      // panel units
inline constexpr float kPi = 3.14159265358979f;

struct Warp {
    float edge_x;      // screen x of the panel's outer edge (left edge of a left panel, right edge of a right panel)
    bool from_right;   // true when the panel sits at the right of the screen (it leans left)
    float pivot_y;     // screen y that keeps its height (top edge, or the panel's vertical centre)
    float u;           // panel unit in screen pixels (the HUD scale)
    float angle_deg;   // lean angle; 0 leaves every point where it is
};

// Maps one screen point of the panel. A point on the outer edge keeps its x; the farther inside a point is, the more it
// moves toward the edge and toward the pivot line (the inner edge is shorter, as in the simulator).
inline void Apply(const Warp& w, float& x, float& y) noexcept {
    if (!(w.u > 0.0f) || w.angle_deg == 0.0f) return;
    const float a = w.angle_deg * (kPi / 180.0f);
    // Taylor series: this header needs no <cmath> and stays constexpr-friendly for tests.
    const float a2 = a * a;
    const float sin_a = a * (1.0f - a2 / 6.0f * (1.0f - a2 / 20.0f * (1.0f - a2 / 42.0f)));
    const float cos_a = 1.0f - a2 / 2.0f * (1.0f - a2 / 12.0f * (1.0f - a2 / 30.0f));
    const float inward = (w.from_right ? (w.edge_x - x) : (x - w.edge_x)) / w.u;  // panel units, into the panel
    const float s = 1.0f / (1.0f + inward * sin_a / kPerspective);
    const float moved = inward * cos_a * s * w.u;
    x = w.from_right ? (w.edge_x - moved) : (w.edge_x + moved);
    y = w.pivot_y + (y - w.pivot_y) * s;
}

} // namespace mgscoop::hud_lean
