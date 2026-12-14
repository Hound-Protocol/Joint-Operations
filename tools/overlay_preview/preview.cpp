// SPDX-License-Identifier: GPL-3.0-only WITH LicenseRef-JO-Steamworks-MGSV-exception
// Copyright (C) 2026 Hound Protocol and contributors
// Draws the loader's link window (native/loader/ov_render.h) into raw RGBA files on any computer, so its look can be
// checked without Windows. Used by tools/overlay_preview/preview.sh. Written from scratch (HP-POL-003).
#include "../../native/loader/ov_render.h"
#include <cstdio>
#include <cstdlib>
#include <string>
static std::vector<unsigned char> slurp(const char *p) { std::vector<unsigned char> d; FILE *f = fopen(p, "rb"); if (!f) return d; fseek(f, 0, SEEK_END); d.resize(ftell(f)); fseek(f, 0, SEEK_SET); if (fread(d.data(), 1, d.size(), f) != d.size()) d.clear(); fclose(f); return d; }
int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: preview <out dir> <scale>\n"); return 2; }
    auto head = slurp("native/loader/assets/SairaSemiCondensed-Medium.ttf"), mono = slurp("native/loader/assets/JetBrainsMono-Regular.ttf");
    OvFont H, M; ovFontInit(H, head.data()); ovFontInit(M, mono.data());
    float s = (float)atof(argv[2]);
    struct { const char *name; int st; const char *detail; float prog; double t; } shots[] = {
        { "preparing", OV_PREPARING, "starting Steam relays \xC2\xB7 partner 7656...5116", 0.05f, 0.3 },
        { "searching", OV_SEARCHING, "partner 7656...5116 \xC2\xB7 attempt 1 \xC2\xB7 12 s", 0.2f, 0.7 },
        { "retry", OV_RETRY, "attempt 2 \xC2\xB7 timed out: no route between the two PCs", 0.45f, 1.2 },
        { "connected", OV_CONNECTED, "86 ms round trip \xC2\xB7 relayed (fra)", 0.6f, 0 },
        { "done-ok", OV_DONE_OK, "86 ms average \xC2\xB7 relayed (fra) \xC2\xB7 3 of 3", -1, 0 },
        { "failed", OV_FAILED, "the partner did not answer (code 4001)", -1, 0 },
        { "nopartner", OV_FAILED, "set it in the Workbench, then F9 again", -1, 0 },
        { "lost", OV_RETRY, "retrying \xC2\xB7 link lost", 0.02f, 1.2 },
        { "running", OV_SEARCHING, "already linking: wait for the result", 0.3f, 0.7 },
        { "step", OV_CONNECTED, "6 s \xC2\xB7 4/18 \xC2\xB7 straight, no sprint", 0.22f, 0 },
        { "again", OV_FAILED, "didn't catch that \xC2\xB7 4/18 WALK FORWARD", -1, 0 },
        { "live", OV_CONNECTED, "x 1234.5 \xC2\xB7 y 12.0 \xC2\xB7 z -560.2 \xC2\xB7 F8 next", -1, 0 },
        { "partner", OV_CONNECTED, "walk to each other: same spot under 1.5", 0.4f, 0 },
        { "still", OV_SEARCHING, "F11 \xC2\xB7 noting what changes in memory", 0.15f, 0.7 },
        { "move", OV_CONNECTED, "F11 \xC2\xB7 noting what changes in memory", 0.5f, 0 },
    };
    for (auto &x : shots) {
        OvView v; v.state = x.st; if (!strcmp(x.name, "nopartner")) snprintf(v.head, sizeof v.head, "NO PARTNER SET");
        if (!strcmp(x.name, "lost")) snprintf(v.head, sizeof v.head, "LINK LOST \xC2\xB7 SEARCHING");
        if (!strcmp(x.name, "running")) snprintf(v.head, sizeof v.head, "TEST RUNNING");
        if (!strcmp(x.name, "step")) snprintf(v.head, sizeof v.head, "BACK TO THE START");
        if (!strcmp(x.name, "again")) snprintf(v.head, sizeof v.head, "REPEAT THE STEP");
        if (!strcmp(x.name, "live")) snprintf(v.head, sizeof v.head, "POSITION 1 \xC2\xB7 LIVE");
        if (!strcmp(x.name, "partner")) snprintf(v.head, sizeof v.head, "PARTNER 12.3 AWAY");
        if (!strcmp(x.name, "still")) snprintf(v.head, sizeof v.head, "STAND STILL \xC2\xB7 14 S");
        if (!strcmp(x.name, "move")) snprintf(v.head, sizeof v.head, "MOVE AROUND \xC2\xB7 9 S"); snprintf(v.detail, sizeof v.detail, "%s", x.detail); v.progress = x.prog; v.t = x.t;
        OvCanvas c; ovDraw(c, v, H, M, s);
        std::string p = std::string(argv[1]) + "/" + x.name + ".rgba";
        FILE *f = fopen(p.c_str(), "wb"); fprintf(f, "%d %d\n", c.w, c.h);
        for (uint32_t q : c.px) { unsigned char b[4] = { (unsigned char)(q >> 16), (unsigned char)(q >> 8), (unsigned char)q, (unsigned char)(q >> 24) }; fwrite(b, 1, 4, f); }
        fclose(f);
    }
    return 0;
}
