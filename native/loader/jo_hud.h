// SPDX-License-Identifier: GPL-3.0-only WITH LicenseRef-JO-Steamworks-MGSV-exception
// Copyright (C) 2026 Hound Protocol and contributors
// The probe HUD (loader 0.6.0, Lexicon/probe-overlay.md): the start-up banner, the prompt panel, the verdict column with
// its event log, and the controls. Drawn in software (ov_render.h) into one picture per panel; the loader shows each
// in its own small layered window, and tools/overlay_preview draws the same pictures on Linux. Platform independent:
// this file only paints. Sizes are for 1080p and scale with the game's height. Written from scratch (HP-POL-003).
#pragma once
#include "ov_render.h"
#include <cstdio>
#include <unordered_map>

enum HudTone { HT_WHITE, HT_AMBER, HT_RED, HT_GREEN, HT_DIM };
enum { HR_ROW, HR_HEAD, HR_SEL };   // 7-1B: a normal row, a group header (amber, no value), the row that is running now (lighter band)
struct HudRow { char k[32] = ""; char v[24] = ""; int tone = HT_WHITE; float flash = -1; int kind = HR_ROW; };   // flash: seconds since a verdict landed, -1 none
struct HudLine { char txt[80] = ""; int tone = HT_WHITE; float age = 0; };
// Opening and closing: t = seconds since the panel opened; close = seconds since it started closing, -1 while open
struct HudAnim { float t = 99, close = -1; };
struct HudBanner { HudAnim a; char status[40] = ""; int statusTone = HT_AMBER; HudRow rows[6]; int nrows = 0; float rowAge[6] = {}; float bar = 0; };
struct HudPrompt {
    HudAnim a; char tab[32] = "", right[32] = "", head[48] = "", timer[12] = "", sub[96] = "";
    int headTone = HT_AMBER; float headAge = 99;          // headAge: seconds since the headline changed (it decodes in)
    int nbars = 0; char barLab[2][8] = {}; float bar[2] = {}; int barTone[2] = {};
};
static const int HUD_LEFT_MAX = 48;
struct HudLeft { HudAnim a; char tab[16] = ""; HudRow rows[HUD_LEFT_MAX]; int nrows = 0; HudLine log[3]; int nlog = 0; bool panel = true; };
struct HudRight { HudAnim a; bool compact = false; bool bronze = false; char hideKey[8] = "F7"; };   // bronze: the short key list for Bronze tests (S6)   // compact: the HUD is hidden, one line says how to bring it back
struct HudSplash { HudAnim a; float progress = 0; char version[24] = ""; };
// Design tokens for the Bronze HUD (S6): every new element takes its sizes from here, so a change is one line.
// Type: small (keys, times, labels), medium (body, detail), large (headlines). Space: panel padding and the gap between blocks.
static const float kTypeSm = 14, kTypeMd = 16, kTypeLg = 19, kPadB = 14, kGapB = 8, kLineMd = 19, kHintH = 38;
// S6: the error strip under the session panel. Exact detail, never clipped (it wraps), so a screenshot is enough to report a problem.
struct HudErr { char code[20] = "", what[100] = "", detail[160] = "", fix[100] = "", at[12] = ""; int tone = HT_RED; };
struct HudErrs { HudAnim a; HudErr e[2]; int n = 0; };
// S6: the idle hint. Not linked: one small window, "F9 TO LINK TO <partner>", and nothing else. SYNC and CONTROLS only show while linking or linked.
struct HudHint { HudAnim a; char key[8] = "", what[40] = "", name[40] = ""; };
struct HudStyle { float s = 1; float backing = .55f; bool motion = true; double clock = 0; };
struct HudLogo { int w = 0, h = 0; const unsigned char *ga = nullptr; };   // grey and alpha pairs

static const uint32_t HUD_INK = 0xE9ECE6, HUD_AMB = 0xF2C14E, HUD_RED = 0xF0786E, HUD_GRN = 0xA0DCA0, HUD_BACK = 0x0A1214;
static inline OvRGB hudCol(int t) { return ovHex(t == HT_AMBER ? HUD_AMB : t == HT_RED ? HUD_RED : t == HT_GREEN ? HUD_GRN : HUD_INK); }
static inline float hudAlpha(int t) { return t == HT_DIM ? .45f : .9f; }
static inline float hudEase(float a) { a = ovClamp(a); return 1 - (1 - a) * (1 - a) * (1 - a); }

