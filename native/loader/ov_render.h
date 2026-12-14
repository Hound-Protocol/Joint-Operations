// SPDX-License-Identifier: GPL-3.0-only WITH LicenseRef-JO-Steamworks-MGSV-exception
// Copyright (C) 2026 Hound Protocol and contributors
// The link window's picture (Probe 5-0C): drawn in software into a premultiplied BGRA image, smooth edges, our own
// fonts. Platform independent, so the same code draws the window on Windows (UpdateLayeredWindow) and the preview
// images made on Linux (tools/overlay_preview). Text: stb_truetype (third_party/stb, MIT or public domain) with
// Saira Semi Condensed and JetBrains Mono (SIL OFL). Written from scratch (HP-POL-003).
#pragma once
#include <cstdint>
#include <cmath>
#include <cstring>
#include <vector>
#define STBTT_STATIC
#define STB_TRUETYPE_IMPLEMENTATION
#if defined(__GNUC__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-function"
#pragma GCC diagnostic ignored "-Wsign-compare"
#pragma GCC diagnostic ignored "-Wunused-parameter"
#endif
#include "third_party/stb/stb_truetype.h"
#if defined(__GNUC__)
#pragma GCC diagnostic pop
#endif

struct OvRGB { float r, g, b; };
static inline OvRGB ovHex(uint32_t h) { return { ((h >> 16) & 255) / 255.f, ((h >> 8) & 255) / 255.f, (h & 255) / 255.f }; }
// The Workbench's colours, so both lights look the same
static const uint32_t OV_PANEL = 0x0c0f10, OV_LINE = 0x263136, OV_FG2 = 0xc9d0d2, OV_DIM = 0x8b959a, OV_GD = 0x4d5a60,
                      OV_AMB = 0xc9a24a, OV_OK = 0x7fbf8a, OV_BAD = 0xd77a6e, OV_WARN = 0xd4ae52;

struct OvCanvas {
    int w = 0, h = 0; std::vector<uint32_t> px;   // premultiplied BGRA, as Windows' layered windows want it
    void reset(int W, int H) { w = W; h = H; px.assign((size_t)W * H, 0); }
    // Paint colour c with coverage a (0..1) over what is there
    inline void blend(int x, int y, OvRGB c, float a) {
        if (x < 0 || y < 0 || x >= w || y >= h || a <= 0.f) return;
        if (a > 1.f) a = 1.f;
        uint32_t &d = px[(size_t)y * w + x];
        float db = (d & 255) / 255.f, dg = ((d >> 8) & 255) / 255.f, dr = ((d >> 16) & 255) / 255.f, da = (d >> 24) / 255.f, k = 1.f - a;
        float r = c.r * a + dr * k, g = c.g * a + dg * k, b = c.b * a + db * k, al = a + da * k;
        d = ((uint32_t)(al * 255.f + .5f) << 24) | ((uint32_t)(r * 255.f + .5f) << 16) | ((uint32_t)(g * 255.f + .5f) << 8) | (uint32_t)(b * 255.f + .5f);
    }
};
static inline float ovClamp(float v) { return v < 0 ? 0 : v > 1 ? 1 : v; }

