// SPDX-License-Identifier: GPL-3.0-only
// Copyright (c) 2026 Hound Protocol
#include "mgscoop/coop_chat.hpp"
#include <chrono>
#include <cstring>

namespace mgscoop::coop_chat {
namespace {
bool Printable(char c) noexcept { return c >= 32 && c <= 126; }
void CopyName(char* out, unsigned capacity, const char* in) noexcept {
    if (!capacity) return;
    unsigned n = 0;
    for (; in && in[n] && n + 1 < capacity; ++n) out[n] = Printable(in[n]) ? in[n] : '?';
    out[n] = 0;
}
} // namespace

bool IsChatMessage(const void* bytes, std::size_t size) noexcept {
    const auto* b = static_cast<const std::uint8_t*>(bytes);
    return bytes && size >= kHeader && b[0] == kMagic;
}

bool Encode(Kind kind, std::uint16_t id, const char* text, unsigned length, Packet& out) noexcept {
    if (length > kMaxChars || (length && !text)) return false;
    if (kind != Kind::text && length) return false;
    if (kind == Kind::text && !length) return false;
    for (unsigned i = 0; i < length; ++i) if (!Printable(text[i])) return false;
    out = Packet{};
    out.bytes[0] = kMagic; out.bytes[1] = kVersion; out.bytes[2] = static_cast<std::uint8_t>(kind);
    out.bytes[3] = static_cast<std::uint8_t>(id & 0xFF); out.bytes[4] = static_cast<std::uint8_t>(id >> 8);
    out.bytes[5] = static_cast<std::uint8_t>(length);
    if (length) std::memcpy(out.bytes + kHeader, text, length);
    out.size = kHeader + length;
    return true;
}

bool Decode(const void* bytes, std::size_t size, Decoded& out) noexcept {
    out = Decoded{};
    if (!IsChatMessage(bytes, size)) return false;
    const auto* b = static_cast<const std::uint8_t*>(bytes);
    if (b[1] != kVersion || b[2] < 1 || b[2] > 3) return false;
    const unsigned length = b[5];
    if (length > kMaxChars || size != kHeader + length) return false;
    const Kind kind = static_cast<Kind>(b[2]);
    if ((kind == Kind::text) != (length > 0)) return false;
    for (unsigned i = 0; i < length; ++i) if (!Printable(static_cast<char>(b[kHeader + i]))) return false;
    out.kind = kind;
    out.id = static_cast<std::uint16_t>(b[3] | (b[4] << 8));
    out.length = length;
    if (length) std::memcpy(out.text, b + kHeader, length);
    out.text[length] = 0;
    return true;
}

unsigned Clean(const char* in, char* out, unsigned capacity) noexcept {
    if (!capacity) return 0;
    unsigned n = 0;
    bool pending_space = false;
    const unsigned limit = capacity - 1 < kMaxChars ? capacity - 1 : kMaxChars;
    for (unsigned i = 0; in && in[i] && n < limit; ++i) {
        const char c = in[i];
        if (c == ' ' || c == '\t' || c == '\r' || c == '\n') { pending_space = n > 0; continue; }
        if (!Printable(c)) continue;
        if (pending_space) { if (n + 1 >= limit) break; out[n++] = ' '; pending_space = false; }
        out[n++] = c;
    }
    out[n] = 0;
    return n;
}

void Chat::Reset() noexcept {
    std::lock_guard<std::mutex> g(mu_);
    linked_ = false; open_ = false; draft_[0] = 0; draft_length_ = 0;
    count_ = 0; unread_ = 0; outbox_count_ = 0; partner_typing_until_ms_ = 0;
    sent_any_ = false; typing_sent_any_ = false; window_count_ = 0; partner_name_[0] = 0;
}
void Chat::SetLinked(bool linked, std::uint64_t now_ms) noexcept {
    std::lock_guard<std::mutex> g(mu_);
    if (linked) last_link_ms_ = now_ms;
    linked_ = linked;
    if (!linked) { outbox_count_ = 0; partner_typing_until_ms_ = 0; }
}
bool Chat::Open(std::uint64_t) noexcept {
    std::lock_guard<std::mutex> g(mu_);
    if (!linked_) return false;
    open_ = true; unread_ = 0;
    return true;
}
void Chat::Close() noexcept { std::lock_guard<std::mutex> g(mu_); open_ = false; }
void Chat::CloseAndClear() noexcept { std::lock_guard<std::mutex> g(mu_); open_ = false; draft_[0] = 0; draft_length_ = 0; }
bool Chat::IsOpen() const noexcept { std::lock_guard<std::mutex> g(mu_); return open_; }

void Chat::Queue(Kind kind, std::uint16_t id, const char* text, unsigned length) noexcept {
    if (outbox_count_ >= kOutbox) return;
    if (Encode(kind, id, text, length, outbox_[outbox_count_])) ++outbox_count_;
}

bool Chat::AddChar(char c, std::uint64_t now_ms) noexcept {
    std::lock_guard<std::mutex> g(mu_);
    if (!open_ || !Printable(c) || draft_length_ >= kMaxChars) return false;
    if (c == ' ' && (draft_length_ == 0 || draft_[draft_length_ - 1] == ' ')) return false;
    draft_[draft_length_++] = c; draft_[draft_length_] = 0;
    if (linked_ && (!typing_sent_any_ || now_ms - last_typing_sent_ms_ >= kTypingSendGapMs)) {
        typing_sent_any_ = true; last_typing_sent_ms_ = now_ms;
        Queue(Kind::typing, 0, nullptr, 0);
    }
    return true;
}
bool Chat::Backspace(std::uint64_t) noexcept {
    std::lock_guard<std::mutex> g(mu_);
    if (!open_ || !draft_length_) return false;
    draft_[--draft_length_] = 0;
    return true;
}

void Chat::AddLocked(Who who, State state, std::uint16_t id, const char* text, std::uint64_t now_ms) noexcept {
    if (count_ == kStore) { std::memmove(&store_[0], &store_[1], sizeof(Message) * (kStore - 1)); --count_; }
    Message& m = store_[count_++];
    m = Message{};
    m.who = who; m.state = state; m.id = id; m.born_ms = now_ms;
    unsigned n = 0;
    for (; text && text[n] && n < kMaxChars; ++n) m.text[n] = text[n];
    m.text[n] = 0;
}

Submit Chat::SubmitDraft(std::uint64_t now_ms) noexcept {
    std::lock_guard<std::mutex> g(mu_);
    char clean[kMaxChars + 1]{};
    const unsigned length = Clean(draft_, clean, sizeof(clean));
    if (!length) return Submit::empty;
    if (!linked_) return Submit::not_linked;
    if (sent_any_ && now_ms - last_send_ms_ < kSendGapMs) return Submit::wait;
    if (outbox_count_ >= kOutbox) return Submit::outbox_full;
    std::uint16_t use = next_id_++;
    if (!use) use = next_id_++;  // 0 is never a message id
    Queue(Kind::text, use, clean, length);
    AddLocked(Who::me, State::pending, use, clean, now_ms);
    sent_any_ = true; last_send_ms_ = now_ms;
    draft_[0] = 0; draft_length_ = 0; open_ = false;
    return Submit::sent;
}

void Chat::OnReceive(const void* bytes, std::size_t size, std::uint64_t now_ms) noexcept {
    std::lock_guard<std::mutex> g(mu_);
    Decoded d;
    if (!Decode(bytes, size, d)) { ++rejected_bad_; return; }
    switch (d.kind) {
    case Kind::typing:
        partner_typing_until_ms_ = now_ms + kTypingMs;
        break;
    case Kind::ack:
        for (unsigned i = 0; i < count_; ++i)
            if (store_[i].who == Who::me && store_[i].id == d.id && store_[i].state == State::pending) { store_[i].state = State::delivered; break; }
        break;
    case Kind::text:
        if (!window_count_ || now_ms - window_start_ms_ >= kRateWindowMs) { window_start_ms_ = now_ms; window_count_ = 0; }
        if (window_count_ >= kRateWindow) { ++rejected_flood_; break; }
        ++window_count_;
        AddLocked(Who::partner, State::delivered, d.id, d.text, now_ms);
        partner_typing_until_ms_ = 0;
        if (!open_) ++unread_;
        Queue(Kind::ack, d.id, nullptr, 0);
        break;
    }
}

void Chat::Tick(std::uint64_t now_ms) noexcept {
    std::lock_guard<std::mutex> g(mu_);
    if (linked_ && now_ms - last_link_ms_ > kLinkStaleMs) { linked_ = false; outbox_count_ = 0; partner_typing_until_ms_ = 0; }
    for (unsigned i = 0; i < count_; ++i)
        if (store_[i].who == Who::me && store_[i].state == State::pending && now_ms - store_[i].born_ms >= kNotDeliveredMs) store_[i].state = State::failed;
}

bool Chat::PeekOutgoing(Packet& out) const noexcept {
    std::lock_guard<std::mutex> g(mu_);
    if (!outbox_count_) return false;
    out = outbox_[0];
    return true;
}
void Chat::PopOutgoing() noexcept {
    std::lock_guard<std::mutex> g(mu_);
    if (!outbox_count_) return;
    std::memmove(&outbox_[0], &outbox_[1], sizeof(Packet) * (outbox_count_ - 1));
    --outbox_count_;
}

void Chat::AddSystem(const char* text, std::uint64_t now_ms) noexcept {
    std::lock_guard<std::mutex> g(mu_);
    AddLocked(Who::system, State::delivered, 0, text, now_ms);
}
void Chat::SetPartnerName(const char* name) noexcept { std::lock_guard<std::mutex> g(mu_); CopyName(partner_name_, sizeof(partner_name_), name); }
void Chat::PartnerName(char* out, unsigned capacity) const noexcept { std::lock_guard<std::mutex> g(mu_); CopyName(out, capacity, partner_name_); }
unsigned Chat::rejected_flood() const noexcept { std::lock_guard<std::mutex> g(mu_); return rejected_flood_; }
unsigned Chat::rejected_bad() const noexcept { std::lock_guard<std::mutex> g(mu_); return rejected_bad_; }

void Chat::Snapshot(std::uint64_t now_ms, View& out) const noexcept {
    std::lock_guard<std::mutex> g(mu_);
    out = View{};
    out.open = open_; out.linked = linked_; out.unread = unread_; out.total = count_;
    out.partner_typing = partner_typing_until_ms_ > now_ms;
    std::memcpy(out.draft, draft_, draft_length_ + 1); out.draft_length = draft_length_;
    const unsigned shown = count_ < kOpenRows ? count_ : kOpenRows;
    for (unsigned i = 0; i < shown; ++i) out.rows[i] = store_[count_ - shown + i];
    out.shown = shown;
    unsigned live = 0;
    for (unsigned i = 0; i < shown; ++i) if (now_ms - out.rows[i].born_ms < kLiveMs) ++live;
    out.live_closed = live < kClosedRows ? live : kClosedRows;
    if (sent_any_ && now_ms - last_send_ms_ < kSendGapMs) {
        const unsigned wait = static_cast<unsigned>((kSendGapMs - (now_ms - last_send_ms_) + 999) / 1000);
        out.hint[0] = 'W'; out.hint[1] = 'A'; out.hint[2] = 'I'; out.hint[3] = 'T'; out.hint[4] = ' ';
        out.hint[5] = static_cast<char>('0' + (wait > 9 ? 9 : wait)); out.hint[6] = ' '; out.hint[7] = 'S'; out.hint[8] = 0;
    }
}

std::uint64_t NowMs() noexcept {
    return static_cast<std::uint64_t>(std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count());
}

Chat& Global() noexcept {
    // Never destroyed on purpose: the DLL may be unloaded while the overlay thread still holds it (no detach-time destructors).
    static Chat* const chat = new Chat;
    return *chat;
}

} // namespace mgscoop::coop_chat
