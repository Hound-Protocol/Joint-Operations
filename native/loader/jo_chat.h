// Partner chat (0.8.0, Probe 6-2C): T opens it while the game is in front and the HUD is shown, Esc closes it (the text
// you were writing stays; Esc again within half a second clears it), Enter sends and closes. While it is open, the
// keys you press go to the chat and not to the game: a low-level keyboard hook of our own keeps key presses from the
// game (key releases always pass, so nothing sticks). Alt+Tab, Alt+F4 and the Windows key still work. The mouse wheel
// scrolls the last 50 messages while it is open. Up recalls your last message, Ctrl+V pastes.
// Messages travel over the link (jo_link.h, channel 10, reliable), at most 120 characters, one every 2 s. A message
// the partner's loader does not confirm within 5 s shows NOT DELIVERED. Chat text is never written to the log, only
// counts. [chat] enabled=0 in jointops.ini switches it off. Nothing in the game's memory is read or changed for this.
// 6-2D: T is also polled every 30 ms (like F10) and the log says why it was ignored. Known: on Proton the hook cannot keep keys
// from the game (it reads raw input), so Snake keeps moving while you type; not fixed yet (it needs a change to what the game receives).
// Written from scratch (HP-POL-003).
#pragma once
#include <string>

static const int CHAT_MAX_CHARS = 120, CHAT_HIST = 50;
struct ChatState {
    bool on = true, open = false; std::string draft; size_t caret = 0;
    HudChatMsg hist[CHAT_HIST]; ULONGLONG at[CHAT_HIST] = {}, sentAt[CHAT_HIST] = {}; uint32_t seq[CHAT_HIST] = {}; int n = 0;
    int scroll = 0, unread = 0; std::string lastSent; uint32_t nextSeq = 1;
    ULONGLONG lastSendAt = 0, escAt = 0, typingSentAt = 0, partnerTypingAt = 0, hintAt = 0, connectedAt = 0; char hint[40] = "";
    char partnerName[24] = ""; bool joinedShown = false, wasConnected = false; int lastDraftLen = -1;
    volatile bool wantSend = false, wantPaste = false;
    long sent = 0, recv = 0, failed = 0, opened = 0, polled = 0;
};
static ChatState g_chat; static CRITICAL_SECTION g_chatLock;   // created in DllMain (0.8.1: the HUD starts before the chat)
static volatile LONG g_chatReady = 0;   // set once chatStart has run: until then the HUD shows no chat
static volatile LONG g_chatHookEvents = 0;   // 6-2D: key events the hook has seen (to tell a dead hook from a closed chat)
static BYTE g_chatKeys[256];   // the keyboard state as the hook sees it (Shift, Ctrl, AltGr), for turning keys into letters