// Text through a small glyph cache: the HUD redraws often, and making each letter's picture is the slow part
struct HudGlyph { int x0 = 0, y0 = 0, w = 0, h = 0; std::vector<unsigned char> px; };
static float hudStr(OvCanvas *c, const OvFont &f, float size, float x, float y, const char *s, OvRGB col, float a, float track) {
    static std::unordered_map<uint64_t, HudGlyph> cache;
    if (!f.ok) return 0;
    if (cache.size() > 4000) cache.clear();
    float sc = stbtt_ScaleForPixelHeight(&f.f, size), pen = x; int prev = 0;
    uint64_t fk = ((uint64_t)(uintptr_t)&f & 0xFFFF) << 48, sk = (uint64_t)(size * 4 + .5f) << 32;
    while (*s) {
        int cp = ovNext(s);
        if (!stbtt_FindGlyphIndex(&f.f, cp)) cp = '?';
        if (prev) pen += sc * stbtt_GetCodepointKernAdvance(&f.f, prev, cp);
        int adv, lsb; stbtt_GetCodepointHMetrics(&f.f, cp, &adv, &lsb);
        if (c && a > 0) {
            int q = (int)((pen - floorf(pen)) * 4) & 3; float sx = q / 4.f;
            uint64_t key = fk | sk | ((uint64_t)q << 24) | (uint64_t)(cp & 0xFFFFFF);
            auto it = cache.find(key);
            if (it == cache.end()) {
                HudGlyph g; int x1, y1; stbtt_GetCodepointBitmapBoxSubpixel(&f.f, cp, sc, sc, sx, 0, &g.x0, &g.y0, &x1, &y1);
                g.w = x1 - g.x0; g.h = y1 - g.y0;
                if (g.w > 0 && g.h > 0) { g.px.assign((size_t)g.w * g.h, 0); stbtt_MakeCodepointBitmapSubpixel(&f.f, g.px.data(), g.w, g.h, g.w, sc, sc, sx, 0, cp); }
                it = cache.emplace(key, std::move(g)).first;
            }
            const HudGlyph &g = it->second; int bx = (int)floorf(pen) + g.x0, by = (int)y + g.y0;
            for (int j = 0; j < g.h; j++)
                for (int i = 0; i < g.w; i++) { unsigned char v = g.px[(size_t)j * g.w + i]; if (v) c->blend(bx + i, by + j, col, a * v / 255.f); }
        }
        pen += adv * sc + track; prev = cp;
    }
    return pen - x - track;
}
// Sizes here are em sizes, as in the design (CSS font-size); stb_truetype's "pixel height" spans ascent to descent
static float hudEm(const OvFont &f) {
    if (!f.ok) return 1;
    return stbtt_ScaleForMappingEmToPixels(&f.f, 1) / stbtt_ScaleForPixelHeight(&f.f, 1);
}
// Text with a soft shadow; amber and red get a faint glow. Baseline at y. Returns the width.
static float hudText(OvCanvas *c, const OvFont &f, float size, float x, float y, const char *s, int tone, float a, float track, float s1) {
    size *= hudEm(f);
    if (c && a > 0) {
        OvRGB col = hudCol(tone); float al = hudAlpha(tone) * a;
        hudStr(c, f, size, x + s1, y + s1, s, ovHex(0), .7f * a, track);
        if (tone == HT_AMBER || tone == HT_RED)
            for (int k = 0; k < 4; k++) hudStr(c, f, size, x + (k == 0 ? -s1 : k == 1 ? s1 : 0), y + (k == 2 ? -s1 : k == 3 ? s1 : 0), s, col, .10f * a, track);
        hudStr(c, f, size, x, y, s, col, al, track);
    }
    return hudStr(nullptr, f, size, x, y, s, ovHex(0), 0, track);
}
static float hudWidth(const OvFont &f, float size, const char *s, float track) { return hudStr(nullptr, f, size * hudEm(f), 0, 0, s, ovHex(0), 0, track); }
// Text kept inside a box of width maxW (0.8.0): drawn as is when it fits; a little too wide, it shrinks (to minScale of
// its size at most, so it stays readable); still too wide, it rolls from right to left to show the rest (roll=true and
// motion on) or is cut at a whole character with an ellipsis. Never runs past maxW. Returns the width drawn.
// Rolling: the start shows 1.5 s, the text slides 40 px a second (at 1080p) until its end shows, holds 1.5 s, fades
// back to the start. Both edges fade where letters are hidden. g_hudNow is the HUD clock in seconds; a draw that rolled
// sets g_hudRolling, so the loader paints that panel again (30 times a second) while it moves.
static double g_hudNow = 0; static bool g_hudMarquee = true; static int g_hudRolling = 0;
static void hudOver(OvCanvas &dst, const OvCanvas &src, int ox, int oy, float fadeL, float fadeR, float a) {
    for (int y = 0; y < src.h; y++) {
        int dy = oy + y; if (dy < 0 || dy >= dst.h) continue;
        for (int x = 0; x < src.w; x++) {
            int dx = ox + x; if (dx < 0 || dx >= dst.w) continue;
            uint32_t q = src.px[(size_t)y * src.w + x]; if (!q) continue;
            float m = a;
            if (fadeL > 0 && x < fadeL) m *= x / fadeL;
            if (fadeR > 0 && src.w - 1 - x < fadeR) m *= (src.w - 1 - x) / fadeR;
            if (m <= 0) continue;
            float sa = (q >> 24) / 255.f * m, sr = ((q >> 16) & 255) / 255.f * m, sg = ((q >> 8) & 255) / 255.f * m, sb = (q & 255) / 255.f * m;
            uint32_t &d = dst.px[(size_t)dy * dst.w + dx]; float k = 1 - sa;
            float da = (d >> 24) / 255.f, dr = ((d >> 16) & 255) / 255.f, dg = ((d >> 8) & 255) / 255.f, db = (d & 255) / 255.f;
            d = ((uint32_t)((sa + da * k) * 255 + .5f) << 24) | ((uint32_t)((sr + dr * k) * 255 + .5f) << 16) | ((uint32_t)((sg + dg * k) * 255 + .5f) << 8) | (uint32_t)((sb + db * k) * 255 + .5f);
        }
    }
}
static float hudTextFit(OvCanvas *c, const OvFont &f, float size, float x, float y, const char *s, int tone, float a, float track, float s1, float maxW, float minScale = .8f, bool roll = true) {
    if (maxW <= 0) return 0;
    float w = hudWidth(f, size, s, track);
    if (w <= maxW) return hudText(c, f, size, x, y, s, tone, a, track, s1);
    float sc = maxW / w;
    if (sc >= minScale) return hudText(c, f, size * sc, x, y, s, tone, a, track * sc, s1);
    float sz = size * minScale, tr = track * minScale;
    if (roll && g_hudMarquee && c) {
        float full = hudWidth(f, sz, s, tr), over = full - maxW, px1080 = s1 > 0 ? s1 : 1;
        float hold = 1.5f, slide = over / (40 * px1080), fade = .3f, T = hold + slide + hold + fade;
        float t = (float)fmod(g_hudNow, (double)T), off = t < hold ? 0 : t < hold + slide ? (t - hold) * 40 * px1080 : over;
        float fa = t > hold + slide + hold ? 1 - (t - hold - slide - hold) / fade : 1;
        float lineH = sz * 1.7f, base = sz * 1.25f;
        OvCanvas tc; tc.reset((int)ceilf(maxW), (int)ceilf(lineH));
        hudText(&tc, f, sz, -off, base, s, tone, 1, tr, s1);
        float edge = 14 * px1080;
        hudOver(*c, tc, (int)lroundf(x), (int)lroundf(y - base), off > .5f ? edge : 0, off < over - .5f ? edge : 0, a * fa);
        g_hudRolling = 1;
        return maxW;
    }
    char buf[160]; size_t n = strlen(s); if (n > sizeof buf - 4) n = sizeof buf - 4;
    while (n > 0) {
        do n--; while (n > 0 && ((unsigned char)s[n] & 0xC0) == 0x80);   // back to the start of a whole character
        size_t m = n; while (m > 0 && s[m - 1] == ' ') m--;
        memcpy(buf, s, m); memcpy(buf + m, "\xE2\x80\xA6", 4);
        if (hudWidth(f, sz, buf, tr) <= maxW) return hudText(c, f, sz, x, y, buf, tone, a, tr, s1);
    }
    return 0;
}
// The decode effect: characters not yet "landed" show as random symbols, left to right over p (0..1)
static void hudScramble(char *out, size_t n, const char *in, float p, unsigned seed) {
    static const char G[] = "#/<>*+=01";
    size_t len = strlen(in), k = (size_t)(ovClamp(p) * len); if (len >= n) len = n - 1;
    for (size_t i = 0; i < len; i++) {
        unsigned char ch = (unsigned char)in[i];
        if (i < k || ch == ' ' || ch >= 0x80) out[i] = (char)ch;
        else { unsigned h = (seed + (unsigned)i * 2654435761u) ^ (seed >> 7); out[i] = G[h % (sizeof G - 1)]; }
    }
    out[len] = 0;
}
// Panel parts
static void hudBacking(OvCanvas &c, float w, float h, float a) {   // the picture is clear here: one premultiplied colour
    (void)w; (void)h; OvRGB k = ovHex(HUD_BACK);
    uint32_t v = ((uint32_t)(a * 255 + .5f) << 24) | ((uint32_t)(k.r * a * 255 + .5f) << 16) | ((uint32_t)(k.g * a * 255 + .5f) << 8) | (uint32_t)(k.b * a * 255 + .5f);
    std::fill(c.px.begin(), c.px.end(), v);
}
static void hudBrackets(OvCanvas &c, float w, float h, float s) {
    OvRGB k = ovHex(HUD_INK); float L = 16 * s, T = 2 * s, ed = 1 * s;
    ovBar(c, 0, 0, w, ed, k, .10f); ovBar(c, 0, h - ed, w, ed, k, .10f); ovBar(c, 0, 0, ed, h, k, .10f); ovBar(c, w - ed, 0, ed, h, k, .10f);
    ovBar(c, 0, 0, L, T, k, .75f); ovBar(c, 0, 0, T, L, k, .75f);
    ovBar(c, w - L, 0, L, T, k, .75f); ovBar(c, w - T, 0, T, L, k, .75f);
    ovBar(c, 0, h - T, L, T, k, .75f); ovBar(c, 0, h - L, T, L, k, .75f);
    ovBar(c, w - L, h - T, L, T, k, .75f); ovBar(c, w - T, h - L, T, L, k, .75f);
}
// The panel title (7-1B): amber letters with a thin amber rule under them, like the game's menu headings
static float hudTab(OvCanvas &c, const OvFont &f, float x, float y, const char *s, float sc, float a) {
    float size = 18 * sc, tw = hudWidth(f, size, s, 2 * sc), h = 23 * sc;
    hudText(&c, f, size, x + 2 * sc, y + 17 * sc, s, HT_AMBER, a, 2 * sc, sc);
    ovBar(c, x + 2 * sc, y + h - 1 * sc, fmaxf(tw, 40 * sc), 1.5f * sc, ovHex(HUD_AMB), .75f * a);
    return h;
}
// x that centres a tab (text and underline) in a panel of width W
static float hudTabCx(const OvFont &f, float W, float sc, const char *s) { return (W - fmaxf(hudWidth(f, 18 * sc, s, 2 * sc), 40 * sc)) / 2 - 2 * sc; }
// A gauge of fine tick marks, like the game's ammo bar; fill 0..1
static void hudTicks(OvCanvas &c, float x, float y, float w, float h, float fill, int tone, float s, float a) {
    OvRGB on = hudCol(tone), off = ovHex(HUD_INK);
    for (float px = 0; px + 2 * s <= w; px += 6 * s) {
        bool lit = px < w * ovClamp(fill);
        ovBar(c, x + px, y, 2 * s, h, lit ? on : off, (lit ? .92f : .20f) * a);
    }
}
// The mark, faint, centred in a box of height bh
static void hudLogoDraw(OvCanvas &c, const HudLogo &L, float cx, float cy, float bh, float a) {
    if (!L.ga || L.w <= 0 || L.h <= 0) return;
    float sc = bh / L.h, bw = L.w * sc;
    int x0 = (int)(cx - bw / 2), y0 = (int)(cy - bh / 2);
    for (int y = 0; y < (int)bh; y++)
        for (int x = 0; x < (int)bw; x++) {
            int sx = (int)(x / sc), sy = (int)(y / sc); if (sx >= L.w || sy >= L.h) continue;
            const unsigned char *p = L.ga + 2 * ((size_t)sy * L.w + sx); if (!p[1]) continue;
            float g = fminf(1.f, p[0] / 255.f * 1.6f);
            c.blend(x0 + x, y0 + y, { g, g, g }, a * p[1] / 255.f);
        }
}

