// SPDX-License-Identifier: GPL-3.0-only WITH LicenseRef-JO-Steamworks-MGSV-exception
// Copyright (C) 2026 Hound Protocol and contributors
// Probe 6-2G/6-2H: the partner marker. Where the partner is, drawn on the game's picture by our own click-through window.
// Read-only: it reads the player object (the camera's position and direction, Snake's body) and the partner's position
// from the link, and draws a small marker of its own. Nothing is written into the game.
// The picture is worked out from the camera's position and direction and a guessed field of view; Ctrl+Alt+PgUp/PgDn
// changes the field of view, Ctrl+Alt+F flips left and right. Y drops a TEST marker at your own spot so one player can
// check the picture alone: walk away, turn the camera, the marker should stay on that spot. 6-2I: the pin is shared; the partner
// sees it as a PIN marker where you dropped it, so both screens can be compared against the same spot.
#pragma once
#include "jo_proj.h"
// Probe 7: the picture now follows the game's own focal length (player object +0x110, 24 x 36 mm lens, locked across the width: jo_proj.h)
// instead of a guessed vertical angle. The marker is hidden when the focal length says the iDroid is open (36) or a zoom is on.

struct MkState {
    bool on = true; float fov = 60.f; bool flip = false;   // vertical field of view in degrees; flip: mirror left and right
    bool testOn = false; float test[3] = {}; ULONGLONG logAt = 0, partnerLogAt = 0, pinLogAt = 0;
    // 6-2I: aiming (the marker inside a circle round the middle of the picture), the gold pulse, and the partner's ping
    ULONGLONG aimAt[3] = {}; bool aimHit[3] = {}; ULONGLONG goldUntil[3] = {}, forceLogUntil = 0; bool pingReq = false;
    float aspect = 16.f / 9.f, tanL = 0, tanR = 0;
    // 7: the live focal length (mm), whether it was read, whether the marker is hidden because of it, and which model draws (V switches to the manual angle)
    float focal = 21.f; bool focalOk = false, hide = false, useFocal = true; ULONGLONG focalLogAt = 0; int fvals[24] = {}; uint32_t fcnt[24] = {}; int fn = 0; float lastHideF = 0;   // 6-2J: the picture's shape, and the pin's tan(angle) at the left and right edge (field of view check)
};
static MkState g_mk;
struct MkCam { float pos[3], fwd[3]; };
static bool mkCamera(MkCam &c) {
    if (!g_pl.obj || g_pl.lostAt) return false;
    float p[3], f[3]; if (!plRead(g_pl.obj + 0x60, p, 12) || !plRead(g_pl.obj + 0x50, f, 12)) return false;
    float l = sqrtf(f[0] * f[0] + f[1] * f[1] + f[2] * f[2]); if (!(l > .9f && l < 1.1f)) return false;
    for (int k = 0; k < 3; k++) { c.pos[k] = p[k]; c.fwd[k] = f[k] / l; }
    float fl = 0; g_mk.focalOk = plRead(g_pl.obj + 0x110, &fl, 4) && std::isfinite(fl) && fl > 1.f && fl < 200.f;
    if (g_mk.focalOk) {
        g_mk.focal = fl; int key = (int)(fl * 10 + .5f), i = 0; while (i < g_mk.fn && g_mk.fvals[i] != key) i++;
        if (i == g_mk.fn && g_mk.fn < 24) { g_mk.fvals[g_mk.fn] = key; g_mk.fcnt[g_mk.fn] = 0; g_mk.fn++; }
        if (i < g_mk.fn) g_mk.fcnt[i]++;
        bool hide = !jpFocalDrawable(fl);
        if (hide != g_mk.hide) { g_mk.hide = hide; g_mk.lastHideF = fl; logf("marker: focal length %.1f: markers %s", fl, hide ? "hidden (iDroid or a zoom)" : "shown"); }
    } else g_mk.hide = false;
    if (g_mk.useFocal && g_mk.hide) return false;
    return true;
}
// the half width of the picture as tan of half the field of view: from the game's focal length, or the manual vertical angle (V)
static float mkTanH(float aspect) { return g_mk.useFocal && g_mk.focalOk ? jpTanHalfH(g_mk.focal) : jpTanHalfHFromV(g_mk.fov, aspect); }
// target in the world -> a place on the picture (0..1 across and down); behind: the target is behind the camera
static bool mkProject(const MkCam &c, const float t[3], float aspect, float *sx, float *sy, bool *behind, float *dist) {
    JpCam jc; memcpy(jc.pos, c.pos, 12); memcpy(jc.fwd, c.fwd, 12);
    float d0 = t[0] - c.pos[0], d1 = t[1] - c.pos[1], d2 = t[2] - c.pos[2]; *dist = sqrtf(d0 * d0 + d1 * d1 + d2 * d2);
    return jpProject(jc, t, aspect, mkTanH(aspect), g_mk.flip, sx, sy, behind);
}
// 6-2J: where a point is in the camera's own axes: x to the right, y up, z ahead (same axes as mkProject)
static bool mkRel(const MkCam &c, const float t[3], float *x, float *y, float *z) {
    JpCam jc; memcpy(jc.pos, c.pos, 12); memcpy(jc.fwd, c.fwd, 12); return jpRel(jc, t, g_mk.flip, x, y, z);
}
// 6-2J: solo test partner: a bot that walks a circle round you and changes height (dot, arrow up, arrow down), only without a real link
struct MkFake { bool on = false; ULONGLONG t0 = 0; bool frozen = false; float fp[3] = {}; };   // 7: frozen: the bot stands still at a spot 20 units ahead, to judge drift with nothing else moving
static MkFake g_mkFake;
static void mkFakePos(const float own[3], float out[3]) {
    if (g_mkFake.frozen) { memcpy(out, g_mkFake.fp, 12); return; }
    double t = (GetTickCount64() - g_mkFake.t0) / 1000.0;
    out[0] = own[0] + (float)(28.0 * cos(t * .22)); out[2] = own[2] + (float)(28.0 * sin(t * .22)); out[1] = own[1] + (float)(9.0 * sin(t * .13));
}