// UTF-8 helpers: whole characters only
static size_t chatPrev(const std::string &s, size_t i) { if (!i) return 0; do i--; while (i > 0 && ((unsigned char)s[i] & 0xC0) == 0x80); return i; }
static size_t chatNext(const std::string &s, size_t i) { if (i >= s.size()) return s.size(); do i++; while (i < s.size() && ((unsigned char)s[i] & 0xC0) == 0x80); return i; }
static int chatChars(const std::string &s) { int n = 0; for (unsigned char c : s) if ((c & 0xC0) != 0x80) n++; return n; }
// Control characters out, broken UTF-8 out, at most CHAT_MAX_CHARS characters
static std::string chatClean(const char *in, int maxChars = CHAT_MAX_CHARS) {
    std::string o; int chars = 0; const unsigned char *p = (const unsigned char *)in;
    while (*p && chars < maxChars) {
        int len = *p < 0x80 ? 1 : (*p & 0xE0) == 0xC0 ? 2 : (*p & 0xF0) == 0xE0 ? 3 : (*p & 0xF8) == 0xF0 ? 4 : 0;
        if (!len) { p++; continue; }
        bool ok = true; for (int k = 1; k < len; k++) if ((p[k] & 0xC0) != 0x80) ok = false;
        if (!ok) { p++; continue; }
        if (len == 1 && (*p < 0x20 || *p == 0x7f)) { if (*p == '\t' || *p == '\n' || *p == '\r') { o += ' '; chars++; } p++; continue; }
        o.append((const char *)p, len); p += len; chars++;
    }
    return o;
}
static void chatAddLocked(const char *who, const char *txt, bool mine, bool system, int status, uint32_t sq) {
    if (g_chat.n == CHAT_HIST) {
        memmove(&g_chat.hist[0], &g_chat.hist[1], sizeof g_chat.hist[0] * (CHAT_HIST - 1)); memmove(&g_chat.at[0], &g_chat.at[1], sizeof g_chat.at[0] * (CHAT_HIST - 1));
        memmove(&g_chat.sentAt[0], &g_chat.sentAt[1], sizeof g_chat.sentAt[0] * (CHAT_HIST - 1)); memmove(&g_chat.seq[0], &g_chat.seq[1], sizeof g_chat.seq[0] * (CHAT_HIST - 1));
        g_chat.n--;
    }
    HudChatMsg &m = g_chat.hist[g_chat.n]; m = HudChatMsg();
    snprintf(m.who, sizeof m.who, "%s", who); snprintf(m.txt, sizeof m.txt, "%s", txt); m.mine = mine; m.system = system; m.status = status;
    g_chat.at[g_chat.n] = g_chat.sentAt[g_chat.n] = GetTickCount64(); g_chat.seq[g_chat.n] = sq; g_chat.n++;
    if (g_chat.open && g_chat.scroll) g_chat.scroll++;   // reading back: the view stays where it is
}
static void chatSystem(const char *fmt, ...) {
    char b[160]; va_list ap; va_start(ap, fmt); vsnprintf(b, sizeof b, fmt, ap); va_end(ap);
    EnterCriticalSection(&g_chatLock); chatAddLocked("", b, false, true, 0, 0); LeaveCriticalSection(&g_chatLock);
}
static const char *chatPartner() { return g_chat.partnerName[0] ? g_chat.partnerName : "PARTNER"; }

// From the link's thread: a message, a confirmation, typing, or the partner's name
static void chatIn(char type, uint32 sq, const char *text) {
    if (!g_chat.on) return;
    if (type == 'C') {
        std::string t = chatClean(text); if (t.empty()) return;
        EnterCriticalSection(&g_chatLock);
        chatAddLocked(chatPartner(), t.c_str(), false, false, 0, sq); g_chat.recv++; g_chat.partnerTypingAt = 0;
        if (!g_chat.open) g_chat.unread++;
        LeaveCriticalSection(&g_chatLock);
        g_link.sendChat('A', sq, nullptr);
        if (g_ovSound) PlaySoundW((LPCWSTR)jo_snd_step, nullptr, SND_MEMORY | SND_ASYNC | SND_NODEFAULT);
    } else if (type == 'A') {
        EnterCriticalSection(&g_chatLock);
        for (int i = g_chat.n - 1; i >= 0; i--) if (g_chat.hist[i].mine && g_chat.seq[i] == sq) { g_chat.hist[i].status = 0; break; }
        LeaveCriticalSection(&g_chatLock);
    } else if (type == 'T') {
        g_chat.partnerTypingAt = GetTickCount64();
    } else if (type == 'N') {
        std::string nm = chatClean(text, 16); if (nm.empty()) return;
        EnterCriticalSection(&g_chatLock);
        snprintf(g_chat.partnerName, sizeof g_chat.partnerName, "%s", nm.c_str());
        if (!g_chat.joinedShown) { g_chat.joinedShown = true; chatAddLocked("", (std::string(nm) + " joined").c_str(), false, true, 0, 0); }
        LeaveCriticalSection(&g_chatLock);
    }
}