// ---- composing: open/close and the side panels' tilt ----
// Bilinear sample of premultiplied pixels in 8-bit fixed point (two channels at a time); outside the picture is clear
static inline uint32_t hudPx(const OvCanvas &c, int x, int y) { return (x < 0 || y < 0 || x >= c.w || y >= c.h) ? 0 : c.px[(size_t)y * c.w + x]; }
static inline uint32_t hudLerp(uint32_t a, uint32_t b, uint32_t f) {   // f 0..256
    uint32_t rb = ((a & 0x00FF00FF) * (256 - f) + (b & 0x00FF00FF) * f) >> 8, ag = (((a >> 8) & 0x00FF00FF) * (256 - f) + ((b >> 8) & 0x00FF00FF) * f) >> 8;
    return (rb & 0x00FF00FF) | ((ag & 0x00FF00FF) << 8);
}
static inline uint32_t hudSample(const OvCanvas &c, float x, float y) {
    float fx = x - .5f, fy = y - .5f; int x0 = (int)floorf(fx), y0 = (int)floorf(fy);
    uint32_t ax = (uint32_t)((fx - x0) * 256), ay = (uint32_t)((fy - y0) * 256);
    return hudLerp(hudLerp(hudPx(c, x0, y0), hudPx(c, x0 + 1, y0), ax), hudLerp(hudPx(c, x0, y0 + 1), hudPx(c, x0 + 1, y0 + 1), ax), ay);
}
static inline uint32_t hudFade(uint32_t p, float alpha) { return hudLerp(0, p, (uint32_t)(alpha * 256)); }
// tilt: 0 flat, 1 left panel (its right side further away), -1 right panel (its left side further away)
static const float HUD_TILT_W = .93f, HUD_TILT_FAR = .92f;
static void hudCompose(OvCanvas &out, const OvCanvas &flat, int tilt, float scaleX, float scaleY, float alpha) {
    int W = tilt ? (int)ceilf(flat.w * HUD_TILT_W) : flat.w;
    if (!tilt && scaleX >= 1 && scaleY >= 1 && alpha >= 1) { out.w = flat.w; out.h = flat.h; out.px = flat.px; return; }   // nothing to do
    out.reset(W, flat.h);
    if (alpha <= 0 || scaleX <= 0 || scaleY <= 0 || !W) return;
    float cy = flat.h / 2.f;
    static std::vector<float> xs, rk; xs.resize(W); rk.resize(W);
    for (int X = 0; X < W; X++) {
        float u = (X + .5f) / W, rs = 1;
        if (tilt) { float away = tilt > 0 ? u : 1 - u; rs = 1 - (1 - HUD_TILT_FAR) * away; }
        xs[X] = u * flat.w / scaleX; rk[X] = 1 / (rs * scaleY);   // opening grows from the left edge, closing squeezes to the middle
    }
    for (int Y = 0; Y < out.h; Y++) {
        uint32_t *row = &out.px[(size_t)Y * W]; float dy = Y + .5f - cy;
        for (int X = 0; X < W; X++) {
            float x = xs[X], y = cy + dy * rk[X];
            if (x < 0 || x >= flat.w || y < 0 || y >= flat.h) continue;
            uint32_t p = hudSample(flat, x, y);
            row[X] = alpha < 1 ? hudFade(p, alpha) : p;
        }
    }
}
// Open/close progress for a panel. Returns false when nothing at all should show.
struct HudFx { float sx = 1, sy = 1, alpha = 1, content = 1, edge = 0; };
static bool hudFx(const HudAnim &a, const HudStyle &st, HudFx &fx) {
    if (!st.motion) { fx = HudFx(); return a.close < 0; }
    if (a.close >= 0) {
        float q = ovClamp(a.close / .32f);
        if (q >= 1) return false;
        if (q < .55f) fx.sy = 1 - .95f * (q / .55f); else { fx.sy = .05f; fx.sx = 1 - (q - .55f) / .45f; fx.alpha = fx.sx; }
        return true;
    }
    fx.sx = fmaxf(.001f, hudEase(a.t / .28f)); fx.content = ovClamp((a.t - .26f) / .2f); fx.edge = 1 - ovClamp(a.t / .45f);
    return true;
}
static void hudEdge(OvCanvas &out, const HudFx &fx, float s) {
    if (fx.edge <= 0) return;
    float x = out.w * fx.sx - 2 * s; ovBar(out, x, 0, 2 * s, out.h, ovHex(0xFFFFFF), fx.edge);
}

// ---- the panels. Each returns false when it draws nothing. ----
static bool hudDrawBanner(OvCanvas &out, const HudBanner &b, const OvFont &hf, const OvFont &mf, const HudLogo &logo, const HudStyle &st) {
    HudFx fx; if (!hudFx(b.a, st, fx)) { out.reset(0, 0); return false; }
    float s = st.s, W = 560 * s, pad = 16 * s, rowH = 26 * s, H = 10 * s + 23 * s + 8 * s + 5 * rowH + 10 * s + 11 * s + 12 * s;
    OvCanvas flat; flat.reset((int)ceilf(W), (int)ceilf(H));
    hudBacking(flat, W, H, st.backing);
    hudLogoDraw(flat, logo, W / 2, H / 2, H * .94f, .09f);
    hudBrackets(flat, W, H, s);
    float ca = fx.content; unsigned seed = (unsigned)(st.clock * 30);
    char tmp[64];
    float p = st.motion ? ovClamp((b.a.t - .28f) / .42f) : 1;
    hudScramble(tmp, sizeof tmp, "JOINT OPERATIONS", p, seed); float tabW = hudWidth(hf, 17 * s, tmp, 2 * s) + 14 * s; hudTab(flat, hf, pad, 10 * s, tmp, s, ca);
    hudScramble(tmp, sizeof tmp, b.status, p, seed + 7);
    { float room = W / 2 - tabW / 2 - pad - 12 * s, sw = fminf(hudWidth(mf, 16 * s, tmp, 1 * s), room);
      hudTextFit(&flat, mf, 16 * s, W - pad - sw, 10 * s + 17 * s, tmp, b.statusTone, ca, 1 * s, s, room); }
    for (int i = 0; i < b.nrows && i < 5; i++) {
        float ra = st.motion ? ovClamp(b.rowAge[i] / .22f) : 1, y = 10 * s + 23 * s + 8 * s + (i + 1) * rowH - 7 * s, dx = -6 * s * (1 - ra);
        hudScramble(tmp, sizeof tmp, b.rows[i].v, st.motion ? ovClamp(b.rowAge[i] / .26f) : 1, seed + 31 * i);
        char v[40]; snprintf(v, sizeof v, "%s%s", b.rows[i].tone == HT_DIM ? "\xE2\x96\xA1 " : "\xE2\x96\xA0 ", tmp);
        float room = W - 2 * pad - 10 * s, kw = fminf(hudWidth(mf, 16 * s, b.rows[i].k, 1 * s), room * .5f), vw = fminf(hudWidth(mf, 16 * s, v, 1 * s), room - kw);
        hudTextFit(&flat, mf, 16 * s, pad + dx, y, b.rows[i].k, HT_WHITE, ca * ra, 1 * s, s, W - 2 * pad - vw - 10 * s);
        hudTextFit(&flat, mf, 16 * s, W - pad - vw + dx, y, v, b.rows[i].tone, ca * ra, 1 * s, s, vw);
    }
    hudTicks(flat, pad, H - 12 * s - 11 * s, W - 2 * pad, 11 * s, b.bar, HT_AMBER, s, ca);
    hudCompose(out, flat, 0, fx.sx, fx.sy, fx.alpha); hudEdge(out, fx, s);
    return true;
}

