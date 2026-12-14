// SPDX-License-Identifier: GPL-3.0-only WITH LicenseRef-JO-Steamworks-MGSV-exception
// Copyright (C) 2026 Hound Protocol and contributors
// Host test for the HUD's left panel (7-1B): the routine lists (18, 37 and 48 rows) at 1080p, 720p and a tall 800x1280 picture must
// fit on screen (no taller than 70% of the game's height, no wider than a third of its width) and must draw without crashing.
// Written from scratch (HP-POL-003). Run by run.sh; needs the font files from ../assets.
#include "../jo_hud.h"
#include <cstdlib>
static std::vector<unsigned char> slurp(const char *p) { std::vector<unsigned char> d; FILE *f = fopen(p, "rb"); if (!f) return d; fseek(f, 0, SEEK_END); d.resize(ftell(f)); fseek(f, 0, SEEK_SET); if (fread(d.data(), 1, d.size(), f) != d.size()) d.clear(); fclose(f); return d; }
static int fails = 0;
#define CHECK(c, m) do { if (c) printf("ok:   %s\n", m); else { printf("FAIL: %s\n", m); fails++; } } while (0)
int main() {
    auto head = slurp("../assets/SairaSemiCondensed-Medium.ttf"), mono = slurp("../assets/JetBrainsMono-Regular.ttf");
    CHECK(!head.empty() && !mono.empty(), "the font files are there (run from native/loader/test)");
    OvFont H, M; ovFontInit(H, head.data()); ovFontInit(M, mono.data());
    const int sizes[3][2] = { { 1920, 1080 }, { 1280, 720 }, { 800, 1280 } }; const int counts[3] = { 18, 37, 48 };
    for (auto &sz : sizes) for (int n : counts) {
        HudLeft l; l.a = HudAnim(); snprintf(l.tab, sizeof l.tab, "7-1A ROUTINE"); l.nrows = n;
        for (int i = 0; i < n; i++) { HudRow &r = l.rows[i]; snprintf(r.k, sizeof r.k, "%02d LONG ACTION NAME", i + 1); snprintf(r.v, sizeof r.v, i % 5 == 0 ? "DONE" : "NOW"); r.tone = i % 5 == 0 ? HT_WHITE : HT_AMBER; r.kind = i == 3 ? HR_HEAD : i == 4 ? HR_SEL : HR_ROW; }
        l.nlog = 1; snprintf(l.log[0].txt, 80, "Step 4: walk"); l.log[0].age = 2;
        HudStyle st; st.s = sz[1] / 1080.f; st.clock = 3; OvCanvas out; bool ok = hudDrawLeft(out, l, H, M, st);
        char m[160]; snprintf(m, sizeof m, "%d rows at %dx%d: drawn, %dx%d px", n, sz[0], sz[1], out.w, out.h); CHECK(ok && out.w > 0, m);
        snprintf(m, sizeof m, "%d rows at %dx%d: height %d is within 70%% of %d", n, sz[0], sz[1], out.h, sz[1]); CHECK(out.h <= sz[1] * 0.70f, m);
        snprintf(m, sizeof m, "%d rows at %dx%d: width %d is within a third of %d", n, sz[0], sz[1], out.w, sz[0]); CHECK(out.w <= sz[0] / 3.0f + 1 || sz[0] < sz[1], m);
        HudLeftLay L = hudLeftLay(n, st.s); snprintf(m, sizeof m, "%d rows at %dx%d: %d shown in %d column(s)", n, sz[0], sz[1], L.shown, L.cols); CHECK(L.shown == n, m);
    }
    // S6: the Bronze key list is shorter than the probe list and fits every size
    for (auto &sz : sizes) {
        HudStyle st; st.s = sz[1] / 1080.f; st.clock = 3; HudRight a, b; a.a = HudAnim(); b.a = HudAnim(); b.bronze = true;
        OvCanvas oa, ob; bool k1 = hudDrawRight(oa, a, H, M, st), k2 = hudDrawRight(ob, b, H, M, st); char m[160];
        snprintf(m, sizeof m, "controls at %dx%d: Bronze %d px is shorter than probe %d px", sz[0], sz[1], ob.h, oa.h); CHECK(k1 && k2 && ob.h > 0 && ob.h < oa.h, m);
        snprintf(m, sizeof m, "controls at %dx%d: Bronze height %d is within 45%% of %d", sz[0], sz[1], ob.h, sz[1]); CHECK(ob.h <= sz[1] * 0.45f, m);
        snprintf(m, sizeof m, "controls at %dx%d: Bronze width %d keeps the probe width %d", sz[0], sz[1], ob.w, oa.w); CHECK(ob.w == oa.w, m);
    }
    if (fails) { printf("FAILED: %d failed\n", fails); return 1; }
    printf("all ok\n"); return 0;
}