// ---- the keys ----
static void chatInsert(const std::string &u) {
    std::string t = chatClean(u.c_str(), CHAT_MAX_CHARS - chatChars(g_chat.draft));
    g_chat.draft.insert(g_chat.caret, t); g_chat.caret += t.size();
}
static bool chatFront() { DWORD pid = 0; GetWindowThreadProcessId(GetForegroundWindow(), &pid); return pid == GetCurrentProcessId(); }
static bool chatAllowed() { return g_chat.on && g_ovShow && !g_hudHidden && chatFront(); }
static LRESULT CALLBACK chatKeyHook(int code, WPARAM w, LPARAM l) {
    if (code != HC_ACTION) return CallNextHookEx(nullptr, code, w, l);
    const KBDLLHOOKSTRUCT *k = (const KBDLLHOOKSTRUCT *)l; DWORD vk = k->vkCode;
    InterlockedIncrement(&g_chatHookEvents);
    bool down = w == WM_KEYDOWN || w == WM_SYSKEYDOWN, injected = (k->flags & LLKHF_INJECTED) != 0;
    if (vk < 256) g_chatKeys[vk] = down ? 0x80 : 0;
    if (vk == VK_LSHIFT || vk == VK_RSHIFT) g_chatKeys[VK_SHIFT] = (g_chatKeys[VK_LSHIFT] | g_chatKeys[VK_RSHIFT]);
    if (vk == VK_LCONTROL || vk == VK_RCONTROL) g_chatKeys[VK_CONTROL] = (g_chatKeys[VK_LCONTROL] | g_chatKeys[VK_RCONTROL]);
    if (vk == VK_LMENU || vk == VK_RMENU) g_chatKeys[VK_MENU] = (g_chatKeys[VK_LMENU] | g_chatKeys[VK_RMENU]);
    if (!down || injected) return CallNextHookEx(nullptr, code, w, l);   // releases always reach the game
    ULONGLONG now = GetTickCount64();
    bool ctrl = g_chatKeys[VK_CONTROL] != 0, lalt = g_chatKeys[VK_LMENU] != 0;
    if (!g_chat.open) {
        if (!chatAllowed()) return CallNextHookEx(nullptr, code, w, l);
        if (vk == 'T' && !ctrl && !lalt && !g_chatKeys[VK_RMENU]) {
            EnterCriticalSection(&g_chatLock); g_chat.open = true; g_chat.scroll = 0; g_chat.unread = 0; g_chat.opened++; LeaveCriticalSection(&g_chatLock);
            return 1;
        }
        if (vk == VK_ESCAPE && g_chat.escAt && now - g_chat.escAt < 500) {   // Esc twice: the text you were writing goes
            EnterCriticalSection(&g_chatLock); g_chat.draft.clear(); g_chat.caret = 0; g_chat.escAt = 0; LeaveCriticalSection(&g_chatLock);
            return 1;
        }
        return CallNextHookEx(nullptr, code, w, l);
    }
    // open: Windows' own combinations still work
    if (vk == VK_LWIN || vk == VK_RWIN || (lalt && (vk == VK_TAB || vk == VK_F4)) || (ctrl && lalt && vk == VK_DELETE)) return CallNextHookEx(nullptr, code, w, l);
    EnterCriticalSection(&g_chatLock);
    std::string &d = g_chat.draft; size_t &c = g_chat.caret;
    switch (vk) {
    case VK_ESCAPE: g_chat.open = false; g_chat.escAt = now; break;
    case VK_RETURN: g_chat.wantSend = true; break;
    case VK_BACK: if (c) { size_t p = chatPrev(d, c); if (ctrl) { while (p && d[p - 1] == ' ') p = chatPrev(d, p); while (p && d[p - 1] != ' ') p = chatPrev(d, p); } d.erase(p, c - p); c = p; } break;
    case VK_DELETE: if (c < d.size()) d.erase(c, chatNext(d, c) - c); break;
    case VK_LEFT: c = chatPrev(d, c); break;
    case VK_RIGHT: c = chatNext(d, c); break;
    case VK_HOME: c = 0; break;
    case VK_END: c = d.size(); break;
    case VK_UP: if (!g_chat.lastSent.empty()) { d = g_chat.lastSent; c = d.size(); } break;
    case VK_DOWN: if (d == g_chat.lastSent) { d.clear(); c = 0; } break;
    case VK_PRIOR: g_chat.scroll += 4; break;
    case VK_NEXT: g_chat.scroll = g_chat.scroll > 4 ? g_chat.scroll - 4 : 0; break;
    default:
        if (ctrl && !g_chatKeys[VK_RMENU] && vk == 'V') { g_chat.wantPaste = true; break; }
        if (ctrl && !g_chatKeys[VK_RMENU]) break;
        {
            BYTE ks[256]; memcpy(ks, g_chatKeys, 256);
            if (GetKeyState(VK_CAPITAL) & 1) ks[VK_CAPITAL] = 1;
            if (g_chatKeys[VK_RMENU]) { ks[VK_CONTROL] = 0x80; ks[VK_MENU] = 0x80; }   // AltGr
            HKL hkl = GetKeyboardLayout(GetWindowThreadProcessId(GetForegroundWindow(), nullptr));
            wchar_t wb[8]; int r = ToUnicodeEx(vk, k->scanCode, ks, wb, 8, 4, hkl);
            if (r > 0) { char u[32]; int un = WideCharToMultiByte(CP_UTF8, 0, wb, r, u, sizeof u - 1, nullptr, nullptr); if (un > 0) { u[un] = 0; chatInsert(u); } }
        }
    }
    LeaveCriticalSection(&g_chatLock);
    return 1;   // the game does not see keys typed into the chat
}
static LRESULT CALLBACK chatMouseHook(int code, WPARAM w, LPARAM l) {
    if (code == HC_ACTION && w == WM_MOUSEWHEEL && g_chat.open && chatFront()) {
        short delta = (short)HIWORD(((const MSLLHOOKSTRUCT *)l)->mouseData);
        EnterCriticalSection(&g_chatLock); g_chat.scroll += delta > 0 ? 2 : -2; if (g_chat.scroll < 0) g_chat.scroll = 0; LeaveCriticalSection(&g_chatLock);
        return 1;
    }
    return CallNextHookEx(nullptr, code, w, l);
}
// 6-2D: test run 18, SHAK: T did not open the chat in the game, only while the Steam overlay (Shift+Tab) was up, although the
// game was in front and his F10 marker (which polls the key) worked. So the thread now also polls T every 30 ms, like F10,
// and logs why when T is ignored (which condition failed, and the name of the program in front: no window titles).
static void chatWhyNot(ULONGLONG now) {
    static ULONGLONG lastLog = 0; if (now - lastLog < 10000) return; lastLog = now;
    DWORD pid = 0; HWND fg = GetForegroundWindow(); if (fg) GetWindowThreadProcessId(fg, &pid);
    wchar_t exe[MAX_PATH] = L"?"; DWORD n = MAX_PATH;
    if (pid) { HANDLE h = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid); if (h) { if (!QueryFullProcessImageNameW(h, 0, exe, &n)) wcscpy(exe, L"?"); CloseHandle(h); } }
    const wchar_t *b = wcsrchr(exe, L'\\'); b = b ? b + 1 : exe;
    logf("chat: T pressed but the chat did not open: %s%s%s%s; in front: %ls (pid %lu, the game is %lu); key hook events so far %ld",
         g_chat.on ? "" : "chat off; ", g_ovShow ? "" : "overlay off; ", g_hudHidden ? "HUD hidden; " : "", chatFront() ? "game in front" : "game NOT in front", b, pid, GetCurrentProcessId(), (long)g_chatHookEvents);
}
static void chatPollT(ULONGLONG now) {
    static bool tWas = false; bool t = (GetAsyncKeyState('T') & 0x8000) != 0;
    bool edge = t && !tWas; tWas = t; if (!edge || g_chat.open) return;
    if ((GetAsyncKeyState(VK_CONTROL) & 0x8000) || (GetAsyncKeyState(VK_MENU) & 0x8000)) return;
    if (!chatAllowed()) { chatWhyNot(now); return; }
    EnterCriticalSection(&g_chatLock); g_chat.open = true; g_chat.scroll = 0; g_chat.unread = 0; g_chat.opened++; g_chat.polled++; LeaveCriticalSection(&g_chatLock);
    static int shown = 0; if (shown++ < 3) logf("chat: opened by polling T (the key hook had not): key hook events so far %ld", (long)g_chatHookEvents);
}
static void chatHint(const char *h) { snprintf(g_chat.hint, sizeof g_chat.hint, "%s", h); g_chat.hintAt = GetTickCount64(); }

