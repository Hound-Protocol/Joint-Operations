// Host tests for the hook planner (jo_hook.h): bytes only, no Windows, no game.
#pragma GCC diagnostic ignored "-Wformat-truncation"   // the truncation test below cuts on purpose
#include <stdio.h>
#include <string.h>
#include "../jo_hook.h"
#include "../jo_hookobs.h"
static int fails = 0, total = 0;
#define CHECK(c) do { total++; if (!(c)) { fails++; printf("FAIL line %d: %s\n", __LINE__, #c); } } while (0)
using namespace johook;
int main() {
    Spec s = {"test", 0x1000, {0x48, 0x89, 0x5C, 0x24, 0x08, 0x57, 0x48, 0x83, 0xEC, 0x20}, 10};
    uint8_t mem[32]; memcpy(mem, s.expect, 10);
    CHECK(specOk(s)); CHECK(matches(mem, s));
    mem[3] ^= 1; CHECK(!matches(mem, s)); mem[3] ^= 1;             // one changed byte: no hook
    Spec shortS = s; shortS.len = 4; CHECK(!specOk(shortS) && !matches(mem, shortS));
    Spec longS = s; longS.len = MAX_STOLEN + 1; CHECK(!specOk(longS));
    // trampoline: stolen bytes, then FF 25 00000000 + target+len
    uint8_t t[64]; uint64_t target = 0x1409B59D0ull; int n = buildTrampoline(t, s, target);
    CHECK(n == 10 + ISLAND_SIZE); CHECK(memcmp(t, s.expect, 10) == 0); CHECK(t[10] == 0xFF && t[11] == 0x25 && t[12] == 0 && t[13] == 0 && t[14] == 0 && t[15] == 0);
    uint64_t back = 0; for (int i = 0; i < 8; i++) back |= (uint64_t)t[16 + i] << (8 * i); CHECK(back == target + 10);
    // island: absolute jump to the hook function
    uint8_t is[16]; uint64_t hookFn = 0x7FF612345678ull; CHECK(buildIsland(is, hookFn) == 14);
    uint64_t got = 0; for (int i = 0; i < 8; i++) got |= (uint64_t)is[6 + i] << (8 * i); CHECK(got == hookFn && is[0] == 0xFF && is[1] == 0x25);
    // patch: E9 rel32 to the island, NOP fill
    uint8_t p[32]; uint64_t island = target - 0x100000; CHECK(buildPatch(p, s, target, island));
    CHECK(p[0] == 0xE9); int32_t r = 0; memcpy(&r, p + 1, 4); CHECK((int64_t)target + 5 + r == (int64_t)island);
    for (int i = 5; i < 10; i++) CHECK(p[i] == 0x90);
    island = target + 0x2000000; CHECK(buildPatch(p, s, target, island)); memcpy(&r, p + 1, 4); CHECK((int64_t)target + 5 + r == (int64_t)island);   // island after the target
    CHECK(!buildPatch(p, s, target, target + 0x80000005ull));        // one byte too far: refused, nothing written
    CHECK(!buildPatch(p, s, target, target - 0x80000100ull));
    CHECK(buildPatch(p, s, target, target + 0x80000004ull));          // the largest forward distance still fits
    CHECK(buildPatch(p, s, target, target + 5 - 0x80000000ull));      // the largest backward distance still fits
    CHECK(!buildPatch(p, s, target, target + 4 - 0x80000000ull));
    Spec five = {"five", 0x2000, {0x55, 0x48, 0x89, 0xE5, 0x90}, 5}; CHECK(specOk(five)); CHECK(buildPatch(p, five, target, target - 0x1000)); CHECK(p[0] == 0xE9);
    CHECK(buildTrampoline(t, shortS, target) == 0);
    // observer helpers: names only, bounded, no raw bytes
    { char o[16]; const uint8_t a[] = {'T','p','p','/','s','t','a','r','t','.','l','u','a',0,'x'}; size_t n = obsCleanName(a, sizeof a, o, sizeof o); CHECK(n == 13 && !strcmp(o, "Tpp/start.lua") && obsLooksLikeName(o, n)); }
    { char o[8]; const uint8_t a[] = {'A','B','C','D','E','F','G','H','I','J'}; size_t n = obsCleanName(a, sizeof a, o, sizeof o); CHECK(n == 7 && o[7] == 0); }   // cut to the buffer, always terminated
    { char o[8]; const uint8_t a[] = {0x01, 'a', 'b'}; CHECK(obsCleanName(a, sizeof a, o, sizeof o) == 0 && o[0] == 0); }       // binary stays out
    { char o[8]; const uint8_t a[] = {'h', 0xC3, 0xA9}; CHECK(obsCleanName(a, sizeof a, o, sizeof o) == 1); }                   // stops at a non-ASCII byte
    CHECK(!obsLooksLikeName("abc", 3) && !obsLooksLikeName("abcdef", 6) && obsLooksLikeName("a.lua", 5));
    CHECK(!strcmp(obsChunkKind(0x1B), "compiled") && !strcmp(obsChunkKind(0x1C), "compiled") && !strcmp(obsChunkKind('-'), "text"));
    CHECK(!obsShouldLog(0) && obsShouldLog(1) && obsShouldLog(200) && !obsShouldLog(201) && !obsShouldLog(999) && obsShouldLog(1000) && obsShouldLog(3000));
    { char l[160]; obsFormatChunk(l, sizeof l, 3, "Tpp/start.lua", true, 1234, '-'); CHECK(!strcmp(l, "hook: lua chunk #3 name=Tpp/start.lua size=1234 kind=text"));
      obsFormatChunk(l, sizeof l, 4, "", false, 9, -1); CHECK(strstr(l, "(none or not readable)") && strstr(l, "unread")); }
    { char l[200]; obsFormatCreate(l, sizeof l, 1, true, "/x/y.fpk", true, 563200); CHECK(!strcmp(l, "hook: player instance setup #1 package=/x/y.fpk block size=563200"));
      obsFormatCreate(l, sizeof l, 2, false, "", false, 0); CHECK(strstr(l, "not readable in the layouts tried") && strstr(l, "block size=unread")); }
    { char l[40], nm[80]; memset(nm, 'a', 79); nm[79] = 0; int n = obsFormatChunk(l, sizeof l, 5, nm, true, 1, 'x'); CHECK(n > 0 && strlen(l) < sizeof l); }   // always cut safely
    { char o[48]; uint64_t B = 0x140000000ull, Z = 0x9E00000ull;
      obsFormatWord(o, sizeof o, 0, B, Z, false); CHECK(!strcmp(o, "zero"));
      obsFormatWord(o, sizeof o, B + 0x22A8548ull, B, Z, true); CHECK(!strcmp(o, "exe+0x22A8548"));            // inside the image: offset only, even if readable
      obsFormatWord(o, sizeof o, 0x1F6D12275219ull, B, Z, true); CHECK(!strcmp(o, "ptr") && !strstr(o, "1F6D"));  // heap pointer: never printed
      obsFormatWord(o, sizeof o, 563200, B, Z, false); CHECK(!strcmp(o, "num 563200"));
      obsFormatWord(o, sizeof o, (7ull << 32) | 3, B, Z, false); CHECK(!strcmp(o, "pair 3 7"));
      obsFormatWord(o, sizeof o, 0x1F6D12275219ull, B, Z, false); CHECK(!strcmp(o, "other") && !strstr(o, "1F6D"));  // unreadable big value: not printed
      obsFormatWord(o, sizeof o, B + Z, B, Z, false); CHECK(strcmp(o, "zero") && strncmp(o, "exe", 3));       // one past the image is not the image
    }
    { char l[240]; obsFormatShape(l, sizeof l, 2, 1, "ptr, num 563200"); CHECK(!strcmp(l, "hook: player instance setup #2 settings shape: name layout=1; words: ptr, num 563200"));
      obsFormatPeek(l, sizeof l, 2, 0, true, "/x/y.fpk", false); CHECK(!strcmp(l, "hook: player instance setup #2 word 0 points to text \"/x/y.fpk\" (read-only)"));
      obsFormatPeek(l, sizeof l, 2, 3, false, "zero, ptr", true); CHECK(strstr(l, "words") && strstr(l, "(writable)")); }
    { char l[300]; obsFormatIdentity(l, sizeof l, 2, 0, 0, 0, -1); CHECK(strstr(l, "no two-players call seen yet"));
      obsFormatIdentity(l, sizeof l, 1, 1, 0, 0, -1); CHECK(strstr(l, "first two-players call (kept"));
      obsFormatIdentity(l, sizeof l, 3, 2, 0x155u, 0xAAu, 1); CHECK(strstr(l, "same words [0 2 4 6 8]") && strstr(l, "different words [1 3 5 7]") && strstr(l, "name string same"));
      obsFormatIdentity(l, sizeof l, 4, 2, 0, 0xFFFu, 0); CHECK(strstr(l, "same words []") && strstr(l, "different words [0 1 2 3 4 5 6 7 8 9 10 11]") && strstr(l, "name string different"));
      obsFormatIdentity(l, sizeof l, 4, 2, 1, 0, -1); CHECK(strstr(l, "name string unknown")); }
    { char l[400]; obsFormatChain(l, sizeof l, 2, true, true, false, true, "num 7, zero"); CHECK(!strcmp(l, "hook: player instance setup #2 name chain: settings block writable=yes, holder writable=yes, string in game image=no, string writable=yes, 16 bytes before the text: num 7, zero"));
      obsFormatChain(l, sizeof l, 2, false, false, true, false, "unread"); CHECK(strstr(l, "settings block writable=no") && strstr(l, "string in game image=yes") && strstr(l, "string writable=no")); }
    { char l[500]; obsFormatHolder(l, sizeof l, 3, 60, true, "other", "other", 1, 1, 0, 0);
      CHECK(strstr(l, "text length 60 (terminator found)") && strstr(l, "same package as last call: word 1 same, word 2 same") && strstr(l, "other package: word 1 different, word 2 different"));
      obsFormatHolder(l, sizeof l, 1, 62, false, "zero", "num 5", -1, -1, -1, -1);
      CHECK(strstr(l, "terminator not found") && strstr(l, "word 1 no earlier call, word 2 no earlier call") && strstr(l, "are zero, num 5")); }
    // ---- E3a: free-roam two-players swap (pure decision, plan and log line; no game memory here) ----
    CHECK(strlen(SW_SINGLE_PATH) == 62 && strlen(SW_TWO_PATH) == 60 && SW_SINGLE_SIZE == 563200 && SW_TWO_SIZE == 1126400 && SW_PAIR22 == 0x200000002ull);
    {   // the reference comes from a two-players call and is only kept when every part matches what E2d saw
        SwapRef r; CHECK(swapMakeRef(&r, SW_TWO_PATH, 60, true, SW_TWO_SIZE, 0x1122334455667788ull, SW_PAIR22, SW_PAIR22) && r.have && r.hash == 0x1122334455667788ull && r.w3 == SW_PAIR22 && r.w5 == SW_PAIR22);
        CHECK(!swapMakeRef(&r, SW_SINGLE_PATH, 62, true, SW_SINGLE_SIZE, 0x1122334455667788ull, SW_PAIR22, SW_PAIR22));   // single-player call is no reference
        CHECK(!swapMakeRef(&r, SW_TWO_PATH, 60, false, SW_TWO_SIZE, 0x11ull, SW_PAIR22, SW_PAIR22));                      // no terminator
        CHECK(!swapMakeRef(&r, SW_TWO_PATH, 60, true, SW_TWO_SIZE, 0, SW_PAIR22, SW_PAIR22));                             // zero hash
        CHECK(!swapMakeRef(&r, SW_TWO_PATH, 60, true, SW_SINGLE_SIZE, 0x11ull, SW_PAIR22, SW_PAIR22));                    // wrong block size
        CHECK(!swapMakeRef(&r, SW_TWO_PATH, 60, true, SW_TWO_SIZE, 0x11ull, SW_PAIR22, 0x300000002ull));                  // word 5 not pair 2 2
        CHECK(!swapMakeRef(&r, SW_TWO_PATH, 59, true, SW_TWO_SIZE, 0x11ull, SW_PAIR22, SW_PAIR22));                       // length not 60
    }
    {   SwapIn in; memset(&in, 0, sizeof in); in.enabled = true; in.max = 1; in.done = 0;
        swapMakeRef(&in.ref, SW_TWO_PATH, 60, true, SW_TWO_SIZE, 0xABCDEF0123456789ull, SW_PAIR22, SW_PAIR22);
        memcpy(in.text, SW_SINGLE_PATH, 62); in.textLen = 62; in.nul = true; in.sizeWord = SW_SINGLE_SIZE; in.settingsW = in.holderW = in.textW = true;
        CHECK(swapDecide(in) == SWAP_GO);
        SwapOut o; swapPlan(in.ref, &o);
        CHECK(o.writeLen == 61 && !strcmp(o.text, SW_TWO_PATH) && o.text[60] == 0);   // 60 characters plus the terminator: fits inside the old 62
        CHECK(o.holderW1 == 60 && o.holderW2 == 0xABCDEF0123456789ull && o.sizeWord == 1126400 && o.w3 == SW_PAIR22 && o.w5 == SW_PAIR22);
        { SwapIn x = in; x.enabled = false; CHECK(swapDecide(x) == SWAP_OFF); }
        { SwapIn x = in; x.done = 1; CHECK(swapDecide(x) == SWAP_LIMIT); }
        { SwapIn x = in; x.max = 0; CHECK(swapDecide(x) == SWAP_LIMIT); }
        { SwapIn x = in; x.ref.have = false; CHECK(swapDecide(x) == SWAP_NOREF); }
        { SwapIn x = in; memcpy(x.text, SW_TWO_PATH, 61); x.textLen = 60; CHECK(swapDecide(x) == SWAP_NOT_SINGLE); }        // already two players
        { SwapIn x = in; x.text[61] = 'X'; CHECK(swapDecide(x) == SWAP_NOT_SINGLE); }                                         // one character off
        { SwapIn x = in; x.nul = false; CHECK(swapDecide(x) == SWAP_NOT_SINGLE); }
        { SwapIn x = in; x.textLen = 61; CHECK(swapDecide(x) == SWAP_NOT_SINGLE); }
        { SwapIn x = in; x.sizeWord = 1126400; CHECK(swapDecide(x) == SWAP_SIZE); }
        { SwapIn x = in; x.sizeWord = 563201; CHECK(swapDecide(x) == SWAP_SIZE); }
        { SwapIn x = in; x.settingsW = false; CHECK(swapDecide(x) == SWAP_NOT_WRITABLE); }
        { SwapIn x = in; x.holderW = false; CHECK(swapDecide(x) == SWAP_NOT_WRITABLE); }
        { SwapIn x = in; x.textW = false; CHECK(swapDecide(x) == SWAP_NOT_WRITABLE); }
        { SwapIn x = in; x.enabled = false; x.done = 5; x.ref.have = false; CHECK(swapDecide(x) == SWAP_OFF); }              // the first refusal reason wins, in a fixed order
    }
    { char l[300];
      swapFormatLine(l, sizeof l, 7, SWAP_GO, true); CHECK(!strcmp(l, "hook: free roam two #7: swapped 6 values to the two-players package (read-back ok)"));
      swapFormatLine(l, sizeof l, 7, SWAP_GO, false); CHECK(strstr(l, "swapped 6 values") && strstr(l, "read-back FAILED"));
      swapFormatLine(l, sizeof l, 8, SWAP_NOREF, false); CHECK(strstr(l, "#8: not done: no two-players reference captured yet") && !strstr(l, "swapped"));
      swapFormatLine(l, sizeof l, 8, SWAP_NOT_WRITABLE, false); CHECK(strstr(l, "not done:") && strstr(l, "not writable"));
      for (int v = 1; v <= 5; v++) { swapFormatLine(l, sizeof l, 1, (SwapVerdict)v, false); CHECK(strstr(l, "not done:") && !strstr(l, "swapped")); } }
    // ---- scan of Lua chunks for package name pieces (read only): single_player, two_player, game_obj, .fpk; also across 4 KB block borders ----
    {   NeedleScan sc; obsScanInit(&sc); const char *t = "xx single_player_game_obj.fpk yy two_players_game_obj.fpk zz single_player_game_obj.fpk";
        obsScanBlock(&sc, (const uint8_t *)t, strlen(t)); CHECK(sc.single == 2 && sc.two == 1 && sc.obj == 3 && sc.fpk == 3);
        NeedleScan b; const char *u = "aaa two_players_game_obj.fpk bbb"; size_t L = strlen(u);
        for (size_t cut = 1; cut < L; cut++) { obsScanInit(&b); obsScanBlock(&b, (const uint8_t *)u, cut); obsScanBlock(&b, (const uint8_t *)u + cut, L - cut); CHECK(b.two == 1 && b.obj == 1 && b.fpk == 1 && b.single == 0); }   // every possible split: counted once
        NeedleScan d; obsScanInit(&d); for (size_t i = 0; i < L; i++) obsScanBlock(&d, (const uint8_t *)u + i, 1); CHECK(d.two == 1 && d.obj == 1 && d.fpk == 1);   // one byte at a time
        NeedleScan e; obsScanInit(&e); const uint8_t bin[] = {0, 1, 2, 'g', 'a', 'm', 'e', '_', 'o', 'b', 'j', 0xFF}; obsScanBlock(&e, bin, sizeof bin); CHECK(e.single == 0 && e.two == 0 && e.fpk == 0 && e.obj == 1);   // found inside binary too
        NeedleScan f; obsScanInit(&f); obsScanBlock(&f, nullptr, 0); obsScanBlock(&f, (const uint8_t *)"two_player", 10); CHECK(f.two == 1 && f.obj == 0 && f.fpk == 0 && f.single == 0);   // the short form counts
        NeedleScan g; obsScanInit(&g); obsScanBlock(&g, (const uint8_t *)"two_players one_player single_players", 38); CHECK(g.two == 1 && g.single == 1);
        NeedleScan big; obsScanInit(&big); static uint8_t mem[9000]; memset(mem, 'x', sizeof mem); memcpy(mem + 4090, "game_obj", 8); memcpy(mem + 8185, "single_player", 13); obsScanBlock(&big, mem, sizeof mem); CHECK(big.obj == 1 && big.single == 1);   // one call with more than one internal block
        char l[300]; obsFormatScan(l, sizeof l, 7, "@Tpp/x.lua", true, 1, 2, 3, 4); CHECK(!strcmp(l, "hook: lua chunk #7 name=@Tpp/x.lua names packages: single_player 1, two_player 2, game_obj 3, .fpk 4"));
        obsFormatScan(l, sizeof l, 8, "", false, 0, 1, 1, 0); CHECK(strstr(l, "name=(none or not readable)") && strstr(l, "two_player 1")); }
    // ---- caller chain of the player-instance setup (read only): return addresses as offsets into the game image, nearest first; outside the image is "x" ----
    {   const uint64_t base = 0x140000000ull, size = 0x3000000ull; char l[400];
        uint64_t a[4] = {base + 0x9B6A10, base + 0x1A4DA21, 0x7FFE12345678ull, base + 0xA};
        obsFormatCallers(l, sizeof l, 3, a, 4, base, size);
        CHECK(!strcmp(l, "hook: player instance setup #3 callers (game image offsets, nearest first): +0x9b6a10 +0x1a4da21 x +0xa"));
        uint64_t e[4] = {base - 1, base, base + size - 1, base + size};                                // the image borders: the last byte is in, one past is out
        obsFormatCallers(l, sizeof l, 1, e, 4, base, size); CHECK(strstr(l, ": x +0x0 +0x2ffffff x") && !strstr(l, "0x3000000"));
        obsFormatCallers(l, sizeof l, 2, a, 0, base, size); CHECK(strstr(l, "#2 callers") && strstr(l, "none captured") && !strstr(l, "+0x"));
        obsFormatCallers(l, sizeof l, 2, nullptr, 5, base, size); CHECK(strstr(l, "none captured"));    // no array: nothing is read
        uint64_t many[40]; for (int i = 0; i < 40; i++) many[i] = base + 0x100 + (uint64_t)i;
        obsFormatCallers(l, sizeof l, 4, many, 40, base, size); int toks = 0; for (const char *q = l; (q = strstr(q, "+0x")); q++) toks++; CHECK(toks == 16);   // at most 16 frames
        obsFormatCallers(l, sizeof l, 4, many, 40, base, 0); CHECK(!strstr(l, "+0x") && strstr(l, " x x x"));   // an unknown image size: every frame is outside
        char small[48]; memset(small, 'Q', sizeof small); int r = obsFormatCallers(small, 40, 5, many, 16, base, size);                  // a buffer too small: cut, terminated, nothing written past cap
        CHECK(strlen(small) < 40 && small[39] == 0 && small[40] == 'Q' && small[47] == 'Q' && r > 0);
        memset(small, 'Q', sizeof small); obsFormatCallers(small, 0, 5, many, 16, base, size); CHECK(small[0] == 'Q'); }
    // ---- E3e: function starts of the callers, their first bytes, and the values on the Lua stack of the calling function (read only) ----
    {   const uint64_t base = 0x140000000ull, size = 0x3000000ull; char l[500];
        uint64_t st[3] = {base + 0x9B9A00, 0, base + 0x33DD0};
        obsFormatFuncStarts(l, sizeof l, 3, st, 3, base, size);
        CHECK(!strcmp(l, "hook: player instance setup #3 function starts (game image offsets, same order as the callers): +0x9b9a00 x +0x33dd0"));
        const uint8_t b[16] = {0x48, 0x89, 0x5c, 0x24, 0x08, 0x57, 0x48, 0x83, 0xec, 0x20, 0x40, 0xb7, 0x01, 0xe8, 0x2e, 0x63};
        obsFormatStartBytes(l, sizeof l, 3, 4, b, 16);
        CHECK(!strcmp(l, "hook: player instance setup #3 first 16 bytes of the function of caller 4: 48 89 5c 24 08 57 48 83 ec 20 40 b7 01 e8 2e 63"));
        obsFormatStartBytes(l, sizeof l, 3, 4, b, 0); CHECK(strstr(l, "caller 4") && strstr(l, "not readable"));
        obsFormatStartBytes(l, sizeof l, 3, 4, nullptr, 16); CHECK(strstr(l, "not readable"));
        obsFormatStartBytes(l, sizeof l, 3, 4, b, 99); CHECK(strstr(l, "first 16 bytes"));             // never more than 16 bytes
        char sm[40]; memset(sm, 'Q', sizeof sm); obsFormatStartBytes(sm, 30, 3, 4, b, 16); CHECK(sm[29] == 0 && sm[30] == 'Q' && sm[39] == 'Q');
        CHECK(obsFnv((const uint8_t *)"", 0) == 2166136261u); CHECK(obsFnv((const uint8_t *)"a", 1) == 0xE40C292Cu);
        LuaArg a[11]; memset(a, 0, sizeof a);
        a[0].tt = 3; a[0].num = 2; a[1].tt = 1; a[1].boolv = 1; a[2].tt = 4; a[2].len = 12; a[2].hash = 0x1a2b3c4d; a[3].tt = 0; a[4].tt = 5;
        obsFormatLuaArgs(l, sizeof l, 3, true, 5, a);
        CHECK(!strcmp(l, "hook: player instance setup #3 values on the Lua stack of the calling function, count 5: number 2, boolean true, string length 12 hash 1a2b3c4d, nil, table"));
        obsFormatLuaArgs(l, sizeof l, 3, true, 0, a); CHECK(strstr(l, "count 0: none"));
        obsFormatLuaArgs(l, sizeof l, 3, false, 5, a); CHECK(strstr(l, "not read") && !strstr(l, "count"));
        LuaArg c[4]; memset(c, 0, sizeof c); c[0].tt = 6; c[1].tt = 7; c[2].tt = 8; c[3].tt = 99; obsFormatLuaArgs(l, sizeof l, 1, true, 4, c);
        CHECK(strstr(l, "function, userdata, thread, type 99"));
        LuaArg d[2]; memset(d, 0, sizeof d); d[0].tt = 3; d[0].num = 0.5; d[1].tt = 1; obsFormatLuaArgs(l, sizeof l, 1, true, 2, d); CHECK(strstr(l, "number 0.5, boolean false"));
        LuaArg e[1]; memset(e, 0, sizeof e); e[0].tt = 4; e[0].len = -1; obsFormatLuaArgs(l, sizeof l, 1, true, 1, e); CHECK(strstr(l, "string unreadable") && !strstr(l, "hash"));
        for (int i = 0; i < 11; i++) { a[i].tt = 3; a[i].num = i; }
        obsFormatLuaArgs(l, sizeof l, 2, true, 11, a); CHECK(strstr(l, "count 11:") && strstr(l, "number 7") && !strstr(l, "number 8") && strstr(l, "more not shown"));   // at most 8 values described
        memset(sm, 'Q', sizeof sm); obsFormatLuaArgs(sm, 30, 2, true, 11, a); CHECK(sm[29] == 0 && sm[30] == 'Q'); }
    // ---- T3 binding observer: per-thread record of the script function's calls (F117) ----
    { BindSlot tab[BIND_SLOTS]; memset(tab, 0, sizeof tab);
      LuaArg a[8]; memset(a, 0, sizeof a); a[0].tt = 3; a[0].num = 2; a[1].tt = 1; a[1].boolv = 1;
      obsBindPush(tab, 7, 5000, 1, true, 2, a);
      const BindEntry *f = obsBindFind(tab, 7, 4000); CHECK(f && f->k == 1 && f->count == 2 && f->ok);
      CHECK(!obsBindFind(tab, 7, 6000));                                    // the setup is not below that call
      CHECK(!obsBindFind(tab, 8, 4000));                                    // another thread
      a[0].num = 9; obsBindPush(tab, 7, 4500, 2, true, 1, a);              // a call inside the first one
      f = obsBindFind(tab, 7, 4000); CHECK(f && f->k == 2 && f->a[0].num == 9);   // nearest one
      obsBindPop(tab, 7, 4500); f = obsBindFind(tab, 7, 4000); CHECK(f && f->k == 1);   // returned: gone
      obsBindPush(tab, 7, 4500, 3, true, 0, a); obsBindPush(tab, 7, 4800, 4, false, 0, a);   // 4500 never returned (error), a shallower call came
      f = obsBindFind(tab, 7, 4000); CHECK(f && f->k == 4 && !f->ok);
      obsBindPop(tab, 7, 4800); f = obsBindFind(tab, 7, 4000); CHECK(f && f->k == 1);        // the dead one was dropped, not kept
      obsBindPop(tab, 7, 5000); CHECK(!obsBindFind(tab, 7, 4000));
      obsBindPush(tab, 7, 5000, 5, true, 0, a); obsBindPush(tab, 7 + BIND_SLOTS, 100, 6, true, 0, a);   // same slot, other thread
      CHECK(!obsBindFind(tab, 7, 50) && obsBindFind(tab, 7 + BIND_SLOTS, 50) && obsBindFind(tab, 7 + BIND_SLOTS, 50)->k == 6);
      obsBindPush(tab, 0, 900, 7, true, 0, a); CHECK(!obsBindFind(tab, 0, 10));                // thread id 0 is never stored
      BindSlot t2[BIND_SLOTS]; memset(t2, 0, sizeof t2);
      for (int i = 0; i < 6; i++) obsBindPush(t2, 3, 9000 - 100 * (uint64_t)i, 10 + i, true, 0, a);   // nested deeper than the room
      f = obsBindFind(t2, 3, 10); CHECK(f && f->k == 15);                                       // the nearest is kept
      obsBindPop(t2, 3, 9000 - 500); obsBindPop(t2, 3, 9000 - 400); obsBindPop(t2, 3, 9000 - 300); obsBindPop(t2, 3, 9000 - 200);
      f = obsBindFind(t2, 3, 10); CHECK(!f || f->k <= 11);                                      // the oldest may have been dropped, never a wrong one
      LuaArg b[10]; memset(b, 0, sizeof b); for (int i = 0; i < 10; i++) { b[i].tt = 3; b[i].num = i; }
      BindSlot t3[BIND_SLOTS]; memset(t3, 0, sizeof t3); obsBindPush(t3, 4, 700, 1, true, 10, b);
      f = obsBindFind(t3, 4, 1); CHECK(f && f->count == 10 && f->a[7].num == 7);                // count kept, at most 8 values stored
      char l[600]; char sm[64];
      obsFormatBindFound(l, sizeof l, 2, f);
      CHECK(strstr(l, "player instance setup #2") && strstr(l, "binding call #1") && strstr(l, "count 10:") && strstr(l, "number 7") && !strstr(l, "number 8") && strstr(l, "more not shown"));
      obsFormatBindFound(l, sizeof l, 2, nullptr); CHECK(strstr(l, "no call of the script function") && !strstr(l, "count"));
      BindEntry bad; memset(&bad, 0, sizeof bad); bad.k = 9; bad.ok = false; obsFormatBindFound(l, sizeof l, 3, &bad); CHECK(strstr(l, "binding call #9") && strstr(l, "not read") && !strstr(l, "count"));
      BindEntry none; memset(&none, 0, sizeof none); none.k = 4; none.ok = true; obsFormatBindFound(l, sizeof l, 3, &none); CHECK(strstr(l, "count 0: none"));
      memset(sm, 'Q', sizeof sm); obsFormatBindFound(sm, 20, 3, f); CHECK(sm[19] == 0 && sm[20] == 'Q');
      obsFormatBindSeen(l, sizeof l, 12, 345, true, 2, a); CHECK(strstr(l, "binding call #12") && strstr(l, "thread 345") && strstr(l, "count 2: number 9, boolean true"));
      obsFormatBindSeen(l, sizeof l, 13, 345, false, 0, a); CHECK(strstr(l, "binding call #13") && strstr(l, "not read"));
      CHECK(obsBindShouldLog(1) && obsBindShouldLog(30) && !obsBindShouldLog(31) && !obsBindShouldLog(0) && obsBindShouldLog(5000) && !obsBindShouldLog(5001)); }
    printf("hook tests: %d passed, %d failed\n", total - fails, fails);
    return fails ? 1 : 0;
}
