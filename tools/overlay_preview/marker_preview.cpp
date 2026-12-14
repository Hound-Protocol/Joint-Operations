// SPDX-License-Identifier: GPL-3.0-only WITH LicenseRef-JO-Steamworks-MGSV-exception
// Copyright (C) 2026 Hound Protocol and contributors
// Draws what the player sees in the world, with the loader's own code (jo_marker.h): the partner marker, the pins, the
// compass strip and the faint build line. A fake player object stands in for the game's memory (read from this process
// through the host-test shim). Used by tools/hud-workbench/render.sh. Written from scratch (HP-POL-003).
#include <windows.h>
#include <mmsystem.h>
#include <cstdio>
#include <cstdarg>
#include <cstdint>
#include <cstring>
#include <cmath>
#include <string>
#include <vector>
static void logf(const char *, ...) {}
static bool p6Readable(DWORD) { return true; }
#include "../../native/loader/ov_render.h"
#include "../../native/loader/jo_hud.h"
#include "../../native/loader/jo_proj.h"
// stand-ins for jo_player.h (it needs the game): the marker only reads the camera and the body position
struct PlState { uintptr_t obj = 0; uint32_t bodyOff = 0; ULONGLONG lostAt = 0; };
static PlState g_pl;
static bool plRead(uintptr_t a, void *out, size_t len) { memcpy(out, (void *)a, len); return true; }
static bool plPosRead(float out[3]) { return plRead(g_pl.obj + g_pl.bodyOff, out, 12); }
// stand-ins for the key and link names jo_marker.h mentions in code this preview never runs (mkKeys)
#ifndef VK_PRIOR
#define VK_PRIOR 0x21
#define VK_NEXT 0x22
#endif
enum { CH_N = 4, JL_CONNECTED = 3 }; static bool g_chFull[CH_N]; static int g_trFull;
struct { int state = 0; } g_link;
#include "../../native/loader/jo_marker.h"
#include <cstdlib>
static std::vector<unsigned char> slurp(const char *p) { std::vector<unsigned char> d; FILE *f = fopen(p, "rb"); if (!f) return d; fseek(f, 0, SEEK_END); d.resize(ftell(f)); fseek(f, 0, SEEK_SET); if (fread(d.data(), 1, d.size(), f) != d.size()) d.clear(); fclose(f); return d; }
static void saveFrame(const std::string &p, const OvCanvas &c) {
    FILE *f = fopen(p.c_str(), "wb"); fprintf(f, "%d %d\n", c.w, c.h);
    for (uint32_t q : c.px) { unsigned char b[4] = { (unsigned char)(q >> 16), (unsigned char)(q >> 8), (unsigned char)q, (unsigned char)(q >> 24) }; fwrite(b, 1, 4, f); }
    fclose(f);
}
// premultiplied "over"
static void paste(OvCanvas &dst, const OvCanvas &src, int ox, int oy) {
    for (int y = 0; y < src.h; y++) for (int x = 0; x < src.w; x++) {
        int dx = ox + x, dy = oy + y; if (dx < 0 || dy < 0 || dx >= dst.w || dy >= dst.h) continue;
        uint32_t s = src.px[(size_t)y * src.w + x], d = dst.px[(size_t)dy * dst.w + dx], a = s >> 24, ia = 255 - a, o = 0;
        for (int sh = 0; sh <= 24; sh += 8) { uint32_t v = ((s >> sh) & 255) + (((d >> sh) & 255) * ia + 127) / 255; if (v > 255) v = 255; o |= v << sh; }
        dst.px[(size_t)dy * dst.w + dx] = o;
    }
}
alignas(16) static float g_fake[0x200];
int main(int argc, char **argv) {
    if (argc < 4) { fprintf(stderr, "usage: marker_preview <out dir> <width> <height>\n"); return 2; }
    auto head = slurp("native/loader/assets/SairaSemiCondensed-Medium.ttf"), mono = slurp("native/loader/assets/JetBrainsMono-Regular.ttf");
    OvFont H, M; ovFontInit(H, head.data()); ovFontInit(M, mono.data());
    int W = atoi(argv[2]), Hh = atoi(argv[3]); float s = Hh / 1080.f;
    g_fake[0x50 / 4] = 1; g_fake[0x50 / 4 + 1] = 0; g_fake[0x50 / 4 + 2] = 0;          // looking along +x
    g_fake[0x60 / 4] = 0; g_fake[0x60 / 4 + 1] = 1.7f; g_fake[0x60 / 4 + 2] = 0;       // camera position
    g_fake[0x110 / 4] = 21.f;                                                         // focal length in mm
    g_fake[0x80 / 4] = 0; g_fake[0x80 / 4 + 1] = 0; g_fake[0x80 / 4 + 2] = 0;      // the body
    g_pl.obj = (uintptr_t)g_fake; g_pl.bodyOff = 0x80; g_pl.lostAt = 0; g_mk.on = true;
    struct Sc { const char *name; float tgt[3]; const char *label; int kind; bool aim; };
    const Sc sc[] = {
        { "world-partner", { 45, 0, 9 }, "SHAKNOVA", 0, false },
        { "world-partner-near", { 14, 0, -4 }, "SHAKNOVA", 0, false },
        { "world-partner-edge", { 20, 0, 70 }, "SHAKNOVA", 0, false },
        { "world-pin-yours", { 30, 0, 0 }, "YOUR PIN", 1, true },
        { "world-pin-partner", { 38, 0, -6 }, "SHAKNOVA PIN", 2, true },
    };
    for (const Sc &q : sc) {
        OvCanvas frame; frame.reset(W, Hh); for (auto &p : frame.px) p = 0;
        OvCanvas cm; int mx = 0, my = 0;
        if (mkDraw(cm, &mx, &my, q.tgt, q.label, q.kind, (float)W, (float)Hh, s, H, M)) paste(frame, cm, mx, my);
        float partner[3] = { q.tgt[0], q.tgt[1], q.tgt[2] }; OvCanvas cc;
        if (mkCompass(cc, partner, W * .5f, s, .55f, M)) paste(frame, cc, (int)(W * .25f), (int)(6 * s));
        OvCanvas cw; mkWatermark(cw, "JO bronze-1 \xC2\xB7 loader 0.20.0 \xC2\xB7 build 1.0.15.4 \xC2\xB7 TRUEMAN \xC2\xB7 2026-12-11 22:00:00Z \xC2\xB7 link 86ms", s, M);
        paste(frame, cw, (int)(W / 2 - cw.w / 2.f), (int)(Hh - cw.h - 2 * s));
        saveFrame(std::string(argv[1]) + "/" + q.name + ".frame.rgba", frame);
    }
    return 0;
}