// 7: the distance from the camera position (+0x60) to Snake's body, for the log (the camera in +0x60 is not the render camera)
static float mkCamBody() { MkCam c; float b[3]; if (!g_pl.obj || g_pl.lostAt || !plRead(g_pl.obj + 0x60, c.pos, 12) || !plPosRead(b)) return -1.f; return sqrtf((c.pos[0] - b[0]) * (c.pos[0] - b[0]) + (c.pos[1] - b[1]) * (c.pos[1] - b[1]) + (c.pos[2] - b[2]) * (c.pos[2] - b[2])); }
// keys, from the worker's loop while the game is in front. Y (6-2I): aiming at your own pin removes it; aiming at the
// partner's pin highlights it in gold for 5 s on both screens; anywhere else it drops your pin, or moves it here.
// Ctrl+Alt+P: "the partner is in front of me right now": makes the next marker lines carry that for the log.
static void mkKeys(bool front, bool chatOpen) {
    static bool yw = false, pu = false, pd = false, ff = false, pw = false, zw = false, xw = false, dw = false, bw = false, vw = false, nw = false;
    bool ca = front && (GetAsyncKeyState(VK_CONTROL) & 0x8000) && (GetAsyncKeyState(VK_MENU) & 0x8000);
    bool ky = front && !chatOpen && !ca && (GetAsyncKeyState('Y') & 0x8000), kpu = ca && (GetAsyncKeyState(VK_PRIOR) & 0x8000), kpd = ca && (GetAsyncKeyState(VK_NEXT) & 0x8000),
         kf = ca && (GetAsyncKeyState('F') & 0x8000), kp = ca && (GetAsyncKeyState('P') & 0x8000),
         kz = ca && (GetAsyncKeyState('Z') & 0x8000), kx = ca && (GetAsyncKeyState('X') & 0x8000), kd = ca && (GetAsyncKeyState('D') & 0x8000), kb = ca && (GetAsyncKeyState('B') & 0x8000), kv = ca && (GetAsyncKeyState('V') & 0x8000), kn = ca && (GetAsyncKeyState('N') & 0x8000);
    ULONGLONG now = GetTickCount64();
    if (ky && !yw) {
        bool aimOwn = g_mk.testOn && g_mk.aimHit[1] && now - g_mk.aimAt[1] < 300, aimPin = g_mk.aimHit[2] && now - g_mk.aimAt[2] < 300;
        if (aimOwn) { g_mk.testOn = false; logf("marker: your pin removed (aimed at it)"); }
        else if (aimPin) { g_mk.pingReq = true; g_mk.goldUntil[2] = now + 5000; logf("marker: highlighted the partner's pin (gold for 5 s)"); }
        else { float b[3]; if (plPosRead(b)) { bool moved = g_mk.testOn; memcpy(g_mk.test, b, 12); g_mk.testOn = true; logf("marker: pin %s at (%.2f, %.2f, %.2f); walk away and turn the camera: it should stay on that spot (field of view %.0f, %s)", moved ? "moved" : "dropped", b[0], b[1], b[2], g_mk.fov, g_mk.flip ? "flipped" : "not flipped"); } else logf("marker: pin not dropped (no body position yet)"); }
    }
    if (kp && !pw) { g_trFull = 0; for (int q = 0; q < CH_N; q++) g_chFull[q] = true;   // 7: a full snapshot of the object and its children at every mark
        g_mk.forceLogUntil = now + 400; logf("marker: MARK (tester: the partner is in front of me now; focal %.1f%s, camera to body %.2f)", g_mk.focal, g_mk.focalOk ? "" : " (not read)", mkCamBody()); }
    if (kpu && !pu) { if (g_mk.useFocal) logf("marker: the picture follows the game's focal length (%.1f); Ctrl+Alt+V switches to the manual angle, then these keys change it", g_mk.focal); g_mk.fov = fminf(120.f, g_mk.fov + 3.f); logf("marker: field of view %.0f", g_mk.fov); }
    if (kpd && !pd) { if (g_mk.useFocal) logf("marker: the picture follows the game's focal length (%.1f); Ctrl+Alt+V switches to the manual angle, then these keys change it", g_mk.focal); g_mk.fov = fmaxf(20.f, g_mk.fov - 3.f); logf("marker: field of view %.0f", g_mk.fov); }
    if (kf && !ff) { g_mk.flip = !g_mk.flip; logf("marker: left and right %s", g_mk.flip ? "flipped" : "as is"); }
    // 6-2J: field of view from the pin at the edge of the picture: Ctrl+Alt+Z with the pin at the left edge, Ctrl+Alt+X at the right edge
    for (int side = -1; side <= 1; side += 2) {
        if (!((side < 0 ? kz && !zw : kx && !xw))) continue;
        MkCam cam; float x, y, z, tp[3] = { g_mk.test[0], g_mk.test[1] + 1.8f, g_mk.test[2] };
        if (!g_mk.testOn || !mkCamera(cam)) { logf("marker: field of view check: drop your pin (Y) first, with the game in front"); continue; }
        if (!mkRel(cam, tp, &x, &y, &z) || z < .5f) { logf("marker: field of view check: the pin is not in front of the camera"); continue; }
        if ((side < 0) != (x < 0)) { logf("marker: field of view check: the pin is on the %s of the picture, not at its %s edge", x < 0 ? "left" : "right", side < 0 ? "left" : "right"); continue; }
        float t = fabsf(x) / z; (side < 0 ? g_mk.tanL : g_mk.tanR) = t;
        float th = (g_mk.tanL > 0 && g_mk.tanR > 0) ? (g_mk.tanL + g_mk.tanR) / 2 : t, hf = 2 * atanf(th) * 57.29578f, vf = 2 * atanf(th / g_mk.aspect) * 57.29578f;
        if (vf >= 20.f && vf <= 120.f && !g_mk.useFocal) g_mk.fov = vf;   // 7: with the game's focal length in use the check only verifies it
        logf("marker: field of view check: the pin says focal length %.1f, the game says %.1f%s (a gap of more than ~5%% means the model is off)", jpFocalFromTan(th), g_mk.focal, g_mk.focalOk ? "" : " (not read)");
        logf("marker: field of view check (%s edge): pin at tan %.3f of the angle; horizontal %.1f degrees, vertical %.1f (picture %.3f wide for 1 high; left %.3f right %.3f); %s", side < 0 ? "left" : "right", t, hf, vf, g_mk.aspect, g_mk.tanL, g_mk.tanR, (g_mk.tanL > 0 && g_mk.tanR > 0) ? "both edges measured" : "one edge so far, do the other edge too");
    }
    // 6-2J: units check: Ctrl+Alt+D: our distance to your pin, next to the game's own marker distance (note it in your report)
    if (kd && !dw) { float o[3]; if (g_mk.testOn && plPosRead(o)) { float d0 = g_mk.test[0] - o[0], d1 = g_mk.test[1] - o[1], d2 = g_mk.test[2] - o[2]; logf("marker: UNITS CHECK: your pin is %.1f units away (body to body); write down the distance the game's own marker shows for the same spot", sqrtf(d0 * d0 + d1 * d1 + d2 * d2)); } else logf("marker: units check needs your pin (Y)"); }
    // 6-2J: solo test partner: Ctrl+Alt+B (only without a link)
    if (kb && !bw) {
        if (g_link.state == JL_CONNECTED) logf("marker: test partner not started: the link is connected (a real partner)");
        else { g_mkFake.on = !g_mkFake.on; g_mkFake.t0 = GetTickCount64(); logf("marker: test partner %s (a bot walking a circle round you, for the compass and marker; not a real player)", g_mkFake.on ? "on" : "off"); }
    }
    if (kv && !vw) { g_mk.useFocal = !g_mk.useFocal; logf("marker: picture model: %s (manual vertical angle %.0f)", g_mk.useFocal ? "the game's focal length (live)" : "the manual angle, Ctrl+Alt+PgUp/PgDn changes it", g_mk.fov); }
    // 7: Ctrl+Alt+N: freeze the test partner on a spot 20 units straight ahead of you (again: let it walk again). Turn the camera: the marker must stay on that spot.
    if (kn && !nw && g_mkFake.on) {
        MkCam cam; float own[3];
        if (g_mkFake.frozen) { g_mkFake.frozen = false; g_mkFake.t0 = GetTickCount64(); logf("marker: test partner walks again"); }
        else if (mkCamera(cam) && plPosRead(own)) {
            float fh = sqrtf(cam.fwd[0] * cam.fwd[0] + cam.fwd[2] * cam.fwd[2]); if (fh > .05f) { g_mkFake.fp[0] = own[0] + cam.fwd[0] / fh * 20.f; g_mkFake.fp[1] = own[1]; g_mkFake.fp[2] = own[2] + cam.fwd[2] / fh * 20.f; g_mkFake.frozen = true;
            logf("marker: test partner frozen at (%.2f, %.2f, %.2f), 20 units ahead: turn the camera, then record a clip", g_mkFake.fp[0], g_mkFake.fp[1], g_mkFake.fp[2]); }
        } else logf("marker: test partner not frozen (no camera or body position yet)");
    } else if (kn && !nw) logf("marker: freeze needs the test partner on first (Ctrl+Alt+B)");
    vw = kv; nw = kn;
    zw = kz; xw = kx; dw = kd; bw = kb;
    yw = ky; pu = kpu; pd = kpd; ff = kf; pw = kp;
}
// A label tab in the marker's colour
static float mkTab(OvCanvas &c, const OvFont &f, float x, float y, const char *t, float s, OvRGB col, float a) {
    float size = 15 * s, tw = hudWidth(f, size, t, 2 * s), w = tw + 12 * s, h = 21 * s;
    ovBar(c, x, y, w, h, col, .92f * a); hudStr(&c, f, size * hudEm(f), x + 6 * s, y + 15 * s, t, ovHex(0x0A0F0D), a, 2 * s);
    return w;
}
static void mkCorners(OvCanvas &c, float cx, float cy, float sz, float s, OvRGB col, float a) {
    float h = sz / 2, arm = fmaxf(8 * s, sz * .34f), t = 2.4f * s;
    for (int pass = 0; pass < 2; pass++) {
        OvRGB k = pass ? col : ovHex(HUD_BACK); float al = pass ? a : .55f * a, o = pass ? 0.f : 1.2f * s;
        for (int sx = -1; sx <= 1; sx += 2) for (int sy = -1; sy <= 1; sy += 2) {
            float x = cx + sx * h + o, y = cy + sy * h + o;
            ovBar(c, sx > 0 ? x - arm : x, sy > 0 ? y - t : y, arm, t, k, al);
            ovBar(c, sx > 0 ? x - t : x, sy > 0 ? y - arm : y, t, arm, k, al);
        }
    }
    ovBar(c, cx - 2.5f * s, cy - 2.5f * s, 5 * s, 5 * s, col, a);
}
// One marker's picture and where it goes. kind 0: the partner (green), 1: your own pin, 2: the partner's pin (amber).
// Returns false when nothing is to be drawn. The window stays whole inside the picture; at the right edge the label goes to the left.
static bool mkDraw(OvCanvas &out, int *ox, int *oy, const float target[3], const char *label, int kind, float gw, float gh, float s, const OvFont &hf, const OvFont &mf) {
    MkCam cam; ULONGLONG now = GetTickCount64(); g_mk.aspect = gw / gh;
    if (!g_mk.on || !mkCamera(cam)) { g_mk.aimHit[kind] = false; return false; }
    float tp[3] = { target[0], target[1] + 1.8f, target[2] };   // above the head
    float sx, sy, cd; bool behind;
    if (!mkProject(cam, tp, gw / gh, &sx, &sy, &behind, &cd)) { g_mk.aimHit[kind] = false; return false; }
    float own[3], dist = cd; bool bodyDist = plPosRead(own);
    if (bodyDist) { float d0 = target[0] - own[0], d1 = target[1] - own[1], d2 = target[2] - own[2]; dist = sqrtf(d0 * d0 + d1 * d1 + d2 * d2); }   // body to body: the camera turning cannot change it
    // 6-2I second build: a pin fades out over the last tenth towards the edge (full at 90% of the way from the middle to the edge, gone at the edge); the compass shows where the partner is
    float fade = 1.f;
    if (kind != 0) { float e = behind ? 2.f : fmaxf(fabsf(sx - .5f), fabsf(sy - .5f)) * 2.f; fade = fmaxf(0.f, fminf(1.f, (1.f - e) / .1f)); if (fade < .02f) { g_mk.aimHit[kind] = false; return false; } }
    bool off = behind || sx < .03f || sx > .97f || sy < .04f || sy > .94f;
    float adx = (sx - .5f) * gw, ady = (sy - .5f) * gh; bool aim = !off && sqrtf(adx * adx + ady * ady) <= 90 * s;   // the invisible circle round the middle
    g_mk.aimHit[kind] = aim; g_mk.aimAt[kind] = now;
    bool forced = kind != 1 && now < g_mk.forceLogUntil; ULONGLONG &lg = kind == 1 ? g_mk.logAt : kind == 2 ? g_mk.pinLogAt : g_mk.partnerLogAt;
    if (forced || now - lg > (kind == 0 ? 10000 : 5000)) { lg = forced ? now - (kind == 0 ? 9000 : 4000) : now;
        logf("marker%s: %s at %.2f, %.2f of the picture%s, %.1f away (%s; you %.2f %.2f %.2f, target %.2f %.2f %.2f; camera %.2f %.2f %.2f, looking %.2f %.2f %.2f; field of view %.0f)", forced ? " (MARK)" : "", kind == 1 ? "your pin" : kind == 2 ? "partner pin" : "partner",
             sx, sy, off ? " (off the picture)" : "", dist, bodyDist ? "body to body" : "from the camera", bodyDist ? own[0] : 0.f, bodyDist ? own[1] : 0.f, bodyDist ? own[2] : 0.f, target[0], target[1], target[2],
             cam.pos[0], cam.pos[1], cam.pos[2], cam.fwd[0], cam.fwd[1], cam.fwd[2], g_mk.fov); }
    bool gold = now < g_mk.goldUntil[kind]; float pulse = gold ? .5f + .5f * sinf((float)now * .0125f) : 0.f;
    bool red = aim && kind == 1 && !gold;
    OvRGB col = ovHex(red ? HUD_RED : gold ? 0xFFD34E : kind == 0 ? HUD_GRN : HUD_AMB);
    float nearF = fmaxf(0.f, fminf(1.f, 1.f - (dist - 10.f) / 150.f)), sz = (22 + nearF * 20) * s * (1.f + .35f * pulse);
    float al = off ? .7f : (.6f + nearF * .4f); if (gold) al = .65f + .35f * pulse; if (aim) al = 1.f;
    float W = 250 * s, H = 92 * s, rc = 32 * s, cy = 34 * s, mgx = 70 * s, mgy = 70 * s;
    float pxx = fmaxf(mgx, fminf(gw - mgx, sx * gw)), pyy = fmaxf(mgy, fminf(gh - mgy, sy * gh));
    if (behind) pxx = sx >= 0 ? gw - mgx : mgx;
    bool flip = pxx - rc + W > gw - 4 * s;
    float rx = flip ? W - rc : rc;
    out.reset((int)W, (int)H);
    if (aim || gold) ovRoundRect(out, rx - sz * .85f, cy - sz * .85f, sz * 1.7f, sz * 1.7f, sz * .3f, col, .22f);
    mkCorners(out, rx, cy, sz, s, col, al);
    if (off) {   // pinned to an edge: which way to turn
        const char *ch = behind ? (sx >= 0 ? ">" : "<") : sx < .03f ? "<" : sx > .97f ? ">" : sy < .04f ? "^" : "v";
        float cw = hudWidth(mf, 22 * s, ch, 0); hudStr(&out, mf, 22 * s * hudEm(mf), rx - cw / 2, cy + 7 * s, ch, col, al, 0);
    }
    char nm[40]; snprintf(nm, sizeof nm, "%.18s", label);
    float tw = hudWidth(hf, 15 * s, nm, 2 * s) + 12 * s, lx = flip ? W - 66 * s - tw : 66 * s;
    mkTab(out, hf, lx, 8 * s, nm, s, col, gold ? .9f + .1f * pulse : .95f);
    char num[16]; snprintf(num, sizeof num, "%.0f", dist); float nw = hudWidth(mf, 17 * s, num, 0), uw = hudWidth(mf, 15 * s, " units", 0), dx = flip ? W - 66 * s - nw - uw : 66 * s;
    hudStr(&out, mf, 17 * s * hudEm(mf), dx, 50 * s, num, ovHex(HUD_INK), .95f, 0); hudStr(&out, mf, 15 * s * hudEm(mf), dx + nw, 50 * s, " units", ovHex(HUD_INK), .5f, 0);
    if (aim && kind != 0) {
        const char *h = kind == 1 ? "Tap Y to remove marker" : "Tap Y to highlight"; float hw = hudWidth(hf, 14 * s, h, 0);
        hudStr(&out, hf, 14 * s * hudEm(hf), flip ? W - 66 * s - hw : 66 * s, 72 * s, h, col, .98f, 0);
    }
    float ox0 = flip ? pxx - (W - rc) : pxx - rc; ox0 = fmaxf(0.f, fminf(gw - W, ox0));
    float oy0 = fmaxf(0.f, fminf(gh - H, pyy - cy));
    *ox = (int)ox0; *oy = (int)oy0;
    if (fade < 1.f) for (uint32_t &q : out.px) { uint32_t A = (uint32_t)(((q >> 24) & 255) * fade + .5f), R = (uint32_t)(((q >> 16) & 255) * fade + .5f), G = (uint32_t)(((q >> 8) & 255) * fade + .5f), B = (uint32_t)((q & 255) * fade + .5f); q = (A << 24) | (R << 16) | (G << 8) | B; }
    return true;
}
// 6-2I: the compass strip: where the partner is across the width (straight ahead in the middle, 90 degrees either way
// at the ends, pinned to an end when behind you) and a dot, up arrow or down arrow for their height against yours (5 units).
static bool mkCompass(OvCanvas &out, const float partner[3], float W, float s, float backing, const OvFont &mf) {
    MkCam cam; float own[3]; if (!g_mk.on || !mkCamera(cam) || !plPosRead(own)) return false;
    float fh = sqrtf(cam.fwd[0] * cam.fwd[0] + cam.fwd[2] * cam.fwd[2]); if (fh < .05f) return false;
    float f0 = cam.fwd[0] / fh, f2 = cam.fwd[2] / fh, r0 = -f2, r2 = f0;   // right = forward x up (right-handed world, 6-2I second build)
    if (g_mk.flip) { r0 = -r0; r2 = -r2; }
    float d0 = partner[0] - own[0], d1 = partner[1] - own[1], d2 = partner[2] - own[2], dist = sqrtf(d0 * d0 + d1 * d1 + d2 * d2);
    float rel = atan2f(d0 * r0 + d2 * r2, d0 * f0 + d2 * f2) * 57.29578f;   // 0 ahead, + right, +-180 behind
    static int k = 0; if (k == 0) { if (d1 >= 5.f) k = 1; else if (d1 <= -5.f) k = -1; } else if (k == 1) { if (d1 < 4.f) k = 0; } else { if (d1 > -4.f) k = 0; }   // a unit of play, so it does not flicker
    float H = 36 * s; out.reset((int)W, (int)H); hudBacking(out, W, H, backing * .75f); hudBrackets(out, W, H, s);
    float half = W / 2 - 34 * s;
    for (int a = -90; a <= 90; a += 15) { float x = W / 2 + a / 90.f * half; ovBar(out, x - s, a % 45 == 0 ? H - 14 * s : H - 10 * s, 2 * s, a % 45 == 0 ? 9 * s : 5 * s, ovHex(HUD_INK), .35f); }
    ovBar(out, W / 2 - 1.5f * s, H - 16 * s, 3 * s, 10 * s, ovHex(HUD_INK), .85f);
    bool behind = fabsf(rel) > 90.f; float a2 = fmaxf(-90.f, fminf(90.f, rel)), x = W / 2 + a2 / 90.f * half; OvRGB col = ovHex(HUD_GRN); float al = behind ? .6f : 1.f;
    if (k == 0) ovRoundRect(out, x - 6 * s, 5 * s, 12 * s, 12 * s, 6 * s, col, al);
    else for (int r = 0; r < 10; r++) { float w = (r + 1) * 1.7f * s, yy = k > 0 ? 3 * s + r * 1.5f * s : 3 * s + (9 - r) * 1.5f * s + 7 * s; ovBar(out, x - w / 2, yy, w, 1.5f * s, col, al); }
    if (k != 0) ovBar(out, x - 2.5f * s, k > 0 ? 18 * s : 3 * s, 5 * s, 4 * s, col, al);
    if (behind) { const char *ch = rel < 0 ? "<" : ">"; hudStr(&out, mf, 20 * s * hudEm(mf), rel < 0 ? x - 18 * s : x + 10 * s, 18 * s, ch, col, al, 0); }
    char num[16]; snprintf(num, sizeof num, "%.0f", dist); float nw = hudWidth(mf, 15 * s, num, 0);
    hudStr(&out, mf, 15 * s * hudEm(mf), x + nw > W - 36 * s ? x - 12 * s - nw : x + 12 * s, 16 * s, num, ovHex(HUD_INK), .92f, 0);
    return true;
}
// 6-2I: the very faint line along the bottom: what build this is, who, when, how the link stands, so a video can be told apart
static bool mkWatermark(OvCanvas &out, const char *text, float s, const OvFont &mf) {
    float size = 13 * s, tw = hudWidth(mf, size, text, 1 * s); out.reset((int)(tw + 20 * s), (int)(20 * s));
    hudStr(&out, mf, size * hudEm(mf), 10 * s + 1.f, 15 * s + 1.f, text, ovHex(HUD_BACK), .28f, 1 * s);
    hudStr(&out, mf, size * hudEm(mf), 10 * s, 15 * s, text, ovHex(HUD_INK), .30f, 1 * s);
    return true;
}