static bool hudDrawPrompt(OvCanvas &out, const HudPrompt &p, const OvFont &hf, const OvFont &mf, const HudLogo &logo, const HudStyle &st) {
    HudFx fx; if (!hudFx(p.a, st, fx)) { out.reset(0, 0); return false; }
    float s = st.s, W = 430 * s, pad = 14 * s;
    float H = 9 * s + 23 * s + 10 * s + 28 * s + (p.sub[0] ? 22 * s : 0) + p.nbars * 21 * s + 12 * s;
    OvCanvas flat; flat.reset((int)ceilf(W), (int)ceilf(H));
    hudBacking(flat, W, H, st.backing);
    hudLogoDraw(flat, logo, W / 2, H / 2, H * .94f, .06f);
    hudBrackets(flat, W, H, s);
    float ca = fx.content; unsigned seed = (unsigned)(st.clock * 30); char tmp[96];
    float p0 = st.motion ? ovClamp((p.a.t - .28f) / .42f) : 1;
    hudScramble(tmp, sizeof tmp, p.tab, p0, seed); float tabW = hudWidth(hf, 17 * s, tmp, 2 * s) + 14 * s; hudTab(flat, hf, hudTabCx(hf, W, s, tmp), 9 * s, tmp, s, ca);
    { float room = W - 2 * pad - tabW - 12 * s, rw = fminf(hudWidth(mf, 16 * s, p.right, 0), room);
      hudTextFit(&flat, mf, 16 * s, W - pad - rw, 9 * s + 17 * s, p.right, HT_DIM, ca, 0, s, room); }
    float y = 9 * s + 23 * s + 10 * s + 22 * s;
    float tw = p.timer[0] ? hudWidth(mf, 26 * s, p.timer, 0) : 0;
    if (p.timer[0]) hudText(&flat, mf, 26 * s, W - pad - tw, y, p.timer, HT_WHITE, ca, 0, s);
    float hp = st.motion ? fminf(p0, ovClamp(p.headAge / .38f)) : 1;
    hudScramble(tmp, sizeof tmp, p.head, hp, seed + 3);
    hudTextFit(&flat, hf, 25 * s, pad, y, tmp, p.headTone, ca, 3 * s, s, W - 2 * pad - (tw > 0 ? tw + 14 * s : 0), .8f, false);   // the headline never rolls: shrink, then cut
    y += 6 * s;
    if (p.sub[0]) { y += 20 * s; hudTextFit(&flat, hf, 16 * s, pad, y - 4 * s, p.sub, HT_DIM, ca * 1.4f > 1 ? 1 : ca * 1.4f, .5f * s, s, W - 2 * pad); }
    for (int i = 0; i < p.nbars && i < 2; i++) {
        y += 21 * s;
        hudText(&flat, mf, 14 * s, pad, y, p.barLab[i], p.barTone[i] == HT_AMBER ? HT_AMBER : HT_DIM, ca, 0, s);
        hudTicks(flat, pad + 54 * s, y - 11 * s, W - 2 * pad - 54 * s, 11 * s, p.bar[i], p.barTone[i], s, ca);
    }
    hudCompose(out, flat, 0, fx.sx, fx.sy, fx.alpha); hudEdge(out, fx, s);
    return true;
}


// Word wrap into at most two lines of the given width (the second line is cut with an ellipsis if it still does not fit)
static int hudWrap2(const OvFont &f, float size, float track, const char *txt, float maxW, char l0[160], char l1[160]) {
    l0[0] = l1[0] = 0; if (!txt[0]) return 0;
    if (hudWidth(f, size, txt, track) <= maxW) { snprintf(l0, 160, "%s", txt); return 1; }
    char buf[160]; snprintf(buf, sizeof buf, "%s", txt); int cut = -1;
    for (int i = 0; buf[i]; i++) { if (buf[i] == ' ') { char sv = buf[i]; buf[i] = 0; float w = hudWidth(f, size, buf, track); buf[i] = sv; if (w <= maxW) cut = i; else break; } }
    if (cut < 0) { snprintf(l0, 160, "%s", txt); return 1; }
    snprintf(l0, 160, "%.*s", cut, txt); snprintf(l1, 160, "%s", txt + cut + 1);
    while (strlen(l1) > 1 && hudWidth(f, size, l1, track) > maxW) { size_t n = strlen(l1); l1[n - 1] = 0; if (n > 4) { l1[n - 2] = '.'; l1[n - 3] = '.'; l1[n - 4] = '.'; l1[n - 1] = 0; } }
    return 2;
}
// The error strip: one block per error, newest first: a code chip, the headline, the session second, the exact detail, what to try
static float hudErrsHeight(const HudErrs &es, const OvFont &hf, float s) {
    float W = 430 * s, pad = kPadB * s, H = kGapB * s; char a[160], b[160];
    for (int i = 0; i < es.n && i < 2; i++) { int ln = hudWrap2(hf, kTypeMd * s, .3f * s, es.e[i].detail, W - 2 * pad, a, b); H += 26 * s + ln * kLineMd * s + (es.e[i].fix[0] ? 20 * s : 0) + kGapB * s; }
    return H;
}
static bool hudDrawErrors(OvCanvas &out, const HudErrs &es, const OvFont &hf, const OvFont &mf, const HudStyle &st) {
    HudFx fx; if (es.n <= 0 || !hudFx(es.a, st, fx)) { out.reset(0, 0); return false; }
    float s = st.s, W = 430 * s, pad = kPadB * s, H = hudErrsHeight(es, hf, s);
    OvCanvas flat; flat.reset((int)ceilf(W), (int)ceilf(H)); hudBacking(flat, W, H, st.backing); hudBrackets(flat, W, H, s);
    float ca = fx.content, y = kGapB * s; char a[160], b[160];
    for (int i = 0; i < es.n && i < 2; i++) {
        const HudErr &e = es.e[i]; float k = i == 0 ? 1.f : .72f;
        hudTab(flat, hf, pad, y + 1 * s, e.code, s, ca * k); float cw = fmaxf(hudWidth(hf, 18 * s, e.code, 2 * s), 40 * s) + 6 * s;
        float tw = e.at[0] ? hudWidth(mf, kTypeSm * s, e.at, 0) : 0;
        if (e.at[0]) hudText(&flat, mf, kTypeSm * s, W - pad - tw, y + 17 * s, e.at, HT_DIM, ca * k, 0, s);
        hudTextFit(&flat, hf, kTypeLg * s, pad + cw + 8 * s, y + 18 * s, e.what, e.tone, ca * k, 1 * s, s, W - 2 * pad - cw - 16 * s - tw);
        y += 26 * s; int ln = hudWrap2(hf, kTypeMd * s, .3f * s, e.detail, W - 2 * pad, a, b);
        if (ln >= 1) hudText(&flat, hf, kTypeMd * s, pad, y + 12 * s, a, HT_WHITE, ca * .85f * k, .3f * s, s);
        if (ln >= 2) hudText(&flat, hf, kTypeMd * s, pad, y + 30 * s, b, HT_WHITE, ca * .85f * k, .3f * s, s);
        y += ln * kLineMd * s;
        if (e.fix[0]) { hudText(&flat, mf, kTypeSm * s, pad, y + 14 * s, "TRY", HT_AMBER, ca * k, 1 * s, s); hudTextFit(&flat, hf, kTypeMd * s, pad + 40 * s, y + 14 * s, e.fix, HT_AMBER, ca * k, .3f * s, s, W - 2 * pad - 40 * s); y += 20 * s; }
        y += kGapB * s;
    }
    hudCompose(out, flat, 0, fx.sx, fx.sy, fx.alpha); hudEdge(out, fx, s);
    return true;
}


static bool hudDrawHint(OvCanvas &out, const HudHint &h, const OvFont &hf, const OvFont &mf, const HudStyle &st) {
    HudFx fx; if (!h.what[0] || !hudFx(h.a, st, fx)) { out.reset(0, 0); return false; }
    float s = st.s, pad = kPadB * s, H = kHintH * s, x = pad;
    float kw = h.key[0] ? fmaxf(30 * s, hudWidth(mf, kTypeSm * s, h.key, 0) + 10 * s) : 0;
    float ww = hudWidth(hf, kTypeMd * s, h.what, 1.5f * s), nw = h.name[0] ? hudWidth(hf, kTypeLg * s, h.name, 1 * s) : 0;
    float W = 2 * pad + (kw ? kw + 10 * s : 0) + ww + (nw ? 9 * s + nw : 0);
    OvCanvas flat; flat.reset((int)ceilf(W), (int)ceilf(H)); hudBacking(flat, W, H, st.backing); hudBrackets(flat, W, H, s);
    float ca = fx.content, ky = (H - 19 * s) / 2;
    if (kw) {
        ovBar(flat, x, ky, kw, 1 * s, ovHex(HUD_INK), .6f * ca); ovBar(flat, x, ky + 18 * s, kw, 1 * s, ovHex(HUD_INK), .6f * ca);
        ovBar(flat, x, ky, 1 * s, 19 * s, ovHex(HUD_INK), .6f * ca); ovBar(flat, x + kw - 1 * s, ky, 1 * s, 19 * s, ovHex(HUD_INK), .6f * ca);
        hudText(&flat, mf, kTypeSm * s, x + (kw - hudWidth(mf, kTypeSm * s, h.key, 0)) / 2, ky + 14 * s, h.key, HT_WHITE, ca, 0, s); x += kw + 10 * s;
    }
    hudText(&flat, hf, kTypeMd * s, x, ky + 15 * s, h.what, HT_DIM, ca, 1.5f * s, s); x += ww;
    if (nw) hudText(&flat, hf, kTypeLg * s, x + 9 * s, ky + 15.5f * s, h.name, HT_AMBER, ca, 1 * s, s);
    hudCompose(out, flat, 0, fx.sx, fx.sy, fx.alpha); hudEdge(out, fx, s);
    return true;
}

