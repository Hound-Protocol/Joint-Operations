// SPDX-License-Identifier: GPL-3.0-only
// Copyright (c) 2026 Hound Protocol
//
// Partner chat (MultiHUD): the pure part. No game, no overlay, no network calls: a message store, the draft line, the
// wire messages and the rules (120 characters, one message every 2 s, delivery confirmed by the partner, NOT DELIVERED
// after 5 s, "is typing", unread count). The driver moves the bytes on reliable channel 2 (first byte 'T', a magic no
// other channel-2 message uses; an older receiver drops it as an unknown manifest message) and the overlay draws it.
//
// Text is ASCII only in this version (bytes 32..126): the overlay font has no other glyphs, and the wire stays trivial.
#pragma once
#include <cstddef>
#include <cstdint>
#include <mutex>

namespace mgscoop::coop_chat {

inline constexpr std::uint8_t kChannel = 2, kMagic = 0x54, kVersion = 1;
inline constexpr unsigned kMaxChars = 120;
inline constexpr unsigned kHeader = 6;                       // magic, version, kind, id (u16 le), length
inline constexpr unsigned kMaxWire = kHeader + kMaxChars;    // 126: fits the driver's 128-byte channel-2 buffer
inline constexpr std::uint64_t kSendGapMs = 2000;            // one message every 2 s
inline constexpr std::uint64_t kNotDeliveredMs = 5000;       // pending turns NOT DELIVERED
inline constexpr std::uint64_t kLiveMs = 11000;              // closed chat shows messages younger than this
inline constexpr std::uint64_t kTypingMs = 4000;             // "is typing" lasts this long after the last typing message
inline constexpr std::uint64_t kTypingSendGapMs = 2000;      // typing messages are sent at most this often
inline constexpr unsigned kClosedRows = 5, kOpenRows = 8, kStore = 50;
inline constexpr std::uint64_t kLinkStaleMs = 1500;          // no driver tick for this long: not linked
inline constexpr unsigned kOutbox = 8;                       // packets waiting for the driver
inline constexpr unsigned kRateWindow = 6;                   // an incoming flood is dropped: at most this many texts ...
inline constexpr std::uint64_t kRateWindowMs = 5000;         // ... per window

enum class Kind : std::uint8_t { text = 1, ack = 2, typing = 3 };
enum class State : std::uint8_t { delivered = 0, pending = 1, failed = 2 };
enum class Who : std::uint8_t { me = 0, partner = 1, system = 2 };

struct Packet {
    std::uint8_t bytes[kMaxWire]{};
    std::size_t size = 0;
};
struct Decoded {
    Kind kind = Kind::text;
    std::uint16_t id = 0;
    char text[kMaxChars + 1]{};
    unsigned length = 0;
};

bool IsChatMessage(const void* bytes, std::size_t size) noexcept;
bool Encode(Kind kind, std::uint16_t id, const char* text, unsigned length, Packet& out) noexcept;
bool Decode(const void* bytes, std::size_t size, Decoded& out) noexcept;
// Keeps the printable ASCII characters of `in`, collapses blank runs, trims both ends, cuts at kMaxChars.
unsigned Clean(const char* in, char* out, unsigned capacity) noexcept;

struct Message {
    Who who = Who::me;
    State state = State::delivered;
    std::uint16_t id = 0;
    std::uint64_t born_ms = 0;
    char text[kMaxChars + 1]{};
};

// What the overlay draws (a copy: the overlay never holds the chat lock while it draws).
struct View {
    bool open = false;
    bool linked = false;
    bool partner_typing = false;
    char draft[kMaxChars + 1]{};
    unsigned draft_length = 0;
    unsigned unread = 0;
    unsigned total = 0;               // messages in the store
    unsigned shown = 0;               // rows in `rows` (the newest, oldest first)
    Message rows[kOpenRows]{};
    char hint[24]{};                  // "WAIT 2 S" while the rate limit holds, else empty
    unsigned live_closed = 0;         // closed: rows younger than kLiveMs, newest kClosedRows (the last live_closed of rows)
};

enum class Submit : std::uint8_t { sent, empty, wait, not_linked, outbox_full };

class Chat {
public:
    void Reset() noexcept;                                      // link lost or restarted
    // The driver calls this every tick while the partner link is up (linked = true); Tick() lets the link go stale.
    void SetLinked(bool linked, std::uint64_t now_ms) noexcept;
    bool Open(std::uint64_t now_ms) noexcept;                   // false when not linked
    void Close() noexcept;                                      // keeps the draft
    void CloseAndClear() noexcept;                              // second Esc inside 500 ms
    bool IsOpen() const noexcept;
    bool AddChar(char c, std::uint64_t now_ms) noexcept;        // printable ASCII, at most kMaxChars
    bool Backspace(std::uint64_t now_ms) noexcept;
    Submit SubmitDraft(std::uint64_t now_ms) noexcept;          // on Enter: queues a text packet, closes the chat
    void OnReceive(const void* bytes, std::size_t size, std::uint64_t now_ms) noexcept;  // channel-2 message from the partner
    void Tick(std::uint64_t now_ms) noexcept;                   // pending -> failed after kNotDeliveredMs
    bool PeekOutgoing(Packet& out) const noexcept;              // the driver sends it, then calls PopOutgoing
    void PopOutgoing() noexcept;
    void Snapshot(std::uint64_t now_ms, View& out) const noexcept;
    void AddSystem(const char* text, std::uint64_t now_ms) noexcept;
    void SetPartnerName(const char* name) noexcept;
    void PartnerName(char* out, unsigned capacity) const noexcept;
    unsigned rejected_flood() const noexcept;
    unsigned rejected_bad() const noexcept;
    // Whether the draft changed since it was last announced as typing (the driver sends it through PeekOutgoing).

private:
    void AddLocked(Who who, State state, std::uint16_t id, const char* text, std::uint64_t now_ms) noexcept;
    void Queue(Kind kind, std::uint16_t id, const char* text, unsigned length) noexcept;

    mutable std::mutex mu_;
    bool linked_ = false, open_ = false;
    std::uint64_t last_link_ms_ = 0;
    char draft_[kMaxChars + 1]{};
    unsigned draft_length_ = 0;
    Message store_[kStore]{};
    unsigned count_ = 0;
    unsigned unread_ = 0;
    std::uint16_t next_id_ = 1;
    std::uint64_t last_send_ms_ = 0;
    bool sent_any_ = false;
    std::uint64_t last_typing_sent_ms_ = 0;
    bool typing_sent_any_ = false;
    std::uint64_t partner_typing_until_ms_ = 0;
    Packet outbox_[kOutbox]{};
    unsigned outbox_count_ = 0;
    std::uint64_t window_start_ms_ = 0;
    unsigned window_count_ = 0;
    unsigned rejected_flood_ = 0, rejected_bad_ = 0;
    char partner_name_[17]{};
};

// Monotonic milliseconds (steady clock) for the driver and the overlay.
std::uint64_t NowMs() noexcept;

// The single chat of the process (overlay and driver share it).
Chat& Global() noexcept;

} // namespace mgscoop::coop_chat
