// SPDX-License-Identifier: GPL-3.0-only WITH LicenseRef-JO-Steamworks-MGSV-exception
// Copyright (C) 2026 Hound Protocol and contributors
// jo_steps.h: named run-time step switches (method idea from the DDT docs, own code). Pure: text in, answers out. No files, no Windows calls.
// Every state-changing experiment (a hook that edits, a Lua call, a Warp) is a NAMED step. A step is OFF unless it is switched on.
// Two places can switch it: `[steps]` in jointops.ini (read at start) and a trigger file the lead's block writes while the game runs.
// A step name must match a name compiled into this table exactly. An unknown name is refused and counted, never created.
// The word "all" with off is a kill switch: every step answers false until a later "all=on". It never turns anything on by itself.
#pragma once
#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

namespace jostep {

// The registry. Add a name here only together with the code it gates and an ADR 0034 style plan. Nothing is gated yet.
static const char *const kNames[] = {
    "obs_hash",       // observer: hash Lua chunks (read only)
    "slot_probe",     // read the slot table for slot 1 (read only)
    "warp_puppet",    // D3: Warp the second body (state changing)
    "copy_parts",     // D4: copy-parts Lua call for instance 1 (state changing)
    "bit13",          // D4: set the instance-active mode through the engine setter (state changing)
};
static const int kCount = (int)(sizeof kNames / sizeof kNames[0]);

enum State : uint8_t { OFF = 0, ON = 1, ONCE = 2 };

struct Table {
    State st[sizeof kNames / sizeof kNames[0]];
    bool killed;          // "all=off" seen: nothing runs
    int rejected;         // unknown names or bad values seen so far
    uint32_t changes;     // number of accepted state changes (for the status file)
};

static inline void reset(Table &t) { for (int i = 0; i < kCount; i++) t.st[i] = OFF; t.killed = false; t.rejected = 0; t.changes = 0; }

static inline int indexOf(const char *name, size_t n) {
    for (int i = 0; i < kCount; i++) if (strlen(kNames[i]) == n && memcmp(kNames[i], name, n) == 0) return i;
    return -1;
}

// one line: `name=value`. Spaces around are allowed; `;` or `#` starts a comment. Returns 1 accepted, 0 ignored (blank/comment), -1 rejected.
// values: 1/on = ON, 0/off = OFF, once = ONCE (ON for one consume). `all` accepts off (kill) and on (lift the kill) only.
static inline int applyLine(Table &t, const char *s, size_t len) {
    size_t a = 0, b = len;
    while (a < b && (s[a] == ' ' || s[a] == '\t' || s[a] == '\r')) a++;
    while (b > a && (s[b - 1] == ' ' || s[b - 1] == '\t' || s[b - 1] == '\r')) b--;
    if (a == b || s[a] == ';' || s[a] == '#' || s[a] == '[') return 0;
    size_t eq = a; while (eq < b && s[eq] != '=') eq++;
    if (eq == b) { t.rejected++; return -1; }
    size_t ne = eq; while (ne > a && (s[ne - 1] == ' ' || s[ne - 1] == '\t')) ne--;
    size_t vs = eq + 1; while (vs < b && (s[vs] == ' ' || s[vs] == '\t')) vs++;
    size_t vn = b - vs;
    int val = -1;
    if ((vn == 1 && s[vs] == '1') || (vn == 2 && !memcmp(s + vs, "on", 2))) val = ON;
    else if ((vn == 1 && s[vs] == '0') || (vn == 3 && !memcmp(s + vs, "off", 3))) val = OFF;
    else if (vn == 4 && !memcmp(s + vs, "once", 4)) val = ONCE;
    if (val < 0) { t.rejected++; return -1; }
    size_t nn = ne - a;
    if (nn == 3 && !memcmp(s + a, "all", 3)) {
        if (val == OFF) { t.killed = true; t.changes++; return 1; }
        if (val == ON) { t.killed = false; t.changes++; return 1; }
        t.rejected++; return -1;     // "all=once" makes no sense
    }
    int i = indexOf(s + a, nn);
    if (i < 0) { t.rejected++; return -1; }
    if (t.st[i] != (State)val) t.changes++;
    t.st[i] = (State)val; return 1;
}

// whole text (an ini section body or a trigger file). `sectionOnly` true: read only lines after a `[steps]` header up to the next header.
// Returns the number of rejected lines in this text.
static inline int applyText(Table &t, const char *text, size_t n, bool sectionOnly) {
    int rej0 = t.rejected; bool in = !sectionOnly; size_t i = 0;
    while (i < n) {
        size_t e = i; while (e < n && text[e] != '\n') e++;
        size_t a = i, b = e; while (a < b && (text[a] == ' ' || text[a] == '\t')) a++;
        if (a < b && text[a] == '[') { in = (b - a >= 7 && !memcmp(text + a, "[steps]", 7)) || !sectionOnly; }
        else if (in) applyLine(t, text + i, e - i);
        i = e + 1;
    }
    return t.rejected - rej0;
}

// the question the gated code asks. Unknown names and a killed table answer false. Does not consume.
static inline bool enabled(const Table &t, const char *name) {
    if (t.killed) return false;
    int i = indexOf(name, strlen(name));
    return i >= 0 && t.st[i] != OFF;
}
// the question a one-shot step asks: true once for ONCE (then the step goes OFF), true every time for ON.
static inline bool consume(Table &t, const char *name) {
    if (t.killed) return false;
    int i = indexOf(name, strlen(name));
    if (i < 0 || t.st[i] == OFF) return false;
    if (t.st[i] == ONCE) { t.st[i] = OFF; t.changes++; }
    return true;
}

// log line for a change summary (names and states only)
static inline int formatSummary(const Table &t, char *out, size_t cap) {
    int n = snprintf(out, cap, "steps:%s", t.killed ? " KILLED (all=off)" : "");
    for (int i = 0; i < kCount && n >= 0 && (size_t)n < cap; i++) n += snprintf(out + n, cap - (size_t)n, " %s=%s", kNames[i], t.st[i] == OFF ? "off" : t.st[i] == ON ? "on" : "once");
    if (n >= 0 && (size_t)n < cap) n += snprintf(out + n, cap - (size_t)n, " rejected=%d", t.rejected);
    return n;
}

// status for tools (written by the caller to a temp file, then renamed). Plain JSON, names and numbers only.
static inline int formatStatusJson(const Table &t, uint32_t tick, char *out, size_t cap) {
    int n = snprintf(out, cap, "{\"v\":1,\"tick\":%u,\"killed\":%s,\"rejected\":%d,\"changes\":%u,\"steps\":{", (unsigned)tick, t.killed ? "true" : "false", t.rejected, (unsigned)t.changes);
    for (int i = 0; i < kCount && n >= 0 && (size_t)n < cap; i++) n += snprintf(out + n, cap - (size_t)n, "%s\"%s\":\"%s\"", i ? "," : "", kNames[i], t.st[i] == OFF ? "off" : t.st[i] == ON ? "on" : "once");
    if (n >= 0 && (size_t)n < cap) n += snprintf(out + n, cap - (size_t)n, "}}\n");
    return n;
}

}  // namespace jostep