// 7-1B: the left panel lists every action of the running routine, one named row each; tall lists run in two columns
struct HudLeftLay { int cols = 1, per = 0, shown = 0; float rowH = 0, colW = 0, W = 0, top = 0, PH = 0; };
static HudLeftLay hudLeftLay(int nrows, float s) {
    HudLeftLay L; int n = nrows > HUD_LEFT_MAX ? HUD_LEFT_MAX : nrows;
    L.rowH = (n > 14 ? 21.f : 25.f) * s; L.top = 38 * s; L.colW = 250 * s;
    int perMax = (int)((640 * s - L.top - 8 * s) / L.rowH); if (perMax < 4) perMax = 4;
    L.cols = n <= perMax ? 1 : 2; L.per = L.cols == 1 ? n : (n + 1) / 2; if (L.per > perMax) L.per = perMax;
    L.shown = n < L.cols * L.per ? n : L.cols * L.per; L.W = L.cols * L.colW + (L.cols - 1) * 6 * s; L.PH = L.top + L.per * L.rowH + 8 * s;
    return L;
}
static void hudChip(OvCanvas &c, const OvFont &f, float xr, float y0, float h, const char *v, int tone, float a, float s, float maxW) {
    // The status chip, right-aligned at xr: amber outline = now, white outline = done, red block = redo or failed, plain text for the rest
    float size = 14.5f * s, tw = hudWidth(f, size, v, 1 * s); if (tw > maxW - 12 * s) { size *= (maxW - 12 * s) / tw; tw = maxW - 12 * s; }
    float w = tw + 12 * s, x = xr - w; OvRGB col = hudCol(tone);
    if (tone == HT_DIM) { hudText(&c, f, size, xr - tw - 6 * s, y0 + h * .5f + 4.5f * s, v, tone, a, 1 * s, s); return; }
    if (tone == HT_RED) ovBar(c, x, y0, w, h, ovHex(HUD_RED), .85f * a);
    else { float al = .85f * a; ovBar(c, x, y0, w, 1 * s, col, al); ovBar(c, x, y0 + h - 1 * s, w, 1 * s, col, al); ovBar(c, x, y0, 1 * s, h, col, al); ovBar(c, x + w - 1 * s, y0, 1 * s, h, col, al); }
    if (tone == HT_RED) hudStr(&c, f, size * hudEm(f), x + 6 * s, y0 + h * .5f + 4.5f * s, v, ovHex(0x1A0806), a, 1 * s);
    else hudText(&c, f, size, x + 6 * s, y0 + h * .5f + 4.5f * s, v, tone, a, 1 * s, s);
}
static bool hudDrawLeft(OvCanvas &out, const HudLeft &l, const OvFont &hf, const OvFont &mf, const HudStyle &st) {
    (void)mf;
    HudFx fx; bool panel = l.panel && hudFx(l.a, st, fx);
    if (!panel && !l.nlog) { out.reset(0, 0); return false; }
    if (!panel) fx = HudFx();
    float s = st.s, pad = 12 * s; HudLeftLay L = hudLeftLay(l.nrows, s);
    float PH = panel ? L.PH : 0, W = panel ? L.W : 250 * s;
    float logH = l.nlog * 30 * s, H = PH + (panel && l.nlog ? 10 * s : 0) + logH;
    OvCanvas flat; flat.reset((int)ceilf(W + 40 * s), (int)ceilf(H < 1 ? 1 : H));     // the log may run wider than the panel
    unsigned seed = (unsigned)(st.clock * 30); char tmp[80];
    if (panel) {
        OvCanvas pc; pc.reset((int)ceilf(W), (int)ceilf(PH));
        hudBacking(pc, W, PH, st.backing); hudBrackets(pc, W, PH, s);
        float ca = fx.content, p0 = st.motion ? ovClamp((l.a.t - .28f) / .42f) : 1;
        hudScramble(tmp, sizeof tmp, l.tab, p0, seed); hudTab(pc, hf, hudTabCx(hf, W, s, tmp), 9 * s, tmp, s, ca);
        for (int i = 0; i < L.shown; i++) {
            const HudRow &r = l.rows[i]; int col = i / L.per, ri = i % L.per;
            float x0 = col * (L.colW + 6 * s), y0 = L.top + ri * L.rowH, x1 = x0 + L.colW, cw = L.colW;
            float ra = st.motion ? ovClamp((l.a.t - .45f - i * .03f) / .22f) : 1, dx = -6 * s * (1 - ra), base = y0 + L.rowH * .5f + 6.2f * s;
            if (r.kind == HR_HEAD) {
                hudText(&pc, hf, 14 * s, x0 + pad + dx, base, r.k, HT_AMBER, ca * ra, 2 * s, s);
                ovBar(pc, x0 + pad, y0 + L.rowH - 2 * s, cw - 2 * pad, 1 * s, ovHex(HUD_AMB), .35f * ca * ra); continue;
            }
            if (r.kind == HR_SEL) ovBar(pc, x0 + 3 * s, y0, cw - 6 * s, L.rowH, ovHex(0xC8D2CE), .20f * ca * ra);
            else ovBar(pc, x0 + pad, y0 + L.rowH - 1 * s, cw - 2 * pad, 1 * s, ovHex(HUD_INK), .09f * ca * ra);
            if (r.flash >= 0 && r.flash < .7f && st.motion) ovBar(pc, x0 + 3 * s, y0, cw - 6 * s, L.rowH, r.tone == HT_RED ? ovHex(HUD_RED) : ovHex(0xFFFFFF), .4f * (1 - r.flash / .7f));
            float pulse = 1; if (r.tone == HT_AMBER && st.motion) pulse = .65f + .35f * cosf((float)st.clock * 6.2831853f / 1.2f);
            char v[40]; hudScramble(tmp, sizeof tmp, r.v, r.flash >= 0 && st.motion ? ovClamp(r.flash / .25f) : 1, seed + 13 * i); snprintf(v, sizeof v, "%s", tmp);
            float room = cw - 2 * pad, vw = fminf(hudWidth(hf, 13 * s, v, 1 * s) + 12 * s, room * .62f);
            hudChip(pc, hf, x1 - pad + dx, y0 + 3 * s, L.rowH - 6 * s, v, r.tone, ca * ra * pulse, s, vw);
            hudTextFit(&pc, hf, 17.5f * s, x0 + pad + dx, base, r.k, r.tone == HT_DIM ? HT_DIM : HT_WHITE, ca * ra, 0, s, room - vw - 8 * s);
        }
        OvCanvas pz; hudCompose(pz, pc, 0, fx.sx, fx.sy, fx.alpha); hudEdge(pz, fx, s);
        for (int y = 0; y < pz.h && y < flat.h; y++) memcpy(&flat.px[(size_t)y * flat.w], &pz.px[(size_t)y * pz.w], (size_t)pz.w * 4);
    }
    float y = PH + (panel && l.nlog ? 10 * s : 0);
    for (int i = 0; i < l.nlog; i++) {
        const HudLine &ln = l.log[i];
        float in = st.motion ? ovClamp(ln.age / .3f) : 1, outA = 1 - ovClamp((ln.age - 5) / 1.f), a = in * outA * (i == 0 ? 1 : i == 1 ? .67f : .42f);
        float dx = -8 * s * (1 - in);
        int tone = i == 0 ? ln.tone : HT_WHITE;
        hudScramble(tmp, sizeof tmp, ln.txt, st.motion ? ovClamp(ln.age / .35f) : 1, seed + 101 * i);
        ovBar(flat, 2 * s + dx, y + 6 * s, 3 * s, 18 * s, hudCol(tone), .85f * a);
        hudTextFit(&flat, hf, 19 * s, 12 * s + dx, y + 21 * s, tmp, tone, a, 1 * s, s, W + 40 * s - 12 * s - 4 * s);
        y += 30 * s;
    }
    hudCompose(out, flat, 1, 1, 1, 1);
    return true;
}