// Rounded rectangle, filled (smooth edge from a distance field)
static void ovRoundRect(OvCanvas &c, float x, float y, float w, float h, float r, OvRGB col, float a) {
    for (int py = (int)floorf(y); py < (int)ceilf(y + h); py++)
        for (int px = (int)floorf(x); px < (int)ceilf(x + w); px++) {
            float cx = px + .5f - (x + w / 2), cy = py + .5f - (y + h / 2);
            float qx = fabsf(cx) - (w / 2 - r), qy = fabsf(cy) - (h / 2 - r);
            float out = sqrtf(fmaxf(qx, 0) * fmaxf(qx, 0) + fmaxf(qy, 0) * fmaxf(qy, 0)) + fminf(fmaxf(qx, qy), 0.f) - r;
            c.blend(px, py, col, a * ovClamp(.5f - out));
        }
}
// Outline of a rounded rectangle, width t
static void ovRoundRectLine(OvCanvas &c, float x, float y, float w, float h, float r, float t, OvRGB col, float a) {
    for (int py = (int)floorf(y); py < (int)ceilf(y + h); py++)
        for (int px = (int)floorf(x); px < (int)ceilf(x + w); px++) {
            float cx = px + .5f - (x + w / 2), cy = py + .5f - (y + h / 2);
            float qx = fabsf(cx) - (w / 2 - r), qy = fabsf(cy) - (h / 2 - r);
            float d = sqrtf(fmaxf(qx, 0) * fmaxf(qx, 0) + fmaxf(qy, 0) * fmaxf(qy, 0)) + fminf(fmaxf(qx, qy), 0.f) - r;
            c.blend(px, py, col, a * ovClamp(.5f - fabsf(d + t / 2) + t / 2));
        }
}
// Disc, ring and soft glow
static void ovDisc(OvCanvas &c, float cx, float cy, float r, OvRGB col, float a) {
    for (int py = (int)(cy - r - 2); py <= (int)(cy + r + 2); py++)
        for (int px = (int)(cx - r - 2); px <= (int)(cx + r + 2); px++) {
            float d = hypotf(px + .5f - cx, py + .5f - cy);
            c.blend(px, py, col, a * ovClamp(r - d + .5f));
        }
}
static void ovRing(OvCanvas &c, float cx, float cy, float r, float t, OvRGB col, float a) {
    for (int py = (int)(cy - r - t - 2); py <= (int)(cy + r + t + 2); py++)
        for (int px = (int)(cx - r - t - 2); px <= (int)(cx + r + t + 2); px++) {
            float d = hypotf(px + .5f - cx, py + .5f - cy);
            c.blend(px, py, col, a * ovClamp(t / 2 - fabsf(d - r) + .5f));
        }
}
static void ovGlow(OvCanvas &c, float cx, float cy, float r, OvRGB col, float a) {
    for (int py = (int)(cy - r); py <= (int)(cy + r); py++)
        for (int px = (int)(cx - r); px <= (int)(cx + r); px++) {
            float d = hypotf(px + .5f - cx, py + .5f - cy) / r;
            if (d < 1) c.blend(px, py, col, a * (1 - d) * (1 - d));
        }
}
// Radar sweep: a bright edge at angle `ang`, fading over `tail` radians behind it
static void ovSweep(OvCanvas &c, float cx, float cy, float r, float ang, float tail, OvRGB col, float a) {
    const float TAU = 6.2831853f;
    for (int py = (int)(cy - r - 1); py <= (int)(cy + r + 1); py++)
        for (int px = (int)(cx - r - 1); px <= (int)(cx + r + 1); px++) {
            float dx = px + .5f - cx, dy = py + .5f - cy, d = hypotf(dx, dy);
            if (d > r + .5f) continue;
            float behind = fmodf(ang - atan2f(dy, dx) + 2 * TAU, TAU);
            if (behind > tail) continue;
            c.blend(px, py, col, a * ovClamp(r - d + .5f) * powf(1 - behind / tail, 1.6f));
        }
}
// Bar (pixel-aligned in y, smooth ends in x)
static void ovBar(OvCanvas &c, float x, float y, float w, float h, OvRGB col, float a) {
    for (int py = (int)y; py < (int)(y + h); py++)
        for (int px = (int)floorf(x); px < (int)ceilf(x + w); px++) {
            float cov = ovClamp(fminf(px + 1 - x, x + w - px));
            c.blend(px, py, col, a * cov);
        }
}

// Text
struct OvFont { stbtt_fontinfo f; bool ok = false; };
static bool ovFontInit(OvFont &f, const unsigned char *data) { f.ok = data && stbtt_InitFont(&f.f, data, stbtt_GetFontOffsetForIndex(data, 0)) != 0; return f.ok; }
// UTF-8 to code points (enough for our own text: Latin, ·, …, ✓, →)
static int ovNext(const char *&s) {
    unsigned char c = (unsigned char)*s++;
    if (c < 0x80) return c;
    int n = c >= 0xF0 ? 3 : c >= 0xE0 ? 2 : 1, cp = c & (0x3F >> n);
    while (n-- && *s) cp = (cp << 6) | (*s++ & 0x3F);
    return cp;
}
// Draws text with its baseline at y; returns the width. track = extra space between letters, in pixels.
static float ovText(OvCanvas *c, const OvFont &f, float size, float x, float y, const char *s, OvRGB col, float a, float track = 0, float maxW = 1e9f) {
    if (!f.ok) return 0;
    float sc = stbtt_ScaleForPixelHeight(&f.f, size), pen = x; int prev = 0;
    static std::vector<unsigned char> bmp;
    while (*s) {
        int cp = ovNext(s);
        if (!stbtt_FindGlyphIndex(&f.f, cp)) cp = '?';
        if (prev) pen += sc * stbtt_GetCodepointKernAdvance(&f.f, prev, cp);
        int adv, lsb; stbtt_GetCodepointHMetrics(&f.f, cp, &adv, &lsb);
        if (pen + adv * sc - x > maxW) {                      // does not fit: end with an ellipsis
            if (c) ovText(c, f, size, pen, y, "\xE2\x80\xA6", col, a);
            return pen - x;
        }
        if (c) {
            float sx = pen - floorf(pen);
            int x0, y0, x1, y1; stbtt_GetCodepointBitmapBoxSubpixel(&f.f, cp, sc, sc, sx, 0, &x0, &y0, &x1, &y1);
            int bw = x1 - x0, bh = y1 - y0;
            if (bw > 0 && bh > 0) {
                bmp.assign((size_t)bw * bh, 0);
                stbtt_MakeCodepointBitmapSubpixel(&f.f, bmp.data(), bw, bh, bw, sc, sc, sx, 0, cp);
                for (int j = 0; j < bh; j++)
                    for (int i = 0; i < bw; i++)
                        if (bmp[j * bw + i]) c->blend((int)floorf(pen) + x0 + i, (int)y + y0 + j, col, a * bmp[j * bw + i] / 255.f);
            }
        }
        pen += adv * sc + track; prev = cp;
    }
    return pen - x - track;
}