// ---- the chat's own thread: the hooks live here (they need a thread that keeps reading its messages) ----
static DWORD WINAPI chatThread(LPVOID) {
    HHOOK kh = SetWindowsHookExW(WH_KEYBOARD_LL, chatKeyHook, g_self, 0), mh = SetWindowsHookExW(WH_MOUSE_LL, chatMouseHook, g_self, 0);
    logf("chat: %s (T opens it, Esc closes it)%s", kh ? "on" : "keyboard hook refused: chat cannot take keys", g_link.myName[0] ? "" : "; your Steam name is not known yet");
    if (!mh) logf("chat: mouse hook refused: no wheel scrolling");
    for (;;) {
        MSG msg; while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) { TranslateMessage(&msg); DispatchMessageW(&msg); }
        ULONGLONG now = GetTickCount64(); bool conn = g_link.state == JL_CONNECTED;
        // joined and left
        if (conn && !g_chat.wasConnected) { g_chat.connectedAt = now; g_link.sendChat('N', 0, g_link.myName[0] ? g_link.myName : "PARTNER"); }
        if (conn && !g_chat.joinedShown && now - g_chat.connectedAt > 3000) { g_chat.joinedShown = true; chatSystem("%s joined", chatPartner()); }
        if (!conn && g_chat.wasConnected) { if (g_chat.joinedShown) chatSystem("%s left", chatPartner()); g_chat.joinedShown = false; }
        g_chat.wasConnected = conn;
        // the game left the front: close the chat (keys go back to the game)
        if (g_chat.open && (!chatFront() || g_hudHidden || !g_ovShow)) { EnterCriticalSection(&g_chatLock); g_chat.open = false; LeaveCriticalSection(&g_chatLock); }
        // paste (the clipboard is read here, never inside the hook)
        if (g_chat.wantPaste) {
            g_chat.wantPaste = false; std::string u;
            if (OpenClipboard(nullptr)) {
                HANDLE h = GetClipboardData(CF_UNICODETEXT);
                if (h) { const wchar_t *wt = (const wchar_t *)GlobalLock(h); if (wt) { int n = WideCharToMultiByte(CP_UTF8, 0, wt, -1, nullptr, 0, nullptr, nullptr); if (n > 1 && n < 8192) { u.resize(n); WideCharToMultiByte(CP_UTF8, 0, wt, -1, &u[0], n, nullptr, nullptr); u.resize(n - 1); } GlobalUnlock(h); } }
                CloseClipboard();
            }
            if (!u.empty()) { EnterCriticalSection(&g_chatLock); chatInsert(u); LeaveCriticalSection(&g_chatLock); }
        }
        // send
        if (g_chat.wantSend) {
            g_chat.wantSend = false;
            EnterCriticalSection(&g_chatLock);
            std::string t = g_chat.draft; while (!t.empty() && t.back() == ' ') t.pop_back(); size_t f = t.find_first_not_of(' '); t = f == std::string::npos ? "" : t.substr(f);
            if (t.empty()) g_chat.open = false;                                   // Enter on an empty line just closes
            else if (!conn) chatHint("NOT LINKED \xC2\xB7 F9 TO LINK");
            else if (now - g_chat.lastSendAt < 2000) chatHint("ONE MESSAGE EVERY 2 S");
            else {
                uint32_t sq = g_chat.nextSeq++;
                chatAddLocked("YOU", t.c_str(), true, false, 1, sq); g_chat.lastSendAt = now; g_chat.lastSent = t; g_chat.sent++;
                g_chat.draft.clear(); g_chat.caret = 0; g_chat.open = false; g_chat.scroll = 0;
                LeaveCriticalSection(&g_chatLock);
                bool ok = g_link.sendChat('C', sq, t.c_str());
                EnterCriticalSection(&g_chatLock);
                if (!ok) for (int i = g_chat.n - 1; i >= 0; i--) if (g_chat.hist[i].mine && g_chat.seq[i] == sq) { g_chat.hist[i].status = 2; g_chat.failed++; break; }
            }
            LeaveCriticalSection(&g_chatLock);
        }
        // not confirmed in 5 s: not delivered
        EnterCriticalSection(&g_chatLock);
        for (int i = 0; i < g_chat.n; i++) if (g_chat.hist[i].mine && g_chat.hist[i].status == 1 && now - g_chat.sentAt[i] > 5000) { g_chat.hist[i].status = 2; g_chat.failed++; }
        bool typing = g_chat.open && !g_chat.draft.empty() && (int)g_chat.draft.size() != g_chat.lastDraftLen;
        g_chat.lastDraftLen = (int)g_chat.draft.size();
        if (g_chat.hint[0] && now - g_chat.hintAt > 3000) g_chat.hint[0] = 0;
        LeaveCriticalSection(&g_chatLock);
        if (typing && conn && now - g_chat.typingSentAt > 1000) { g_chat.typingSentAt = now; g_link.sendChat('T', 0, nullptr); }
        chatPollT(now);
        MsgWaitForMultipleObjects(0, nullptr, FALSE, 30, QS_ALLINPUT);
    }
}
static void chatStart(const wchar_t *ini) {
    g_chat.on = GetPrivateProfileIntW(L"chat", L"enabled", 1, ini) != 0;
    if (!g_chat.on) { logf("chat: off ([chat] enabled=0)"); return; }
    g_link.chatIn = chatIn;
    if (g_link.keepMs < 4ULL * 3600 * 1000) g_link.keepMs = 4ULL * 3600 * 1000;   // a link stays open for chat, up to 4 hours
    HANDLE t = CreateThread(nullptr, 0, chatThread, nullptr, 0, nullptr); if (t) CloseHandle(t);
    InterlockedExchange(&g_chatReady, 1);
}
static void chatCounts() { if (g_chat.on && g_chatReady) logf("chat: sent %ld, received %ld, not delivered %ld, opened %ld times, %ld by polling, key hook events %ld (text is not logged)", g_chat.sent, g_chat.recv, g_chat.failed, g_chat.opened, g_chat.polled, (long)g_chatHookEvents); }