// 7-1A: the controls panel lists every key the loader reads, in groups, and stays up whenever the game is (also while the HUD is hidden)
struct HudKeyRow { const char *what, *key; bool head; };
static const HudKeyRow kHudKeys[] = {
    { "ROUTINES", "", true }, { "Position routine", "F11", false }, { "7-1A routine \xC2\xB7 again stops", "Ctrl+Alt+R", false }, { "Class census", "Ctrl+Alt+C", false },
    { "TESTS", "", true }, { "Analysis marker", "F10", false }, { "Link test \xC2\xB7 stop", "F9", false }, { "Show position", "F8", false }, { "Reset tests", "F6", false }, { "Memory diff mark", "Ctrl+Alt+K", false },
    { "MARKER", "", true }, { "Pin", "Y", false }, { "Partner in front now", "Ctrl+Alt+P", false }, { "Test partner", "Ctrl+Alt+B", false }, { "Freeze partner", "Ctrl+Alt+N", false }, { "Units check", "Ctrl+Alt+D", false },
    { "Field of view", "Ctrl+Alt+PgUp/Dn", false }, { "FOV at left, right edge", "Ctrl+Alt+Z / X", false }, { "Flip left and right", "Ctrl+Alt+F", false }, { "Picture model", "Ctrl+Alt+V", false },
    { "CHAT AND HUD", "", true }, { "Chat", "T", false }, { "Hide other panels", "@hide", false } };
// S6: the Bronze key list. Only what a two-player test uses; the probe tools stay out of sight.
static const HudKeyRow kHudKeysBronze[] = {
    { "SESSION", "", true }, { "Pair with partner \xC2\xB7 cancel", "F9", false }, { "Analysis marker", "F10", false }, { "Reset counters", "F6", false },
    { "CHAT AND HUD", "", true }, { "Pin", "Y", false }, { "Chat", "T", false }, { "Hide other panels", "@hide", false } };
static bool hudDrawRight(OvCanvas &out, const HudRight &r, const OvFont &hf, const OvFont &mf, const HudStyle &st) {
    HudFx fx; if (!hudFx(r.a, st, fx)) { out.reset(0, 0); return false; }
    const HudKeyRow *kHudKeys = r.bronze ? kHudKeysBronze : ::kHudKeys;
    const int n = r.bronze ? (int)(sizeof kHudKeysBronze / sizeof kHudKeysBronze[0]) : (int)(sizeof ::kHudKeys / sizeof ::kHudKeys[0]); int heads = 0; for (int i = 0; i < n; i++) if (kHudKeys[i].head) heads++;
    float s = st.s, W = 340 * s, pad = 12 * s, rowH = 21 * s, headH = 19 * s;
    float H = 9 * s + 23 * s + 7 * s + (n - heads) * rowH + heads * headH + 6 * s;
    OvCanvas flat; flat.reset((int)ceilf(W), (int)ceilf(H));
    hudBacking(flat, W, H, st.backing * .75f); hudBrackets(flat, W, H, s);
    float ca = fx.content * .85f, y = 9 * s + 23 * s + 7 * s;
    { char tmp[24]; hudScramble(tmp, sizeof tmp, "CONTROLS", st.motion ? ovClamp((r.a.t - .28f) / .42f) : 1, (unsigned)(st.clock * 30)); hudTab(flat, hf, hudTabCx(hf, W, s, tmp), 9 * s, tmp, s, ca); }
    for (int i = 0; i < n; i++) {
        const HudKeyRow &k = kHudKeys[i];
        if (k.head) { hudText(&flat, hf, 14 * s, pad, y + 14 * s, k.what, HT_AMBER, ca, 2 * s, s); ovBar(flat, pad, y + headH - 2 * s, W - 2 * pad, 1 * s, ovHex(HUD_AMB), .3f * ca); y += headH; continue; }
        const char *key = !strcmp(k.key, "@hide") ? r.hideKey : k.key;
        float ky = y + 1 * s, kw = fmaxf(30 * s, hudWidth(mf, 14 * s, key, 0) + 10 * s), kx = W - pad - kw;
        ovBar(flat, kx, ky, kw, 1 * s, ovHex(HUD_INK), .4f * ca); ovBar(flat, kx, ky + 18 * s, kw, 1 * s, ovHex(HUD_INK), .4f * ca);
        ovBar(flat, kx, ky, 1 * s, 19 * s, ovHex(HUD_INK), .4f * ca); ovBar(flat, kx + kw - 1 * s, ky, 1 * s, 19 * s, ovHex(HUD_INK), .4f * ca);
        float tw = hudWidth(mf, 14 * s, key, 0); hudText(&flat, mf, 14 * s, kx + (kw - tw) / 2, ky + 14 * s, key, HT_WHITE, ca, 0, s);
        hudTextFit(&flat, hf, 17 * s, pad, ky + 14 * s, k.what, HT_WHITE, ca, 0, s, kx - pad - 8 * s);
        y += rowH;
    }
    hudCompose(out, flat, -1, fx.sx, fx.sy, fx.alpha); hudEdge(out, fx, s);
    return true;
}

// The splash (0.6.1): our mark, the name and the loader's version, once, when the game's window first shows
static bool hudDrawSplash(OvCanvas &out, const HudSplash &sp, const OvFont &hf, const OvFont &mf, const HudLogo &logo, const HudStyle &st) {
    HudFx fx; if (!hudFx(sp.a, st, fx)) { out.reset(0, 0); return false; }
    float s = st.s, W = 520 * s, H = 300 * s;
    OvCanvas flat; flat.reset((int)ceilf(W), (int)ceilf(H));
    hudBacking(flat, W, H, fminf(.75f, st.backing * 1.6f)); hudBrackets(flat, W, H, s);
    float ca = fx.content, p0 = st.motion ? ovClamp((sp.a.t - .28f) / .6f) : 1; unsigned seed = (unsigned)(st.clock * 30); char tmp[48];
    hudLogoDraw(flat, logo, W / 2, 24 * s + 70 * s, 140 * s, .85f * ca);
    hudScramble(tmp, sizeof tmp, "JOINT OPERATIONS", p0, seed);
    float tw = hudWidth(hf, 34 * s, tmp, 6 * s); hudText(&flat, hf, 34 * s, (W - tw) / 2, 210 * s, tmp, HT_WHITE, ca, 6 * s, s);
    char sub[64]; snprintf(sub, sizeof sub, "HOUND PROTOCOL \xC2\xB7 LOADER %s", sp.version); hudScramble(tmp, sizeof tmp, sub, p0, seed + 5);
    tw = hudWidth(mf, 15 * s, tmp, 2 * s); hudText(&flat, mf, 15 * s, (W - tw) / 2, 238 * s, tmp, HT_DIM, ca, 2 * s, s);
    hudTicks(flat, 40 * s, H - 30 * s, W - 80 * s, 11 * s, sp.progress, HT_AMBER, s, ca);
    hudCompose(out, flat, 0, fx.sx, fx.sy, fx.alpha); hudEdge(out, fx, s);
    return true;
}

