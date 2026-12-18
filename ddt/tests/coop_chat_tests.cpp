// SPDX-License-Identifier: GPL-3.0-only
// Copyright (c) 2026 Hound Protocol
#include "mgscoop/coop_chat.hpp"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

namespace {
unsigned checks = 0;
void Check(bool value, const char* what) {
    ++checks;
    if (!value) { std::fprintf(stderr, "failed check %u: %s\n", checks, what); std::exit(1); }
}
using namespace mgscoop::coop_chat;

void Type(Chat& c, const char* text, std::uint64_t now) { for (const char* p = text; *p; ++p) c.AddChar(*p, now); }
// Delivers every packet of `from`'s outbox to `to`, as the driver and the reliable channel would.
unsigned Pump(Chat& from, Chat& to, std::uint64_t now) {
    unsigned n = 0; Packet p;
    while (from.PeekOutgoing(p)) { to.OnReceive(p.bytes, p.size, now); from.PopOutgoing(); ++n; }
    return n;
}
unsigned Drop(Chat& from) { unsigned n = 0; Packet p; while (from.PeekOutgoing(p)) { from.PopOutgoing(); ++n; } return n; }
} // namespace

int main() {
    // --- wire ---
    {
        Packet p; Decoded d;
        Check(Encode(Kind::text, 0x1234, "Hi there", 8, p) && p.size == kHeader + 8, "encode text");
        Check(p.bytes[0] == 0x54 && p.bytes[1] == 1 && p.bytes[2] == 1 && p.bytes[3] == 0x34 && p.bytes[4] == 0x12 && p.bytes[5] == 8, "header layout");
        Check(IsChatMessage(p.bytes, p.size), "is chat message");
        Check(Decode(p.bytes, p.size, d) && d.kind == Kind::text && d.id == 0x1234 && d.length == 8 && std::strcmp(d.text, "Hi there") == 0, "round trip");
        Check(Encode(Kind::ack, 7, nullptr, 0, p) && p.size == kHeader && Decode(p.bytes, p.size, d) && d.kind == Kind::ack && d.id == 7, "ack round trip");
        Check(Encode(Kind::typing, 0, nullptr, 0, p) && Decode(p.bytes, p.size, d) && d.kind == Kind::typing, "typing round trip");
        Check(!Encode(Kind::text, 1, "", 0, p), "empty text refused");
        Check(!Encode(Kind::ack, 1, "x", 1, p), "ack with text refused");
        const std::string long121(121, 'a');
        Check(!Encode(Kind::text, 1, long121.c_str(), 121, p), "121 chars refused");
        const std::string long120(120, 'a');
        Check(Encode(Kind::text, 1, long120.c_str(), 120, p) && p.size == kMaxWire && kMaxWire <= 128, "120 chars fit the channel-2 buffer");
        Check(!Encode(Kind::text, 1, "a\nb", 3, p), "control character refused");
        // Bad bytes are refused, not trusted.
        Encode(Kind::text, 1, "ok", 2, p);
        std::uint8_t b[kMaxWire]; std::memcpy(b, p.bytes, p.size);
        Check(!Decode(b, p.size - 1, d), "short packet");
        Check(!Decode(b, p.size + 1, d), "long packet");
        b[1] = 2; Check(!Decode(b, p.size, d), "unknown version"); b[1] = 1;
        b[2] = 9; Check(!Decode(b, p.size, d), "unknown kind"); b[2] = 1;
        b[5] = 121; Check(!Decode(b, p.size, d), "length over the limit"); b[5] = 2;
        b[6] = 0x07; Check(!Decode(b, p.size, d), "control byte inside"); b[6] = 'o';
        b[0] = 0x47; Check(!IsChatMessage(b, p.size), "another channel-2 magic is not chat"); b[0] = 0x54;
        Check(!IsChatMessage(nullptr, 0) && !IsChatMessage(b, 3), "tiny input");
        Check(Decode(b, p.size, d) && std::strcmp(d.text, "ok") == 0, "restored packet decodes");
    }
    // --- Clean ---
    {
        char out[kMaxChars + 1];
        Check(Clean("  hello   world \n", out, sizeof(out)) == 11 && std::strcmp(out, "hello world") == 0, "trim and collapse");
        Check(Clean("a\x01" "b\xC3\xA9" "c", out, sizeof(out)) == 3 && std::strcmp(out, "abc") == 0, "drops control and non-ASCII");
        Check(Clean("   ", out, sizeof(out)) == 0 && out[0] == 0, "only blanks");
        const std::string big(300, 'x');
        Check(Clean(big.c_str(), out, sizeof(out)) == 120, "cut at 120");
        char tiny[4];
        Check(Clean("abcdef", tiny, sizeof(tiny)) == 3 && std::strcmp(tiny, "abc") == 0, "small buffer");
        Check(Clean(nullptr, out, sizeof(out)) == 0, "null input");
    }
    // --- draft, rules ---
    {
        Chat a, b;
        Check(!a.Open(0), "cannot open when not linked");
        a.SetLinked(true, 0); b.SetLinked(true, 0);
        Check(a.Open(0) && a.IsOpen(), "opens when linked");
        Type(a, "  Hi  ", 1000);
        View v; a.Snapshot(1000, v);
        Check(std::strcmp(v.draft, "Hi ") == 0 || std::strcmp(v.draft, "Hi") == 0, "leading blanks dropped, blank runs collapsed");
        Check(a.Backspace(1000), "backspace");
        const std::string many(200, 'z');
        a.CloseAndClear(); a.Open(0); Type(a, many.c_str(), 1000);
        a.Snapshot(1000, v);
        Check(v.draft_length == 120, "draft stops at 120");
        Check(!a.AddChar('\n', 1000) && !a.AddChar('\x7f', 1000), "non-printable ignored");
        a.CloseAndClear(); a.Open(0);
        Check(a.SubmitDraft(5000) == Submit::empty && a.IsOpen(), "empty draft: nothing sent, chat stays open");
        Drop(a);
        Type(a, "Where are you?", 6000);
        Drop(a);  // typing announcements
        Check(a.SubmitDraft(6000) == Submit::sent && !a.IsOpen(), "send closes the chat");
        a.Snapshot(6000, v);
        Check(v.shown == 1 && v.rows[0].who == Who::me && v.rows[0].state == State::pending && std::strcmp(v.rows[0].text, "Where are you?") == 0, "own message is pending");
        Check(v.draft_length == 0, "draft cleared after send");
        // rate limit: 2 s
        a.Open(0); Type(a, "again", 6500);
        Check(a.SubmitDraft(7000) == Submit::wait, "second message inside 2 s waits");
        a.Snapshot(7000, v);
        Check(std::strcmp(v.hint, "WAIT 1 S") == 0, "hint says WAIT 1 S");
        a.Snapshot(6001, v);
        Check(std::strcmp(v.hint, "WAIT 2 S") == 0, "hint says WAIT 2 S right after a send");
        Check(a.IsOpen() && v.draft_length == 5, "a refused send keeps chat open and the draft");
        Drop(a);
        Check(a.SubmitDraft(8000) == Submit::sent, "allowed after 2 s");
        // delivery
        Check(Pump(a, b, 8100) >= 1, "driver carries the packets");
        View vb; b.Snapshot(8100, vb);
        Check(vb.shown == 1 && vb.rows[0].who == Who::partner && std::strcmp(vb.rows[0].text, "again") == 0, "partner receives text");
        Check(vb.unread == 1, "unread counts while closed");
        Check(Pump(b, a, 8200) == 1, "receiver answers with an ack");
        a.Snapshot(8200, v);
        Check(v.shown == 2 && v.rows[1].state == State::delivered, "ack marks the message delivered");
        Check(v.rows[0].state == State::pending, "the first message (never carried) is still pending");
        a.Tick(6000 + 4999); a.Snapshot(6000 + 4999, v);
        Check(v.rows[0].state == State::pending, "not failed before 5 s");
        a.Tick(6000 + 5000); a.Snapshot(6000 + 5000, v);
        Check(v.rows[0].state == State::failed, "NOT DELIVERED after 5 s");
        b.Open(0); b.Snapshot(8300, vb);
        Check(vb.unread == 0, "opening clears unread");
    }
    // --- typing line ---
    {
        Chat a, b;
        a.SetLinked(true, 0); b.SetLinked(true, 0); a.Open(0);
        Type(a, "ab", 1000);
        Check(Pump(a, b, 1000) == 1, "typing is announced once per 2 s");
        View v; b.Snapshot(1500, v);
        Check(v.partner_typing, "partner is typing");
        b.Snapshot(1000 + kTypingMs, v);
        Check(!v.partner_typing, "typing line expires");
        Type(a, "cd", 1500);
        Check(Drop(a) == 0, "no second typing packet inside 2 s");
        Type(a, "ef", 3100);
        Check(Drop(a) == 1, "typing again after 2 s");
        // a message from the partner ends the typing line
        Chat c, d; c.SetLinked(true, 0); d.SetLinked(true, 0); c.Open(0); Type(c, "x", 100); Pump(c, d, 100);
        c.SubmitDraft(200); Pump(c, d, 210);
        d.Snapshot(220, v);
        Check(!v.partner_typing, "a message ends the typing line");
    }
    // --- hostile or broken input ---
    {
        Chat b; b.SetLinked(true, 0);
        const std::uint8_t junk[] = {0x54, 1, 1, 0, 0, 3, 'a', 'b'};
        b.OnReceive(junk, sizeof(junk), 10);
        Check(b.rejected_bad() == 1, "bad packet counted");
        View v; b.Snapshot(10, v);
        Check(v.shown == 0, "bad packet adds nothing");
        // flood: only kRateWindow texts per 5 s
        Chat a; a.SetLinked(true, 0);
        for (unsigned i = 0; i < 20; ++i) { Packet p; Encode(Kind::text, static_cast<std::uint16_t>(i + 1), "spam", 4, p); b.OnReceive(p.bytes, p.size, 1000 + i); }
        b.Snapshot(1100, v);
        Check(v.total == kRateWindow && b.rejected_flood() == 20 - kRateWindow, "flood is dropped");
        Packet p; Encode(Kind::text, 99, "later", 5, p);
        b.OnReceive(p.bytes, p.size, 1000 + kRateWindowMs + 1);
        b.Snapshot(7000, v);
        Check(v.total == kRateWindow + 1, "a new window accepts again");
        // an ack for an unknown id changes nothing
        Encode(Kind::ack, 4242, nullptr, 0, p); b.OnReceive(p.bytes, p.size, 7001);
        Check(b.rejected_bad() == 1, "unknown ack is ignored, not an error");
        // the store keeps only the newest kStore
        Chat c; c.SetLinked(true, 0);
        for (unsigned i = 0; i < kStore + 10; ++i) c.AddSystem("n", i);
        c.Snapshot(1000, v);
        Check(v.total == kStore, "store capped");
        // a full outbox refuses a send instead of losing it
        Chat f; f.SetLinked(true, 0); f.Open(0);
        for (unsigned i = 0; i < kOutbox; ++i) { Packet q; Encode(Kind::text, static_cast<std::uint16_t>(i + 1), "m", 1, q); f.OnReceive(q.bytes, q.size, 10000 + i * (kRateWindowMs + 1)); }
        Type(f, "hello", 99999);  // the typing announcement finds the outbox full and is dropped
        Check(f.SubmitDraft(99999) == Submit::outbox_full, "a full outbox refuses the send");
        View fv; f.Snapshot(99999, fv);
        Check(fv.open && fv.draft_length == 5, "a refused send keeps the draft and the chat open");
        Packet first; Check(f.PeekOutgoing(first), "the queued acks are still there");
        f.PopOutgoing();
        Check(f.SubmitDraft(99999) == Submit::sent, "send works once the driver has drained a packet");
    }
    // --- closed view and reset ---
    {
        Chat a; a.SetLinked(true, 0);
        for (unsigned i = 0; i < 7; ++i) a.AddSystem("m", 1000 * i);
        View v; a.Snapshot(6000, v);
        Check(v.live_closed == kClosedRows, "closed chat shows at most 5 rows");
        a.Snapshot(6000 + kLiveMs, v);
        Check(v.live_closed <= 1, "old rows are not live");
        a.Snapshot(1000000, v);
        Check(v.live_closed == 0, "nothing is live after a long time");
        a.Reset(); a.Snapshot(0, v);
        Check(!v.linked && v.total == 0 && !v.open, "reset clears the chat");
        Check(!a.Open(0), "reset chat is not linked");
        Packet p; Check(!a.PeekOutgoing(p), "reset clears the outbox");
    }
    // --- the link goes stale when the driver stops ticking ---
    {
        Chat a; View v; a.SetLinked(true, 1000); a.Open(1000);
        a.Tick(1000 + kLinkStaleMs); a.Snapshot(1000 + kLinkStaleMs, v);
        Check(v.linked, "still linked at the stale limit");
        a.SetLinked(true, 2000); a.Tick(2000 + kLinkStaleMs); a.Snapshot(2000 + kLinkStaleMs, v);
        Check(v.linked, "a driver tick keeps the link");
        a.Tick(2000 + kLinkStaleMs + 1); a.Snapshot(2000 + kLinkStaleMs + 1, v);
        Check(!v.linked && v.open, "no driver tick: not linked (an open chat stays open and shows it)");
        Type(a, "hi", 5000);
        Check(a.SubmitDraft(5000) == Submit::not_linked, "sending while not linked is refused");
        Packet p; Check(!a.PeekOutgoing(p), "nothing queued while not linked");
        Check(NowMs() > 0, "clock");
    }
    // --- name ---
    {
        Chat a; char n[17];
        a.SetPartnerName("SHAKNOVA-with-a-very-long-name"); a.PartnerName(n, sizeof(n));
        Check(std::strlen(n) == 16 && std::strncmp(n, "SHAKNOVA-with-a-", 16) == 0, "name cut at 16");
    }
    std::printf("coop_chat_tests: %u checks passed\n", checks);
    return 0;
}
