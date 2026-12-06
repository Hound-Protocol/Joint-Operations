// Probe 6-2G/6-2H: the partner marker. Where the partner is, drawn on the game's picture by our own click-through window.
// Read-only: it reads the player object (the camera's position and direction, Snake's body) and the partner's position
// from the link, and draws a small marker of its own. Nothing is written into the game.
// The picture is worked out from the camera's position and direction and a guessed field of view; Ctrl+Alt+PgUp/PgDn
// changes the field of view, Ctrl+Alt+F flips left and right. F6 drops a TEST marker at your own spot so one player can
// check the picture alone: walk away, turn the camera, the marker should stay on that spot.
#pragma once

struct MkState {
    bool on = true; float fov = 60.f; bool flip = false;   // vertical field of view in degrees; flip: mirror left and right
    bool testOn = false; float test[3] = {}; ULONGLONG logAt = 0, partnerLogAt = 0;
};
static MkState g_mk;
struct MkCam { float pos[3], fwd[3]; };
static bool mkCamera(MkCam &c) {
    if (!g_pl.obj || g_pl.lostAt) return false;
    float p[3], f[3]; if (!plRead(g_pl.obj + 0x60, p, 12) || !plRead(g_pl.obj + 0x50, f, 12)) return false;
    float l = sqrtf(f[0] * f[0] + f[1] * f[1] + f[2] * f[2]); if (!(l > .9f && l < 1.1f)) return false;
    for (int k = 0; k < 3; k++) { c.pos[k] = p[k]; c.fwd[k] = f[k] / l; }
    return true;
}
// target in the world -> a place on the picture (0..1 across and down); behind: the target is behind the camera
static bool mkProject(const MkCam &c, const float t[3], float aspect, float *sx, float *sy, bool *behind, float *dist) {
    float d[3] = { t[0] - c.pos[0], t[1] - c.pos[1], t[2] - c.pos[2] };
    float z = d[0] * c.fwd[0] + d[1] * c.fwd[1] + d[2] * c.fwd[2];
    float up0[3] = { 0, 1, 0 };
    float r[3] = { up0[1] * c.fwd[2] - up0[2] * c.fwd[1], up0[2] * c.fwd[0] - up0[0] * c.fwd[2], up0[0] * c.fwd[1] - up0[1] * c.fwd[0] };   // up x forward
    float rl = sqrtf(r[0] * r[0] + r[1] * r[1] + r[2] * r[2]); if (rl < 1e-4f) return false;
    for (int k = 0; k < 3; k++) r[k] /= rl;
    if (g_mk.flip) for (int k = 0; k < 3; k++) r[k] = -r[k];
    float u[3] = { c.fwd[1] * r[2] - c.fwd[2] * r[1], c.fwd[2] * r[0] - c.fwd[0] * r[2], c.fwd[0] * r[1] - c.fwd[1] * r[0] };   // forward x right
    float ul = sqrtf(u[0] * u[0] + u[1] * u[1] + u[2] * u[2]); for (int k = 0; k < 3; k++) u[k] /= ul;
    if (u[1] < 0) for (int k = 0; k < 3; k++) u[k] = -u[k];
    float x = d[0] * r[0] + d[1] * r[1] + d[2] * r[2], y = d[0] * u[0] + d[1] * u[1] + d[2] * u[2];
    float tv = tanf(g_mk.fov * 0.5f * 3.14159265f / 180.f), th = tv * aspect;
    *dist = sqrtf(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]); *behind = z <= 0.2f;
    float zz = *behind ? 0.2f : z;
    *sx = 0.5f + (x / zz) / (2 * th); *sy = 0.5f - (y / zz) / (2 * tv);
    if (*behind) { *sx = x >= 0 ? 2.f : -1.f; }   // behind: to the side the target is on
    return true;
}
// keys, from the worker's loop while the game is in front
static void mkKeys(bool front) {
    static bool f6 = false, pu = false, pd = false, ff = false;
    bool ca = front && (GetAsyncKeyState(VK_CONTROL) & 0x8000) && (GetAsyncKeyState(VK_MENU) & 0x8000);
    bool k6 = front && (GetAsyncKeyState(VK_F6) & 0x8000), kpu = ca && (GetAsyncKeyState(VK_PRIOR) & 0x8000), kpd = ca && (GetAsyncKeyState(VK_NEXT) & 0x8000), kf = ca && (GetAsyncKeyState('F') & 0x8000);
    if (k6 && !f6) {
        if (g_mk.testOn) { g_mk.testOn = false; logf("marker: test marker cleared"); }
        else { float b[3]; if (plPosRead(b)) { memcpy(g_mk.test, b, 12); g_mk.testOn = true; logf("marker: test marker dropped at (%.2f, %.2f, %.2f); walk away and turn the camera: it should stay on that spot (field of view %.0f, %s)", b[0], b[1], b[2], g_mk.fov, g_mk.flip ? "flipped" : "not flipped"); } else logf("marker: test marker not dropped (no body position yet)"); }
    }
    if (kpu && !pu) { g_mk.fov = fminf(120.f, g_mk.fov + 3.f); logf("marker: field of view %.0f", g_mk.fov); }
    if (kpd && !pd) { g_mk.fov = fmaxf(20.f, g_mk.fov - 3.f); logf("marker: field of view %.0f", g_mk.fov); }
    if (kf && !ff) { g_mk.flip = !g_mk.flip; logf("marker: left and right %s", g_mk.flip ? "flipped" : "as is"); }
    f6 = k6; pu = kpu; pd = kpd; ff = kf;
}
// One marker's picture and where it goes. Returns false when nothing is to be drawn.
static bool mkDraw(OvCanvas &out, int *ox, int *oy, const float target[3], const char *label, bool test, float gw, float gh, float s, const OvFont &hf, const OvFont &mf) {
    (void)mf; MkCam cam; if (!g_mk.on || !mkCamera(cam)) return false;
    float tp[3] = { target[0], target[1] + 1.8f, target[2] };   // above the head
    float sx, sy, dist; bool behind;
    if (!mkProject(cam, tp, gw / gh, &sx, &sy, &behind, &dist)) return false;
    bool off = behind || sx < .03f || sx > .97f || sy < .04f || sy > .94f;
    float px = sx < .03f ? .03f : sx > .97f ? .97f : sx, py = sy < .04f ? .04f : sy > .94f ? .94f : sy;
    ULONGLONG now = GetTickCount64(); ULONGLONG &lg = test ? g_mk.logAt : g_mk.partnerLogAt;
    if (now - lg > (test ? 5000 : 10000)) { lg = now; logf("marker: %s at %.2f, %.2f of the picture%s, %.1f away (camera %.2f %.2f %.2f, looking %.2f %.2f %.2f; field of view %.0f)", test ? "test" : "partner", sx, sy, off ? " (off the picture)" : "", dist,
                                              cam.pos[0], cam.pos[1], cam.pos[2], cam.fwd[0], cam.fwd[1], cam.fwd[2], g_mk.fov); }
    char txt[64]; snprintf(txt, sizeof txt, "%s%s %.0f%s", behind || sx < .03f ? "< " : "", label, dist, sx > .97f && !behind ? " >" : "");
    float W = 230 * s, H = 44 * s; out.reset((int)W, (int)H);
    OvRGB col = ovHex(test ? HUD_AMB : HUD_GRN);
    ovRoundRect(out, 4 * s, 10 * s, 18 * s, 18 * s, 3 * s, col, off ? .45f : .9f);
    ovRoundRectLine(out, 2 * s, 8 * s, 22 * s, 22 * s, 4 * s, 2 * s, ovHex(0x060A09), .8f);
    ovText(&out, hf, 20 * s, 32 * s, 9 * s, txt, ovHex(HUD_INK), off ? .6f : .95f);
    *ox = (int)(px * gw - 13 * s); *oy = (int)(py * gh - 19 * s);
    return true;
}