// What a panel would look like, as one number: when it is the same as last time, the old picture is still right.
// Times only count while they change the picture (opening, decoding, flashes, fades, the wait pulse).
struct HudSig { uint32_t h = 2166136261u; void n(int v) { h = (h ^ (uint32_t)v) * 16777619u; } void s(const char *z) { while (*z) n(*z++); n(0); } };
static inline int hudQt(float t, float upto) { return t >= 0 && t < upto ? (int)(t * 60) : t < 0 ? -1 : 9999; }
static void hudSigAnim(HudSig &g, const HudAnim &a) { g.n(hudQt(a.t, 1.3f)); g.n(a.close < 0 ? -1 : hudQt(a.close, .4f)); }
// what every panel's picture depends on besides its own content: scale, backing and whether it moves
static void hudSigStyle(HudSig &g, const HudStyle &st) { g.n((int)(st.s * 1000)); g.n((int)(st.backing * 100)); g.n(st.motion); }
static uint32_t hudSigOf(const HudPrompt &p, const HudStyle &st) {
    HudSig g; hudSigAnim(g, p.a); g.s(p.tab); g.s(p.right); g.s(p.head); g.s(p.timer); g.s(p.sub); g.n(p.headTone); g.n(hudQt(p.headAge, .5f));
    g.n(p.nbars); for (int i = 0; i < p.nbars; i++) { g.s(p.barLab[i]); g.n((int)(p.bar[i] * 58)); g.n(p.barTone[i]); }
    hudSigStyle(g, st); if (st.motion && (p.a.t < 1.3f || p.headAge < .5f)) g.n((int)(st.clock * 60));
    return g.h;
}
static uint32_t hudSigOf(const HudLeft &l, const HudStyle &st) {
    HudSig g; hudSigAnim(g, l.a); g.s(l.tab); g.n(l.panel); g.n(l.nrows); bool pulse = false, busy = l.a.t < 1.3f;
    for (int i = 0; i < l.nrows; i++) { g.s(l.rows[i].k); g.s(l.rows[i].v); g.n(l.rows[i].tone); g.n(l.rows[i].kind); g.n(hudQt(l.rows[i].flash, .8f)); if (l.rows[i].tone == HT_AMBER) pulse = true; if (l.rows[i].flash >= 0) busy = true; }
    g.n(l.nlog); for (int i = 0; i < l.nlog; i++) { g.s(l.log[i].txt); g.n(l.log[i].tone); float a = l.log[i].age; g.n(a < .5f || (a > 4.9f && a < 6.1f) ? (int)(a * 60) : 0); if (a < .5f) busy = true; }
    hudSigStyle(g, st);
    if (st.motion && busy) g.n((int)(st.clock * 60)); else if (st.motion && pulse) g.n((int)(st.clock * 5));   // the pulse is smooth enough at 5 pictures a second
    return g.h;
}
static uint32_t hudSigOf(const HudHint &x, const HudStyle &st) { HudSig g; hudSigAnim(g, x.a); g.s(x.key); g.s(x.what); g.s(x.name); hudSigStyle(g, st); if (st.motion && x.a.t < 1.3f) g.n((int)(st.clock * 60)); return g.h; }
static uint32_t hudSigOf(const HudErrs &x, const HudStyle &st) { HudSig g; hudSigAnim(g, x.a); g.n(x.n); for (int i = 0; i < x.n && i < 2; i++) { g.s(x.e[i].code); g.s(x.e[i].what); g.s(x.e[i].detail); g.s(x.e[i].fix); g.s(x.e[i].at); g.n(x.e[i].tone); } hudSigStyle(g, st); if (st.motion && x.a.t < 1.3f) g.n((int)(st.clock * 60)); return g.h; }
static uint32_t hudSigOf(const HudRight &r, const HudStyle &st) {
    HudSig g; hudSigAnim(g, r.a); g.n(r.compact); g.s(r.hideKey); hudSigStyle(g, st);
    if (st.motion && r.a.t < 1.3f) g.n((int)(st.clock * 60));
    return g.h;
}
static uint32_t hudSigOf(const HudSplash &sp, const HudStyle &st) {
    HudSig g; hudSigAnim(g, sp.a); g.s(sp.version); g.n((int)(sp.progress * 80)); hudSigStyle(g, st);
    if (st.motion && sp.a.t < 1.3f) g.n((int)(st.clock * 60));
    return g.h;
}
static uint32_t hudSigOf(const HudBanner &b, const HudStyle &st) {
    HudSig g; hudSigAnim(g, b.a); g.s(b.status); g.n(b.statusTone); g.n(b.nrows); g.n((int)(b.bar * 58)); bool busy = b.a.t < 1.3f;
    for (int i = 0; i < b.nrows; i++) { g.s(b.rows[i].k); g.s(b.rows[i].v); g.n(b.rows[i].tone); g.n(hudQt(b.rowAge[i], .4f)); if (b.rowAge[i] < .4f) busy = true; }
    hudSigStyle(g, st); if (st.motion && busy) g.n((int)(st.clock * 60));
    return g.h;
}

// Where each panel goes on a game picture of w x h (s = h / 1080): top-left corners
// ---- partner chat (0.8.0, Probe 6-2C): bottom left, above the subtitle line ----
// Every player in a session has their own colour: the session's Steam IDs are sorted, and the n-th player takes the n-th
// tone of a list ordered for contrast (eight hues far apart, then the same hues lighter or deeper). Every PC sorts the
// same IDs, so a player has the same colour on every screen. Red and amber stay for warnings and "now".
static OvRGB hudHsl(float h, float s, float l) {
    auto f = [&](float n) { float k = fmodf(n + h / 30.f, 12.f), a = s * fminf(l, 1 - l); return l - a * fmaxf(-1.f, fminf(fminf(k - 3, 9 - k), 1.f)); };
    return { f(0), f(8), f(4) };
}
static OvRGB hudPlayerTone(int slot) {
    static const float hue[8] = { 140, 320, 195, 62, 268, 172, 225, 95 };   // green, pink, cyan, yellow, violet, teal, blue, lime
    slot &= 15; float l = slot < 8 ? .74f : (slot % 2 ? .84f : .64f);
    return hudHsl(hue[slot & 7], slot < 8 ? .60f : .50f, l);
}
static int hudPlayerSlot(const uint64_t *ids, int n, uint64_t id) { int k = 0; for (int i = 0; i < n; i++) if (ids[i] < id) k++; return k; }

