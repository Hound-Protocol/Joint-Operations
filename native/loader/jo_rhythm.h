// SPDX-License-Identifier: GPL-3.0-only WITH LicenseRef-JO-Steamworks-MGSV-exception
// Copyright (C) 2026 Hound Protocol and contributors
// Game rhythm (Probe 6-0B): how often the game asks for the controller state, which follows its frame loop.
// Test run 13 found that the game never creates a DirectInput device: it reads the keyboard and mouse through Raw
// Input and controllers through XInput 1.3 (XInputGetState, imported by number). So the counting moved to a second
// small stand-in, xinput1_3.dll in the game folder (native/xinput/). It forwards every call unchanged to Windows' own
// XInput and only counts how often the game asks. Calls less than 2 ms apart count as one read (a game asks for all
// four controller slots at once, once per frame). The loader reads the counters through the stand-in's JO_Rhythm
// export and writes one line every 10 s. Written from scratch (HP-POL-003).
#pragma once
#include <windows.h>
#include <cstdio>
#include <cstring>

struct JoRhythm {
    char kind[24];
    volatile LONG64 last;                  // time of the last read (QueryPerformanceCounter)
    volatile LONG calls, polls, maxUs, stalls;
    volatile LONG64 sumUs;
    volatile LONG hist[201];               // gaps between reads in whole ms, 200 = 200 ms or more
    void hit() {
        static LARGE_INTEGER f = [] { LARGE_INTEGER x; QueryPerformanceFrequency(&x); return x; }();
        LARGE_INTEGER n; QueryPerformanceCounter(&n);
        InterlockedIncrement(&calls);
        LONG64 prev = InterlockedExchange64(&last, n.QuadPart);
        if (!prev) return;
        LONG us = (LONG)((n.QuadPart - prev) * 1000000 / f.QuadPart);
        if (us < 2000) { InterlockedExchange64(&last, prev); return; }   // same burst: keep the burst's first time
        InterlockedIncrement(&polls); InterlockedAdd64(&sumUs, us);
        LONG ms = us / 1000; InterlockedIncrement(&hist[ms > 200 ? 200 : ms]);
        if (us >= 100000) InterlockedIncrement(&stalls);
        for (LONG m = maxUs; us > m && InterlockedCompareExchange(&maxUs, us, m) != m; m = maxUs) {}
    }
};

// One line for a counter, then reset it: reads a second over `secs`, the gaps between reads, stalls (100 ms or more)
[[maybe_unused]] static void rhythmReport(JoRhythm &r, const char *why, double secs, void (*log)(const char *, ...)) {
    LONG calls = InterlockedExchange(&r.calls, 0), polls = InterlockedExchange(&r.polls, 0), mx = InterlockedExchange(&r.maxUs, 0), st = InterlockedExchange(&r.stalls, 0);
    LONG64 sum = InterlockedExchange64(&r.sumUs, 0);
    LONG h[201]; for (int k = 0; k <= 200; k++) h[k] = InterlockedExchange(&r.hist[k], 0);
    if (!calls) { log("rhythm (%s): the game did not ask for the %s", why, r.kind); return; }
    int p50 = -1, p99 = -1; LONG acc = 0;
    for (int k = 0; k <= 200 && polls; k++) { acc += h[k]; if (p50 < 0 && acc * 2 >= polls) p50 = k; if (p99 < 0 && acc * 100LL >= polls * 99LL) p99 = k; }
    log("rhythm (%s): %s read %.1f times a second (%ld calls), gap avg %.1f ms, middle %d ms, 99%% under %d ms, longest %.0f ms, stalls %ld",
        why, r.kind, polls / secs, calls, polls ? sum / 1000.0 / polls : 0.0, p50 + 1, p99 + 1, mx / 1000.0, st);
}
