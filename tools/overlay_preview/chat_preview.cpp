// SPDX-License-Identifier: GPL-3.0-only WITH LicenseRef-JO-Steamworks-MGSV-exception
// Copyright (C) 2026 Hound Protocol and contributors
// Draws the loader's partner chat (hudDrawChat in native/loader/jo_hud.h) in a few typical moments into raw RGBA files,
// with where it sits on a game picture of the given size, so its look can be checked without Windows. Used by chat.sh.
// Written from scratch (HP-POL-003).
#include "../../native/loader/jo_hud.h"
#include <cstdlib>
#include <string>
static std::vector<unsigned char> slurp(const char *p) { std::vector<unsigned char> d; FILE *f = fopen(p, "rb"); if (!f) return d; fseek(f, 0, SEEK_END); d.resize(ftell(f)); fseek(f, 0, SEEK_SET); if (fread(d.data(), 1, d.size(), f) != d.size()) d.clear(); fclose(f); return d; }
static void save(const std::string &p, const OvCanvas &c) {
    FILE *f = fopen(p.c_str(), "wb"); fprintf(f, "%d %d\n", c.w, c.h);
    for (uint32_t q : c.px) { unsigned char b[4] = { (unsigned char)(q >> 16), (unsigned char)(q >> 8), (unsigned char)q, (unsigned char)(q >> 24) }; fwrite(b, 1, 4, f); }
    fclose(f);
}
static HudChatMsg msg(const char *who, const char *txt, int slot, bool mine, float age, int status = 0, bool sys = false) {
    HudChatMsg m; snprintf(m.who, sizeof m.who, "%s", who); snprintf(m.txt, sizeof m.txt, "%s", txt); m.slot = slot; m.mine = mine; m.age = age; m.status = status; m.system = sys; return m;
}
int main(int argc, char **argv) {
    if (argc < 4) { fprintf(stderr, "usage: chat_preview <out dir> <width> <height>\n"); return 2; }
    auto head = slurp("native/loader/assets/SairaSemiCondensed-Medium.ttf"), mono = slurp("native/loader/assets/JetBrainsMono-Regular.ttf");
    OvFont H, M; ovFontInit(H, head.data()); ovFontInit(M, mono.data());
    float W = (float)atof(argv[2]), Hh = (float)atof(argv[3]); (void)W;
    HudStyle st; st.s = Hh / 1080.f; st.clock = 3.0;
    const uint64_t YOU = 76561198000001111ull, SHAK = 76561198000005116ull; uint64_t ids[2] = { YOU, SHAK };
    int sy = hudPlayerSlot(ids, 2, YOU), ss = hudPlayerSlot(ids, 2, SHAK);
    HudChatMsg talk[] = {
        msg("", "SHAK joined", 0, false, 60, 0, true),
        msg("SHAK", "Ready when you are", ss, false, 40), msg("YOU", "Go to the tower by the gate, the one with the searchlight on top", sy, true, 30),
        msg("SHAK", "Where are you?", ss, false, 8), msg("YOU", "Same spot", sy, true, 4, 2), msg("SHAK", "Partner 1.2 away, nice", ss, false, 1) };
    struct Scene { const char *name; bool open; const char *input; int caret; const char *typing, *hint; int unread; };
    Scene sc[] = {
        { "chat-feed", false, "", 0, "", "", 0 },
        { "chat-typing", true, "Meet at the tow", 15, "SHAK is typing\xE2\x80\xA6", "", 0 },
        { "chat-wait", true, "Coming", 6, "", "ONE MESSAGE EVERY 2 S", 0 },
        { "chat-unread", false, "", 0, "", "", 2 },
    };
    for (auto &c : sc) {
        HudChatMsg old[6]; for (int i = 0; i < 6; i++) { old[i] = talk[i]; old[i].age = 30; }
        HudChat ch; ch.open = c.open; ch.msg = strcmp(c.name, "chat-unread") ? talk : old; ch.n = 6; ch.unread = c.unread;
        snprintf(ch.input, sizeof ch.input, "%s", c.input); ch.caret = c.caret; snprintf(ch.typing, sizeof ch.typing, "%s", c.typing); snprintf(ch.hint, sizeof ch.hint, "%s", c.hint);
        snprintf(ch.status, sizeof ch.status, "SHAK \xC2\xB7 86 MS"); ch.statusTone = HT_GREEN;
        OvCanvas cc; hudDrawChat(cc, ch, H, M, st);
        std::string d = std::string(argv[1]) + "/" + c.name; save(d + ".chat.rgba", cc);
        FILE *f = fopen((d + ".place").c_str(), "w"); fprintf(f, "%.0f %.0f\n", 48 * st.s, Hh - 120 * st.s - cc.h); fclose(f);
    }
    return 0;
}
