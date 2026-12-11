// Draws the loader's probe HUD (native/loader/jo_hud.h) in a few typical moments into raw RGBA files, with where each
// panel sits on a game picture of the given size, so its look can be checked without Windows. Used by hud.sh.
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
static void row(HudRow &r, const char *k, const char *v, int tone, float flash = -1) { snprintf(r.k, sizeof r.k, "%s", k); snprintf(r.v, sizeof r.v, "%s", v); r.tone = tone; r.flash = flash; }
int main(int argc, char **argv) {
    if (argc < 4) { fprintf(stderr, "usage: hud_preview <out dir> <width> <height>\n"); return 2; }
    auto head = slurp("native/loader/assets/SairaSemiCondensed-Medium.ttf"), mono = slurp("native/loader/assets/JetBrainsMono-Regular.ttf"), lg = slurp("native/loader/assets/jo-mark.bin");
    OvFont H, M; ovFontInit(H, head.data()); ovFontInit(M, mono.data());
    HudLogo logo; if (lg.size() > 8) { memcpy(&logo.w, lg.data(), 4); memcpy(&logo.h, lg.data() + 4, 4); logo.ga = lg.data() + 8; }
    float W = (float)atof(argv[2]), Hh = (float)atof(argv[3]);
    HudStyle st; st.s = Hh / 1080.f; st.clock = 3.0;
    const char *scenes[] = { "splash", "banner", "banner-fail", "banner-opening", "routine", "routine11", "watch", "verdicts", "link", "notice", "hidden", "long", "bronze-banner", "bronze-session", "bronze-trouble", "bronze-refused", "bronze-alone", "bronze-desync", "bronze-idle", "bronze-idle-nopartner" };
    for (const char *sc : scenes) {
        std::string n = sc;
        HudBanner b; HudPrompt p; HudLeft l; HudRight r; HudSplash spl; HudErrs es; HudHint hint; snprintf(spl.version, sizeof spl.version, "0.6.1");
        b.a.close = p.a.close = l.a.close = r.a.close = spl.a.close = 0.5f;          // closed unless the scene opens it
        if (n == "splash") { spl.a = HudAnim(); spl.a.t = 2; spl.progress = .7f; }
        if (n.rfind("banner", 0) == 0 || n == "hidden") r.a = HudAnim();   // the controls stay up (0.6.1)
        if (n == "hidden") r.compact = true;
        if (n.rfind("banner", 0) == 0) {
            b.a = HudAnim(); b.a.t = n == "banner-opening" ? .9f : 9;
            const char *k[] = { "LOADER", "GAME BUILD", "STEAM", "PROBE PLAN", "DISPLAY" }, *v[] = { "0.6.0", "1.0.15.4", "READY", "6-2A", "BORDERLESS" };
            b.nrows = n == "banner-opening" ? 3 : 5;
            for (int i = 0; i < b.nrows; i++) { row(b.rows[i], k[i], v[i], HT_WHITE); b.rowAge[i] = 5; }
            if (n == "banner-fail") { row(b.rows[1], "GAME BUILD", "WRONG BUILD", HT_RED); snprintf(b.status, sizeof b.status, "STOPPED"); b.statusTone = HT_RED; b.nrows = 2; b.bar = .4f; }
            else if (n == "banner-opening") { snprintf(b.status, sizeof b.status, "INITIALIZING"); b.statusTone = HT_AMBER; b.bar = .6f; b.rowAge[2] = .12f; }
            else { snprintf(b.status, sizeof b.status, "READY \xC2\xB7 F11 TO START"); b.statusTone = HT_GREEN; b.bar = 1; }
        }
        if (n == "routine" || n == "routine11" || n == "watch" || n == "verdicts" || n == "link" || n == "notice" || n == "long") { p.a = HudAnim(); r.a = HudAnim(); }
        if (n == "routine") {
            snprintf(p.tab, sizeof p.tab, "PROBE 6-2A"); snprintf(p.right, sizeof p.right, "STEP 4/18"); snprintf(p.head, sizeof p.head, "WALK FORWARD"); p.headTone = HT_GREEN;
            snprintf(p.timer, sizeof p.timer, "00:06"); snprintf(p.sub, sizeof p.sub, "straight, no sprint"); p.nbars = 2;
            snprintf(p.barLab[0], 8, "STEP"); p.bar[0] = .25f; p.barTone[0] = HT_WHITE; snprintf(p.barLab[1], 8, "ALL"); p.bar[1] = .19f; p.barTone[1] = HT_AMBER;
            l.a = HudAnim(); snprintf(l.tab, sizeof l.tab, "ROUTINE");
            static const char *nm[27] = { "SCAN STILL", "SCAN JOG", "STILL 1", "JOG", "STILL 2", "WALK SLOW", "STILL 3", "SPRINT", "STILL 4", "WALK BACK", "STILL 5", "TURN AROUND", "CAMERA ONLY", "CROUCH", "LIE DOWN", "STAND UP", "iDROID OPEN", "iDROID CLOSE", "iDROID TABS", "iDROID CLOSE 2", "AIM", "WEAPON SWAP", "BINOCULARS", "WALL HIDE", "VEHICLE", "FAST TRAVEL", "RIDE" };
            int k = 0; for (int i = 0; i < 27; i++) { char nn[32]; snprintf(nn, sizeof nn, "%02d %s", i + 1, nm[i]); row(l.rows[k], nn, i < 3 ? "DONE" : i == 3 ? "NOW" : "--", i < 3 ? HT_WHITE : i == 3 ? HT_AMBER : HT_DIM); if (i == 3) l.rows[k].kind = HR_SEL; k++; }
            row(l.rows[k], "VERDICTS", "", HT_AMBER); l.rows[k++].kind = HR_HEAD;
            static const char *vn[9] = { "POSITION", "FACING", "CAMERA", "STANCE", "MOVEMENT", "FRAMES", "CLOCK", "PAUSE", "AREA" };
            for (int i = 0; i < 9; i++) row(l.rows[k++], vn[i], i < 2 ? "FOUND" : "--", i < 2 ? HT_WHITE : HT_DIM);
            l.nrows = k; if (n == "routine") row(l.rows[2], "03 STILL 1", "REDO 2", HT_RED);
            l.nlog = 2; snprintf(l.log[0].txt, 80, "Step 4: walk forward"); l.log[0].tone = HT_AMBER; l.log[0].age = 1; snprintf(l.log[1].txt, 80, "Probe started"); l.log[1].age = 30;
        }
        if (n == "routine11") {
            snprintf(p.tab, sizeof p.tab, "PROBE 7-1A"); snprintf(p.right, sizeof p.right, "STEP 5/11"); snprintf(p.head, sizeof p.head, "STAND UP"); p.headTone = HT_AMBER; snprintf(p.timer, sizeof p.timer, "00:02"); snprintf(p.sub, sizeof p.sub, "let go of crouch");
            l.a = HudAnim(); snprintf(l.tab, sizeof l.tab, "7-1A ROUTINE");
            static const char *nm[11] = { "SCAN", "PAN", "STILL", "CROUCH", "STAND UP 1", "CRAWL", "STAND UP 2", "WALK", "RUN", "AIM", "FINAL STILL" };
            int k = 0; for (int i = 0; i < 11; i++) { char nn[32]; snprintf(nn, sizeof nn, "%02d %s", i + 1, nm[i]); row(l.rows[k], nn, i < 4 ? "DONE" : i == 4 ? "NOW" : "--", i < 4 ? HT_WHITE : i == 4 ? HT_AMBER : HT_DIM); if (i == 4) l.rows[k].kind = HR_SEL; k++; }
            row(l.rows[k], "RESULTS", "", HT_AMBER); l.rows[k++].kind = HR_HEAD;
            static const char *rn[6] = { "CAMERA", "CLASSES", "POSES", "CLOCK", "FRAMES", "TIME" }; static const char *rv[6] = { "r 0.998 +1 ms", "112 CLASSES \xC2\xB7 2 OF OURS", "--", "--", "--", "--" };
            for (int i = 0; i < 6; i++) row(l.rows[k++], rn[i], rv[i], i < 2 ? HT_WHITE : HT_DIM);
            l.nrows = k; l.nlog = 1; snprintf(l.log[0].txt, 80, "Step 5: stand up"); l.log[0].tone = HT_AMBER; l.log[0].age = 1;
        }
        if (n == "watch" || n == "verdicts") {
            snprintf(p.tab, sizeof p.tab, "PROBE 6-2A"); snprintf(p.right, sizeof p.right, "WATCH 2/2"); snprintf(p.head, sizeof p.head, "KEEP WALKING AROUND"); p.headTone = HT_AMBER;
            snprintf(p.timer, sizeof p.timer, "00:04"); snprintf(p.sub, sizeof p.sub, "who reads the position"); p.nbars = 2;
            snprintf(p.barLab[0], 8, "WRITE"); p.bar[0] = 1; p.barTone[0] = HT_WHITE; snprintf(p.barLab[1], 8, "READ"); p.bar[1] = .6f; p.barTone[1] = HT_AMBER;
            l.a = HudAnim(); snprintf(l.tab, sizeof l.tab, "VERDICTS"); l.nrows = 9;
            row(l.rows[0], "POSITION", "FOUND", HT_WHITE); row(l.rows[1], "FACING", "FOUND", HT_WHITE); row(l.rows[2], "CAMERA", "FOUND", HT_WHITE);
            row(l.rows[3], "STANCE", "FOUND", HT_WHITE); row(l.rows[4], "MOVEMENT", "NONE", HT_DIM); row(l.rows[5], "FRAMES", "FOUND", HT_WHITE);
            row(l.rows[6], "CLOCK", "FOUND", HT_WHITE, n == "verdicts" ? .2f : -1); row(l.rows[7], "PAUSE", "NONE", HT_DIM); row(l.rows[8], "AREA", "SKIPPED", HT_DIM);
            l.nlog = 3; snprintf(l.log[0].txt, 80, "Writer phase done \xC2\xB7 6 hits"); l.log[0].tone = HT_AMBER; l.log[0].age = 1;
            snprintf(l.log[1].txt, 80, "Position found"); l.log[1].age = 12; snprintf(l.log[2].txt, 80, "Routine complete"); l.log[2].age = 14;
            if (n == "verdicts") r.compact = true;
        }
        if (n == "link") {
            snprintf(p.tab, sizeof p.tab, "LINK TEST"); snprintf(p.right, sizeof p.right, "PARTNER 7656...5116"); snprintf(p.head, sizeof p.head, "CONNECTED"); p.headTone = HT_GREEN;
            snprintf(p.timer, sizeof p.timer, "00:41"); snprintf(p.sub, sizeof p.sub, "86 ms \xC2\xB7 0.0%% lost \xC2\xB7 jitter 3 ms \xC2\xB7 relayed (fra)"); p.nbars = 1;
            snprintf(p.barLab[0], 8, "TEST"); p.bar[0] = .45f; p.barTone[0] = HT_WHITE; r.compact = true;
        }
        if (n == "long") {   // a headline longer than its room, next to the timer (tester screenshot, 6-2B)
            snprintf(p.tab, sizeof p.tab, "LINK TEST"); snprintf(p.right, sizeof p.right, "PARTNER 7656...5116 \xC2\xB7 RELAYED (MAD)"); snprintf(p.head, sizeof p.head, "PARTNER ON ANOTHER FIELD"); p.headTone = HT_AMBER;
            snprintf(p.timer, sizeof p.timer, "09:41"); snprintf(p.sub, sizeof p.sub, "no distance: the PCs found different fields \xC2\xB7 both positions are logged every 30 s"); p.nbars = 1;
            snprintf(p.barLab[0], 8, "TEST"); p.bar[0] = .3f; p.barTone[0] = HT_WHITE; r.compact = true;
            l.a = HudAnim(); snprintf(l.tab, sizeof l.tab, "VERDICTS"); l.nrows = 2;
            row(l.rows[0], "POSITION", "FOUND", HT_WHITE); row(l.rows[1], "PARTNER FIELD", "DIFFERENT FIELD", HT_AMBER);
            l.nlog = 1; snprintf(l.log[0].txt, 80, "Partner found a different field \xC2\xB7 no distance until both match"); l.log[0].tone = HT_AMBER; l.log[0].age = 1;
        }
        if (n.rfind("bronze", 0) == 0) {   // S6 design: the Bronze HUD, drawn by the same code with Bronze content
            r.a = HudAnim(); r.bronze = true;
            if (n.rfind("bronze-idle", 0) == 0) {   // not linked: one small hint, no SYNC, no CONTROLS, no session window
                hint.a = HudAnim(); r.a.close = p.a.close = l.a.close = b.a.close = 9;
                if (n == "bronze-idle") { snprintf(hint.key, 8, "F9"); snprintf(hint.what, 40, "TO LINK TO"); snprintf(hint.name, 40, "SHAKNOVA"); }
                else { snprintf(hint.what, 40, "NO PARTNER SET \xC2\xB7 SET ONE IN THE WORKBENCH"); }
            } else
            if (n == "bronze-banner") {
                b.a = HudAnim(); b.a.t = 9; const char *k[] = { "LOADER", "PACKLINE", "GAME BUILD", "STEAM", "PARTNER" }, *v[] = { "0.20.0", "PROTOCOL 1", "1.0.15.4", "READY", "SHAKNOVA" };
                b.nrows = 5; for (int i = 0; i < 5; i++) { row(b.rows[i], k[i], v[i], HT_WHITE); b.rowAge[i] = 5; }
                snprintf(b.status, sizeof b.status, "READY \xC2\xB7 F9 TO PAIR"); b.statusTone = HT_GREEN; b.bar = 1;
            } else {
                p.a = HudAnim(); l.a = HudAnim(); snprintf(p.tab, sizeof p.tab, "SESSION"); snprintf(p.right, sizeof p.right, "SHAKNOVA");
                snprintf(p.timer, sizeof p.timer, "08:41"); p.nbars = 2; snprintf(p.barLab[0], 8, "SNAP"); snprintf(p.barLab[1], 8, "LINK");
                snprintf(l.tab, sizeof l.tab, "SYNC");
                const char *k[] = { "SLOT", "PROTOCOL", "LINK", "PING", "LOSS", "JITTER", "SNAPSHOTS", "DESYNC", "FRAME", "PLAYERS" };
                const char *v[] = { "1 \xC2\xB7 HOST", "1 \xC2\xB7 MATCH", "JOINED", "86 ms", "0.4%", "3 ms", "15,204 IN", "0 \xC2\xB7 OK", "28 / s", "2 OF 2" };
                int tn[10] = { HT_WHITE, HT_WHITE, HT_GREEN, HT_WHITE, HT_WHITE, HT_WHITE, HT_WHITE, HT_GREEN, HT_WHITE, HT_GREEN };
                if (n == "bronze-session") {
                    snprintf(p.head, sizeof p.head, "TWO PLAYERS"); p.headTone = HT_GREEN; snprintf(p.sub, sizeof p.sub, "host \xC2\xB7 slot 1 \xC2\xB7 relayed (fra) \xC2\xB7 0 mismatches");
                    p.bar[0] = .96f; p.barTone[0] = HT_WHITE; p.bar[1] = 1; p.barTone[1] = HT_GREEN;
                    l.nlog = 3; snprintf(l.log[0].txt, 80, "Partner joined (slot 2)"); l.log[0].tone = HT_GREEN; l.log[0].age = 1;
                    snprintf(l.log[1].txt, 80, "Session started \xC2\xB7 host"); l.log[1].age = 20; snprintf(l.log[2].txt, 80, "Pairing with SHAKNOVA"); l.log[2].age = 30;
                }
                if (n == "bronze-trouble") {
                    snprintf(p.head, sizeof p.head, "LINK TROUBLE"); p.headTone = HT_AMBER; snprintf(p.sub, sizeof p.sub, "nothing from the partner for 6 s \xC2\xB7 dropped at 15 s");
                    p.bar[0] = .2f; p.barTone[0] = HT_AMBER; p.bar[1] = .4f; p.barTone[1] = HT_AMBER;
                    v[2] = "TROUBLE"; tn[2] = HT_AMBER; v[3] = "-- ms"; tn[3] = HT_DIM; v[4] = "31%"; tn[4] = HT_AMBER; v[5] = "48 ms"; tn[5] = HT_AMBER; v[9] = "2 OF 2"; tn[9] = HT_AMBER;
                    l.nlog = 2; snprintf(l.log[0].txt, 80, "No movement from the partner for 6 s"); l.log[0].tone = HT_AMBER; l.log[0].age = 1; snprintf(l.log[1].txt, 80, "Partner joined (slot 2)"); l.log[1].age = 400;
                }
                if (n == "bronze-refused") {
                    snprintf(p.head, sizeof p.head, "REFUSED \xC2\xB7 UPDATE"); p.headTone = HT_RED; snprintf(p.sub, sizeof p.sub, "host runs Packline 2, you run 1: update the loader");
                    p.bar[0] = 0; p.barTone[0] = HT_DIM; p.bar[1] = 0; p.barTone[1] = HT_RED;
                    v[1] = "1 \xC2\xB7 HOST HAS 2"; tn[1] = HT_RED; v[2] = "REFUSED"; tn[2] = HT_RED; v[3] = "-- ms"; tn[3] = HT_DIM; v[4] = "--"; tn[4] = HT_DIM; v[5] = "--"; tn[5] = HT_DIM; v[6] = "0 IN"; tn[6] = HT_DIM; v[7] = "--"; tn[7] = HT_DIM; v[9] = "1 OF 2"; tn[9] = HT_RED;
                    l.nlog = 1; snprintf(l.log[0].txt, 80, "Refused: update to Packline 2"); l.log[0].tone = HT_RED; l.log[0].age = 1;
                    es.a = HudAnim(); es.n = 1; HudErr &e = es.e[0]; snprintf(e.code, 20, "PL-REFUSED"); snprintf(e.what, 100, "Host has Packline 2, you 1");
                    snprintf(e.detail, 160, "HELLO sent, REFUSE from SHAKNOVA (host). Loader 0.20.0 here, Packline 1. Game build matches."); snprintf(e.fix, 100, "update the loader in the Workbench, then press F9");
                    snprintf(e.at, 12, "t+00:00:08");
                }
                if (n == "bronze-alone") {
                    snprintf(p.head, sizeof p.head, "WAITING FOR PARTNER"); p.headTone = HT_AMBER; snprintf(p.sub, sizeof p.sub, "pairing with SHAKNOVA \xC2\xB7 SHAKNOVA must press F9 too");
                    p.bar[0] = 0; p.barTone[0] = HT_DIM; p.bar[1] = .3f; p.barTone[1] = HT_AMBER; snprintf(p.timer, sizeof p.timer, "00:12");
                    v[0] = "--"; tn[0] = HT_DIM; v[1] = "--"; tn[1] = HT_DIM; v[2] = "SEARCHING"; tn[2] = HT_AMBER; v[3] = "--"; tn[3] = HT_DIM; v[4] = "--"; tn[4] = HT_DIM; v[5] = "--"; tn[5] = HT_DIM; v[6] = "0 IN"; tn[6] = HT_DIM; v[7] = "--"; tn[7] = HT_DIM; v[9] = "1 OF 2"; tn[9] = HT_AMBER;
                    l.nlog = 1; snprintf(l.log[0].txt, 80, "Pairing with SHAKNOVA"); l.log[0].tone = HT_AMBER; l.log[0].age = 1;
                }
                if (n == "bronze-desync") {
                    snprintf(p.head, sizeof p.head, "DESYNC"); p.headTone = HT_RED; snprintf(p.sub, sizeof p.sub, "the partner's copy of your movement differs from what you sent");
                    p.bar[0] = .9f; p.barTone[0] = HT_WHITE; p.bar[1] = 1; p.barTone[1] = HT_GREEN;
                    v[7] = "1 MISMATCH"; tn[7] = HT_RED; v[6] = "15,204 IN"; 
                    l.nlog = 1; snprintf(l.log[0].txt, 80, "Desync at tick 31,244 (second 08:12)"); l.log[0].tone = HT_RED; l.log[0].age = 1;
                    es.a = HudAnim(); es.n = 2; HudErr &e = es.e[0]; snprintf(e.code, 20, "PL-DESYNC"); snprintf(e.what, 100, "Mismatch at second 492");
                    snprintf(e.detail, 160, "Tick 31244, slot 1: our hash and SHAKNOVA's differ. 15,203 earlier checks matched."); snprintf(e.fix, 100, "press F10 for an analysis marker, then send the report");
                    snprintf(e.at, 12, "t+00:08:12");
                    HudErr &f = es.e[1]; snprintf(f.code, 20, "PL-LOSS"); f.tone = HT_AMBER; snprintf(f.what, 100, "Packet loss 31%% for 6 s"); snprintf(f.detail, 160, "No movement from SHAKNOVA for 6 s. The link drops at 15 s."); snprintf(f.at, 12, "t+00:07:58");
                }
                l.nrows = 10; for (int i = 0; i < 10; i++) row(l.rows[i], k[i], v[i], tn[i]);
            }
        }
        if (n == "notice") {
            snprintf(p.tab, sizeof p.tab, "JOINT OPERATIONS"); snprintf(p.head, sizeof p.head, "NO PARTNER SET"); p.headTone = HT_RED;
            snprintf(p.sub, sizeof p.sub, "set it in the Workbench, then F9 again"); r.compact = true;
            l.nlog = 1; l.panel = false; snprintf(l.log[0].txt, 80, "Link test: no partner set"); l.log[0].tone = HT_RED; l.log[0].age = 1;
        }
        OvCanvas cb, cp, cl, cr, cs, ce, cg, ch; hudDrawSplash(cs, spl, H, M, logo, st);
        if (n.rfind("bronze", 0) == 0 && l.nlog) {   // Bronze: the log lines sit under the SESSION panel, not under SYNC
            HudLeft lg; lg.a = l.a; lg.panel = false; lg.nlog = l.nlog; for (int i = 0; i < l.nlog; i++) lg.log[i] = l.log[i];
            l.nlog = 0; hudDrawLeft(cg, lg, H, M, st);
        }
        hudDrawBanner(cb, b, H, M, logo, st); hudDrawPrompt(cp, p, H, M, logo, st); hudDrawLeft(cl, l, H, M, st); hudDrawRight(cr, r, H, M, st);
        HudPlace pl = hudPlace(W, Hh, cb, cp, cr); hudDrawErrors(ce, es, H, M, st); hudDrawHint(ch, hint, H, M, st);
        std::string d = std::string(argv[1]) + "/" + n;
        save(d + ".splash.rgba", cs); save(d + ".banner.rgba", cb); save(d + ".prompt.rgba", cp); save(d + ".left.rgba", cl); save(d + ".right.rgba", cr); save(d + ".errs.rgba", ce); save(d + ".log.rgba", cg); save(d + ".hint.rgba", ch);
        FILE *f = fopen((d + ".place").c_str(), "w");
        fprintf(f, "%.0f %.0f %.0f %.0f %.0f %.0f %.0f %.0f %.0f %.0f %.0f %.0f %.0f %.0f %.0f %.0f\n", pl.bx, pl.by, pl.px, pl.py, pl.lx, pl.ly, pl.rx, pl.ry, W / 2 - cs.w / 2.f, Hh / 2 - cs.h / 2.f, pl.lx, 56 * st.s, pl.px, pl.py + cp.h + 8 * st.s, W / 2 - ch.w / 2.f, 56 * st.s); fclose(f);
    }
    return 0;
}