// What the chat panel shows now (overlay thread)
static void chatView(HudChat &ch, HudChatMsg *buf, ULONGLONG now) {
    EnterCriticalSection(&g_chatLock);
    uint64_t ids[2] = { g_link.me, g_link.partner }; int nid = g_link.partner ? 2 : 1;
    for (int i = 0; i < g_chat.n; i++) { buf[i] = g_chat.hist[i]; buf[i].age = (now - g_chat.at[i]) / 1000.f; buf[i].slot = hudPlayerSlot(ids, nid, buf[i].mine ? g_link.me : g_link.partner); }
    ch.msg = buf; ch.n = g_chat.n; ch.open = g_chat.open; ch.scroll = g_chat.scroll; ch.unread = g_chat.unread;
    snprintf(ch.input, sizeof ch.input, "%s", g_chat.draft.c_str()); ch.caret = (int)(g_chat.caret < g_chat.draft.size() ? g_chat.caret : g_chat.draft.size());
    ch.caretOn = (now / 530) % 2 == 0; snprintf(ch.hint, sizeof ch.hint, "%s", g_chat.hint);
    if (g_chat.partnerTypingAt && now - g_chat.partnerTypingAt < 3000) snprintf(ch.typing, sizeof ch.typing, "%.16s is typing\xE2\x80\xA6", chatPartner()); else ch.typing[0] = 0;
    LeaveCriticalSection(&g_chatLock);
    int st = g_link.state;
    if (st == JL_CONNECTED) { snprintf(ch.status, sizeof ch.status, "%.16s \xC2\xB7 %d MS", chatPartner(), g_link.pingAvg()); ch.statusTone = HT_GREEN; }
    else if (g_link.running()) { snprintf(ch.status, sizeof ch.status, "LINKING\xE2\x80\xA6"); ch.statusTone = HT_AMBER; }
    else { snprintf(ch.status, sizeof ch.status, "NOT LINKED \xC2\xB7 F9"); ch.statusTone = HT_RED; }
}
