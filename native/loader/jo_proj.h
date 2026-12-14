// SPDX-License-Identifier: GPL-3.0-only WITH LicenseRef-JO-Steamworks-MGSV-exception
// Copyright (C) 2026 Hound Protocol and contributors
// Probe 7: the picture maths of the partner marker, on its own so it can be tested on any computer without the game.
// No Windows calls in here. The camera is a position and a direction of length 1; the world's up is +y; right is
// forward x up (right-handed, found in 6-2I). The game stores the camera's focal length for a 24 x 36 mm lens and locks
// the field of view across the picture's width (the FOV mods' source, and 6-2J's player object: +0x110 is 21.0 in play,
// 22.0 aiming, 36.0 with the iDroid open), so half the picture's width is 18 mm / focal length, whatever the shape of the window.
#pragma once
#include <cmath>

struct JpCam { float pos[3], fwd[3]; };

// tan of half the horizontal field of view for a focal length (mm, 24 x 36 lens: the half width is 18)
static inline float jpTanHalfH(float focal) { return 18.f / focal; }
static inline float jpHFovDeg(float focal) { return 2.f * atanf(jpTanHalfH(focal)) * 57.29578f; }
static inline float jpFocalFromTan(float tanHalfH) { return tanHalfH > 1e-4f ? 18.f / tanHalfH : 0.f; }
// 6-2J guessed a vertical field of view; this turns one into the same thing (for the manual fallback)
static inline float jpTanHalfHFromV(float vfovDeg, float aspect) { return tanf(vfovDeg * 0.5f * 3.14159265f / 180.f) * aspect; }

// Is this focal length one the marker should be drawn for? The known values are 20.8 to 32 (riding, play, aim, hiding, CQC);
// 36 is the iDroid; anything far outside is a zoom (binoculars, scope) or not a number, and the marker is hidden.
static inline bool jpFocalDrawable(float f) { return std::isfinite(f) && f >= 15.f && f <= 34.f; }

// A point in the camera's own axes: x to the right, y up, z ahead
static inline bool jpRel(const JpCam &c, const float t[3], bool flip, float *x, float *y, float *z) {
    float d[3] = { t[0] - c.pos[0], t[1] - c.pos[1], t[2] - c.pos[2] }, up0[3] = { 0, 1, 0 };
    float r[3] = { c.fwd[1] * up0[2] - c.fwd[2] * up0[1], c.fwd[2] * up0[0] - c.fwd[0] * up0[2], c.fwd[0] * up0[1] - c.fwd[1] * up0[0] };
    float rl = sqrtf(r[0] * r[0] + r[1] * r[1] + r[2] * r[2]); if (rl < 1e-4f) return false;
    for (int k = 0; k < 3; k++) r[k] /= rl;
    if (flip) for (int k = 0; k < 3; k++) r[k] = -r[k];
    float u[3] = { c.fwd[1] * r[2] - c.fwd[2] * r[1], c.fwd[2] * r[0] - c.fwd[0] * r[2], c.fwd[0] * r[1] - c.fwd[1] * r[0] };
    float ul = sqrtf(u[0] * u[0] + u[1] * u[1] + u[2] * u[2]); if (ul < 1e-4f) return false;
    for (int k = 0; k < 3; k++) u[k] /= ul;
    if (u[1] < 0) for (int k = 0; k < 3; k++) u[k] = -u[k];
    *x = d[0] * r[0] + d[1] * r[1] + d[2] * r[2]; *y = d[0] * u[0] + d[1] * u[1] + d[2] * u[2]; *z = d[0] * c.fwd[0] + d[1] * c.fwd[1] + d[2] * c.fwd[2];
    return true;
}
// A point in the world -> a place on the picture (0..1 across and down); behind: it is behind the camera.
// tanHalfH: tan of half the horizontal field of view. aspect: width / height of the picture.
static inline bool jpProject(const JpCam &c, const float t[3], float aspect, float tanHalfH, bool flip, float *sx, float *sy, bool *behind) {
    float x, y, z; if (!(aspect > 0.1f) || !(tanHalfH > 1e-3f) || !jpRel(c, t, flip, &x, &y, &z)) return false;
    *behind = z <= 0.2f; float zz = *behind ? 0.2f : z, tv = tanHalfH / aspect;
    *sx = 0.5f + (x / zz) / (2 * tanHalfH); *sy = 0.5f - (y / zz) / (2 * tv);
    if (*behind) *sx = x >= 0 ? 2.f : -1.f;
    return true;
}