struct HudChatMsg { char who[24] = ""; char txt[300] = ""; int slot = 0; bool mine = false, system = false; int status = 0; float age = 0; };   // status: 0 sent/arrived, 1 sending, 2 not delivered
struct HudChat {
    HudAnim a; bool open = false; const HudChatMsg *msg = nullptr; int n = 0; int scroll = 0;   // scroll: rows up from the newest
    char input[300] = ""; int caret = 0; bool caretOn = true; char typing[48] = ""; char status[40] = ""; int statusTone = HT_GREEN; char hint[40] = ""; int unread = 0;
};
struct HudChatRow { const HudChatMsg *m; char txt[300]; bool first, last; };
// Word wrap: a message becomes rows that fit width w (long words are broken at a character)
static int hudWrap(const OvFont &f, float size, const char *s, float w, char rows[][300], int maxRows) {
    int n = 0; const char *p = s;
    while (*p && n < maxRows) {
        while (*p == ' ') p++;
        if (!*p) break;
        size_t best = 0, i = 0, lastSpace = 0; char tmp[300];
        while (p[i]) {
            size_t j = i + 1; while (p[j] && ((unsigned char)p[j] & 0xC0) == 0x80) j++;   // next whole character
            memcpy(tmp, p, j); tmp[j] = 0;
            if (hudWidth(f, size, tmp, 0) > w) break;
            if (p[j] == ' ' || !p[j]) lastSpace = j;
            best = j; i = j;
        }
        size_t cut = !p[best] ? best : lastSpace ? lastSpace : best ? best : 1;
        memcpy(rows[n], p, cut); rows[n][cut] = 0; n++; p += cut;
    }
    return n;
}
static void hudChatName(OvCanvas &c, const OvFont &mf, float x, float y, const char *who, OvRGB col, float a, float s, float maxW) {
    char nm[24]; snprintf(nm, sizeof nm, "%s", who); for (char *q = nm; *q; q++) if (*q >= 'a' && *q <= 'z') *q -= 32;
    float sz = 15 * s * hudEm(mf);
    while (strlen(nm) > 1 && hudStr(nullptr, mf, sz, 0, 0, nm, col, 0, 1 * s) > maxW) nm[strlen(nm) - 1] = 0;
    hudStr(&c, mf, sz, x + s, y + s, nm, ovHex(0), .7f * a, 1 * s);
    hudStr(&c, mf, sz, x, y, nm, col, a, 1 * s);
}
static bool hudDrawChat(OvCanvas &out, const HudChat &ch, const OvFont &hf, const OvFont &mf, const HudStyle &st) {
    float s = st.s, W = 460 * s, pad = 12 * s, lineH = 28 * s, nameW = 92 * s;
    float tx0 = (ch.open ? pad : 2 * s) + 10 * s + nameW, textW = W - tx0 - pad;
    // rows from the messages (newest last); closed, only messages younger than 11 s
    static HudChatRow rows[64]; int nr = 0; char wrapped[4][300];
    for (int i = 0; i < ch.n; i++) {
        const HudChatMsg &m = ch.msg[i];
        if (!ch.open && m.age > 11) continue;
        int k = hudWrap(hf, 19 * s, m.txt, textW, wrapped, 4);
        for (int r = 0; r < k; r++) {
            if (nr == 64) { memmove(rows, rows + 1, sizeof rows[0] * 63); nr = 63; }
            rows[nr].m = &m; snprintf(rows[nr].txt, sizeof rows[nr].txt, "%s", wrapped[r]); rows[nr].first = r == 0; rows[nr].last = r == k - 1; nr++;
        }
    }
    int view = ch.open ? 8 : 5, scroll = ch.open ? ch.scroll : 0;
    if (scroll > nr - view) scroll = nr - view;
    if (scroll < 0) scroll = 0;
    int end = nr - scroll, begin = end - view; if (begin < 0) begin = 0;
    int shown = end - begin;
    bool tag = !ch.open && !shown && ch.unread > 0;
    if (!ch.open && !shown && !tag) { out.reset(0, 0); return false; }
    float H;
    if (ch.open) H = 9 * s + 23 * s + 8 * s + view * lineH + 6 * s + 22 * s + 34 * s + 12 * s;
    else if (tag) H = 30 * s;
    else H = shown * lineH;
    OvCanvas flat; flat.reset((int)ceilf(W), (int)ceilf(H));
    float y = 0;
    if (tag) {   // closed, nothing to show, but messages came in: how many, and how to read them
        char t[32]; snprintf(t, sizeof t, "CHAT \xC2\xB7 %d NEW \xC2\xB7 T", ch.unread);
        hudTab(flat, hf, 2 * s, 3 * s, t, s, 1);
        hudCompose(out, flat, 1, 1, 1, 1); return true;
    }
    if (ch.open) {
        hudBacking(flat, W, H, st.backing); hudBrackets(flat, W, H, s);
        hudTab(flat, hf, pad, 9 * s, "CHAT", s, 1);
        float tabW = hudWidth(hf, 17 * s, "CHAT", 2 * s) + 14 * s, room = W - 2 * pad - tabW - 12 * s, rw = fminf(hudWidth(mf, 14 * s, ch.status, 0), room);
        hudTextFit(&flat, mf, 14 * s, W - pad - rw, 9 * s + 17 * s, ch.status, ch.statusTone, .9f, 0, s, room);
        y = 9 * s + 23 * s + 8 * s + (view - shown) * lineH;   // the newest row sits just above the input line
    }
    for (int i = begin; i < end; i++) {
        const HudChatRow &r = rows[i]; const HudChatMsg &m = *r.m;
        float a = ch.open ? 1 : 1 - ovClamp((m.age - 10) / 1.f);
        float x = (ch.open ? pad : 2 * s);
        if (m.system) {
            hudTextFit(&flat, hf, 17 * s, x + 10 * s, y + 20 * s, r.txt, HT_DIM, a, .5f * s, s, W - x - 10 * s - pad);
            y += lineH; continue;
        }
        OvRGB col = hudPlayerTone(m.slot);
        ovBar(flat, x, y + 5 * s, 3 * s, 18 * s, col, .9f * a);
        if (r.first) hudChatName(flat, mf, x + 10 * s, y + 20 * s, m.who, col, a, s, nameW - 8 * s);
        float tw = hudText(&flat, hf, 19 * s, tx0, y + 20 * s, r.txt, HT_WHITE, a * (m.mine ? .8f : 1), 0, s);
        if (r.last && m.mine && m.status) {
            const char *st2 = m.status == 1 ? "\xE2\x80\xA6" : "NOT DELIVERED"; int tone = m.status == 1 ? HT_DIM : HT_RED;
            float sw = hudWidth(mf, 12 * s, st2, 0);
            if (tx0 + tw + 8 * s + sw <= W - pad) hudText(&flat, mf, 12 * s, tx0 + tw + 8 * s, y + 20 * s, st2, tone, a, 0, s);
            else hudText(&flat, mf, 12 * s, W - pad - sw, y + 8 * s, st2, tone, a, 0, s);
        }
        y += lineH;
    }
    if (ch.open) {
        if (scroll > 0) { char t[24]; snprintf(t, sizeof t, "\xE2\x86\x93 %d NEWER", scroll); float w2 = hudWidth(mf, 12 * s, t, 0); hudText(&flat, mf, 12 * s, W - pad - w2, y - 2 * s, t, HT_DIM, 1, 0, s); }
        // who is typing, or a hint (wait, not linked)
        y += 6 * s;
        if (ch.hint[0]) hudTextFit(&flat, mf, 13 * s, pad + 2 * s, y + 14 * s, ch.hint, HT_AMBER, 1, 0, s, W - 2 * pad);
        else if (ch.typing[0]) hudTextFit(&flat, mf, 13 * s, pad + 2 * s, y + 14 * s, ch.typing, HT_DIM, 1, 0, s, W - 2 * pad);
        y += 22 * s;
        // the input line: a dark field, the text around the caret, a blinking caret, how to send
        ovBar(flat, pad, y, W - 2 * pad, 34 * s, ovHex(0x000000), .35f);
        ovBar(flat, pad, y + 34 * s - 2 * s, W - 2 * pad, 2 * s, ovHex(HUD_INK), .6f);
        const char *hint = "ENTER SEND \xC2\xB7 ESC CLOSE"; float hw = hudWidth(mf, 13 * s, hint, 0);
        float px0 = pad + 10 * s; px0 += hudText(&flat, mf, 16 * s, px0, y + 23 * s, ">", HT_AMBER, 1, 0, s) + 8 * s;
        float room = W - pad - 8 * s - (ch.input[0] ? 0 : hw + 12 * s) - px0 - 6 * s;
        // show the part of the text that keeps the caret in view
        const char *in = ch.input; int caret = ch.caret; char before[300]; size_t start = 0;
        for (;;) {
            size_t len = (size_t)caret - start; memcpy(before, in + start, len); before[len] = 0;
            if (hudWidth(hf, 19 * s, before, 0) <= room || start >= (size_t)caret) break;
            do start++; while (start < (size_t)caret && ((unsigned char)in[start] & 0xC0) == 0x80);
        }
        char vis[300]; size_t k = 0;
        for (size_t i = start; in[i] && k < sizeof vis - 1; ) {
            size_t j = i + 1; while (in[j] && ((unsigned char)in[j] & 0xC0) == 0x80) j++;
            char t2[300]; memcpy(t2, vis, k); memcpy(t2 + k, in + i, j - i); t2[k + j - i] = 0;
            if (hudWidth(hf, 19 * s, t2, 0) > room) break;
            memcpy(vis + k, in + i, j - i); k += j - i; vis[k] = 0; i = j;
        }
        vis[k] = 0;
        hudText(&flat, hf, 19 * s, px0, y + 23 * s, vis, HT_WHITE, 1, 0, s);
        size_t cl = (size_t)caret - start; memcpy(before, in + start, cl); before[cl] = 0;
        float cx = px0 + hudWidth(hf, 19 * s, before, 0);
        if (ch.caretOn) ovBar(flat, cx + 2 * s, y + 7 * s, 2 * s, 20 * s, hudCol(HT_AMBER), .9f);
        if (!ch.input[0]) hudText(&flat, mf, 13 * s, W - pad - 8 * s - hw, y + 22 * s, hint, HT_DIM, 1, 0, s);
    }
    hudCompose(out, flat, 1, 1, 1, 1);
    return true;
}
static uint32_t hudSigOf(const HudChat &ch, const HudStyle &st) {
    HudSig g; g.n(ch.open); g.n(ch.n); g.n(ch.scroll); g.s(ch.input); g.n(ch.caret); g.n(ch.caretOn); g.s(ch.typing); g.s(ch.status); g.n(ch.statusTone); g.s(ch.hint); g.n(ch.unread);
    for (int i = 0; i < ch.n; i++) { const HudChatMsg &m = ch.msg[i]; g.s(m.who); g.s(m.txt); g.n(m.slot); g.n(m.status); g.n(m.system); if (!ch.open) g.n(m.age > 11 ? -1 : m.age < 10 ? 0 : (int)((m.age - 10) * 20)); }
    g.n((int)(st.s * 1000)); g.n((int)(st.backing * 100));
    return g.h;
}

struct HudPlace { float bx, by, px, py, lx, ly, rx, ry; };
static HudPlace hudPlace(float w, float h, const OvCanvas &banner, const OvCanvas &prompt, const OvCanvas &right) {
    float s = h / 1080.f; HudPlace p;
    p.bx = w / 2 - banner.w / 2.f; p.by = 20 * s;
    p.px = w / 2 - prompt.w / 2.f; p.py = 56 * s;
    p.lx = 48 * s; p.ly = 240 * s;
    p.rx = w - 48 * s - right.w; p.ry = 240 * s;
    return p;
}
