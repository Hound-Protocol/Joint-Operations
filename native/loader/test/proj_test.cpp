// SPDX-License-Identifier: GPL-3.0-only WITH LicenseRef-JO-Steamworks-MGSV-exception
// Copyright (C) 2026 Hound Protocol and contributors
// Host test for jo_proj.h (run: native/loader/test/run.sh). No game, no Windows.
#include <cstdio>
#include <cstdlib>
#include <initializer_list>
#include "../jo_proj.h"
static int fails = 0;
#define CHECK(c) do { if (!(c)) { printf("FAIL line %d: %s\n", __LINE__, #c); fails++; } } while (0)
static bool near_(float a, float b, float e) { return fabsf(a - b) <= e; }
int main() {
    // focal length -> field of view: 21 mm is about 81 degrees across, 36 about 53
    CHECK(near_(jpHFovDeg(21.f), 81.2f, 0.3f)); CHECK(near_(jpHFovDeg(36.f), 53.1f, 0.3f)); CHECK(near_(jpTanHalfH(21.f), 0.857f, 0.001f));
    CHECK(near_(jpFocalFromTan(jpTanHalfH(22.f)), 22.f, 0.01f));
    // drawable range: the known game values yes, the iDroid and zoom no
    CHECK(jpFocalDrawable(21.f) && jpFocalDrawable(22.f) && jpFocalDrawable(20.8f) && jpFocalDrawable(26.f) && jpFocalDrawable(32.f));
    CHECK(!jpFocalDrawable(36.f) && !jpFocalDrawable(60.f) && !jpFocalDrawable(0.f) && !jpFocalDrawable(NAN) && !jpFocalDrawable(INFINITY));
    JpCam c = { { 0, 1.7f, 0 }, { 0, 0, 1 } };   // looking along +z
    float sx, sy; bool behind; float th = jpTanHalfH(21.f);
    // straight ahead at head height: the middle of the picture
    float a[3] = { 0, 1.7f, 10 }; CHECK(jpProject(c, a, 16.f / 9.f, th, false, &sx, &sy, &behind) && !behind && near_(sx, .5f, 1e-4f) && near_(sy, .5f, 1e-4f));
    // right of straight ahead = right of the picture (forward x up: with forward +z, right is -x in this right-handed world)
    float r[3] = { -3, 1.7f, 10 }; CHECK(jpProject(c, r, 16.f / 9.f, th, false, &sx, &sy, &behind) && sx > .5f);
    float l[3] = { 3, 1.7f, 10 }; CHECK(jpProject(c, l, 16.f / 9.f, th, false, &sx, &sy, &behind) && sx < .5f);
    // flip mirrors it
    CHECK(jpProject(c, r, 16.f / 9.f, th, true, &sx, &sy, &behind) && sx < .5f);
    // up in the world = up on the picture (smaller sy)
    float u[3] = { 0, 4.f, 10 }; CHECK(jpProject(c, u, 16.f / 9.f, th, false, &sx, &sy, &behind) && sy < .5f);
    // a point exactly at the horizontal edge: tan = half width, for any aspect
    for (float asp : { 4.f / 3.f, 16.f / 9.f, 21.f / 9.f, 32.f / 9.f }) {
        float z = 10.f, x = -th * z; float e[3] = { x, 1.7f, z };   // right edge (x negative = right)
        CHECK(jpProject(c, e, asp, th, false, &sx, &sy, &behind) && near_(sx, 1.f, 1e-4f));
        float ve[3] = { 0, 1.7f + (th / asp) * z, z };           // top edge
        CHECK(jpProject(c, ve, asp, th, false, &sx, &sy, &behind) && near_(sy, 0.f, 1e-4f));
    }
    // behind the camera: pinned to the side the point is on
    float b[3] = { -3, 1.7f, -10 }; CHECK(jpProject(c, b, 16.f / 9.f, th, false, &sx, &sy, &behind) && behind && sx == 2.f);
    float b2[3] = { 3, 1.7f, -10 }; CHECK(jpProject(c, b2, 16.f / 9.f, th, false, &sx, &sy, &behind) && behind && sx == -1.f);
    // looking straight up: no right vector, no picture (no division by zero)
    JpCam up = { { 0, 1, 0 }, { 0, 1, 0 } }; CHECK(!jpProject(up, a, 16.f / 9.f, th, false, &sx, &sy, &behind));
    // bad inputs
    CHECK(!jpProject(c, a, 0.f, th, false, &sx, &sy, &behind)); CHECK(!jpProject(c, a, 1.7f, 0.f, false, &sx, &sy, &behind));
    // the drift the test bot showed: a marker on a fixed world spot, camera turned 30 degrees: it must move by the right amount.
    // Turn the camera right by 30 degrees (forward rotates towards -x): a spot straight ahead should land left of the middle by tan(30)/(2*th).
    float ang = 30.f * 3.14159265f / 180.f; JpCam t = { { 0, 1.7f, 0 }, { -sinf(ang), 0, cosf(ang) } };
    float s[3] = { 0, 1.7f, 10 }; CHECK(jpProject(t, s, 16.f / 9.f, th, false, &sx, &sy, &behind) && near_(sx, .5f - tanf(ang) / (2 * th), 1e-3f));
    // a wrong model (vertical 60 degrees guessed) is about 20% off at the same turn: this is what showed as drift
    float thGuess = jpTanHalfHFromV(60.f, 16.f / 9.f); float sxG; CHECK(jpProject(t, s, 16.f / 9.f, thGuess, false, &sxG, &sy, &behind));
    CHECK(fabsf((sxG - .5f) / (sx - .5f) - 1.f) > .1f);
    printf(fails ? "proj_test: %d FAILED\n" : "proj_test: all passed\n", fails);
    return fails ? 1 : 0;
}