// ---- the window's picture ----
enum OvState { OV_PREPARING, OV_SEARCHING, OV_RETRY, OV_CONNECTED, OV_DONE_OK, OV_FAILED, OV_IDLE };
struct OvView {
    int state = OV_IDLE;
    char detail[160] = "";
    char head[40] = "";    // when set, shown instead of the state's own headline (short notices)
    float progress = -1;   // 0..1 of the 60 s test, or -1 for none
    double t = 0;          // seconds, for the animation
};
static const float OV_W = 344, OV_H = 86;   // at 100% scaling

static inline void ovDraw(OvCanvas &c, const OvView &v, const OvFont &head, const OvFont &mono, float s) {
    c.reset((int)ceilf(OV_W * s), (int)ceilf(OV_H * s));
    uint32_t hc = v.state == OV_CONNECTED || v.state == OV_DONE_OK ? OV_OK : v.state == OV_FAILED ? OV_BAD : v.state == OV_RETRY ? OV_WARN : v.state == OV_IDLE ? OV_GD : OV_AMB;
    OvRGB col = ovHex(hc);
    bool live = v.state == OV_PREPARING || v.state == OV_SEARCHING || v.state == OV_RETRY;
    // panel: dark glass, hairline edge, accent bar on the left
    ovRoundRect(c, 0, 0, OV_W * s, OV_H * s, 8 * s, ovHex(OV_PANEL), .90f);
    ovRoundRectLine(c, 0, 0, OV_W * s, OV_H * s, 8 * s, 1 * s, ovHex(OV_LINE), 1.f);
    ovRoundRect(c, 0, 0, 4 * s, OV_H * s, 2 * s, col, 1.f);
    // the light
    float cx = 46 * s, cy = OV_H * s / 2, r = 21 * s;
    double ph = fmod(v.t, 2.0) / 2.0;
    ovGlow(c, cx, cy, r * 1.9f, col, live ? .10f + .08f * (float)sin(ph * 6.2831853) : .22f);
    ovRing(c, cx, cy, r, 2 * s, col, .95f);
    if (live) {
        ovRing(c, cx, cy, r * .55f, 1 * s, col, .35f);
        ovSweep(c, cx, cy, r - 1.5f * s, (float)(ph * 6.2831853), 1.5f, col, .55f);
        ovRing(c, cx, cy, r * (float)ph, 1.2f * s, col, .7f * (1 - (float)ph));
        ovDisc(c, cx, cy, 2.2f * s, col, 1.f);
    } else {
        ovDisc(c, cx, cy, r - 6 * s, col, 1.f);
        if (v.state == OV_DONE_OK || v.state == OV_CONNECTED) ovGlow(c, cx - 4 * s, cy - 5 * s, 8 * s, ovHex(0xffffff), .25f);
    }
    // text
    const char *headline = v.head[0] ? v.head : v.state == OV_PREPARING ? "PREPARING" : v.state == OV_SEARCHING ? "SEARCHING\xE2\x80\xA6" : v.state == OV_RETRY ? "NO LINK YET" :
                           v.state == OV_CONNECTED ? "CONNECTED" : v.state == OV_DONE_OK ? "LINK CONFIRMED" : v.state == OV_FAILED ? "NO LINK" : "IDLE";
    float x = 86 * s, maxw = (OV_W - 96) * s;
    ovText(&c, mono, 10 * s, x, 22 * s, "JOINT OPERATIONS \xC2\xB7 LINK TEST", ovHex(OV_DIM), 1.f, 1.4f * s, maxw);
    ovText(&c, head, 26 * s, x, 50 * s, headline, col, 1.f, .6f * s, maxw);
    ovText(&c, head, 14.5f * s, x, 70 * s, v.detail, ovHex(OV_FG2), 1.f, 0, maxw);
    if (v.progress >= 0) {                                   // a hairline showing how much of the minute is left
        ovBar(c, 10 * s, (OV_H - 4) * s, (OV_W - 20) * s, 1.5f * s, ovHex(OV_LINE), 1.f);
        ovBar(c, 10 * s, (OV_H - 4) * s, (OV_W - 20) * s * ovClamp(v.progress), 1.5f * s, col, .9f);
    }
}
