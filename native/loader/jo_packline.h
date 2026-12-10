// Packline core (S4): message framing, the first message set, the session (handshake, slots, keep-alive) and the movement smoothing rules, as plain
// code with no Steam, no game memory and no network calls. The transport comes later (ADR 0003, ADR 0018). This part is
// tested on any PC by native/loader/test/packline_test.cpp.
// Rules from docs/packline.md: one type byte per message; numbers as variable-length integers when small; movement is
// never resent; PLAYER carries centimetres from the area origin, facing in 1/65536 of a turn, aim in 12-bit steps;
// interpolation 100 ms behind the newest snapshot; extrapolation up to 250 ms; snap when more than 5 m off.
// Written from the design document (HP-POL-003).
#pragma once
#include <cstdint>
#include <cstring>
#include <cmath>
#include <vector>
#include <string>
#include <cstdio>

namespace pk {

enum : uint8_t { HELLO = 1, WELCOME = 2, REFUSE = 3, PING = 4, PONG = 5, PLAYER = 10, DESYNC = 20 };
constexpr uint8_t kProtocol = 1;
constexpr int kTickHz = 30;
constexpr int kInterpTicks = 3;        // 100 ms at 30 a second
constexpr int kExtrapMaxTicks = 8;     // 250 ms, rounded up to whole ticks
constexpr int32_t kSnapCm = 500;       // 5 m

// ---- variable-length integers (7 bits a byte, high bit = more follows) ----
inline void putVar(std::vector<uint8_t> &b, uint64_t v) {
    do { uint8_t x = v & 0x7f; v >>= 7; if (v) x |= 0x80; b.push_back(x); } while (v);
}
// Returns false if the buffer ends early or the number is longer than 10 bytes.
inline bool getVar(const uint8_t *p, size_t n, size_t &at, uint64_t &out) {
    out = 0; int shift = 0;
    for (int i = 0; i < 10; i++) {
        if (at >= n) return false;
        uint8_t x = p[at++];
        out |= (uint64_t)(x & 0x7f) << shift;
        if (!(x & 0x80)) return true;
        shift += 7;
    }
    return false;
}

// ---- HELLO / WELCOME / PING / PONG ----
struct Hello { uint8_t protocol = kProtocol; uint32_t buildSum = 0; uint64_t steamId = 0; };

inline std::vector<uint8_t> encodeHello(const Hello &h) {
    std::vector<uint8_t> b{ HELLO, h.protocol };
    putVar(b, h.buildSum); putVar(b, h.steamId);
    return b;
}
inline bool decodeHello(const uint8_t *p, size_t n, Hello &h) {
    if (n < 2 || p[0] != HELLO) return false;
    size_t at = 2; h.protocol = p[1];
    uint64_t a, c;
    if (!getVar(p, n, at, a) || !getVar(p, n, at, c)) return false;
    h.buildSum = (uint32_t)a; h.steamId = c; return true;
}

// REFUSE carries a plain reason in words; the receiver shows it as is. The link passes only messages of 64 bytes or less
// (jo_link.h), so the reason is cut at 60 bytes: the type byte, a length byte and 60 characters make 62.
constexpr size_t kReasonMax = 60;
inline std::vector<uint8_t> encodeRefuse(const char *reason) {
    std::vector<uint8_t> b{ REFUSE }; size_t n = strlen(reason); if (n > kReasonMax) n = kReasonMax;
    putVar(b, n); b.insert(b.end(), reason, reason + n); return b;
}
inline bool decodeRefuse(const uint8_t *p, size_t n, std::string &reason) {
    if (n < 2 || p[0] != REFUSE) return false;
    size_t at = 1; uint64_t len;
    if (!getVar(p, n, at, len) || len > kReasonMax || at + len != n) return false;
    reason.assign((const char *)p + at, (size_t)len); return true;
}

// WELCOME: slot (1 to 16), session tick, then (from 0.19.0) the host's protocol and the number of players. Older senders
// stop after the tick; the receiver then takes the defaults.
struct Welcome { uint8_t slot = 0; uint32_t tick = 0; uint8_t protocol = kProtocol; uint8_t players = 2; };
inline std::vector<uint8_t> encodeWelcome(const Welcome &w) {
    std::vector<uint8_t> b{ WELCOME, w.slot }; putVar(b, w.tick); b.push_back(w.protocol); b.push_back(w.players); return b;
}
inline bool decodeWelcome(const uint8_t *p, size_t n, Welcome &w) {
    if (n < 3 || p[0] != WELCOME) return false;
    size_t at = 2; uint64_t t;
    if (!getVar(p, n, at, t)) return false;
    w.slot = p[1]; w.tick = (uint32_t)t;
    w.protocol = at < n ? p[at++] : kProtocol; w.players = at < n ? p[at++] : 2;
    return w.slot >= 1 && w.slot <= 16;
}

// PING / PONG: the sender's clock in ms; the answer echoes it (round trip) and adds the answerer's own clock (offset).
inline std::vector<uint8_t> encodePing(uint8_t type, uint64_t ms) {
    std::vector<uint8_t> b{ type }; putVar(b, ms); return b;
}
inline bool decodePing(const uint8_t *p, size_t n, uint8_t type, uint64_t &ms) {
    if (n < 2 || p[0] != type) return false;
    size_t at = 1; return getVar(p, n, at, ms);
}
inline std::vector<uint8_t> encodePong(uint64_t echoMs, uint64_t mineMs) {
    std::vector<uint8_t> b{ PONG }; putVar(b, echoMs); putVar(b, mineMs); return b;
}
inline bool decodePong(const uint8_t *p, size_t n, uint64_t &echoMs, uint64_t &mineMs) {
    if (n < 3 || p[0] != PONG) return false;
    size_t at = 1; return getVar(p, n, at, echoMs) && getVar(p, n, at, mineMs);
}

// ---- PLAYER: one player's movement snapshot (docs/packline.md section 4) ----
struct Player {
    uint8_t slot = 0; uint16_t tick = 0;        // tick wraps every 65536 ticks (about 36 minutes); the receiver unwraps it
    int32_t x = 0, y = 0, z = 0;               // centimetres from the area origin
    uint16_t facing = 0;                       // 1/65536 of a turn
    uint16_t aimYaw = 0, aimPitch = 0;         // 12 bits each
    uint8_t stanceMode = 0;                    // stance in the high 4 bits, movement mode in the low 4
    uint16_t anim = 0;                         // the game's own state ID
    uint8_t flags = 0;
};

inline void put24(std::vector<uint8_t> &b, int32_t v) { b.push_back(v & 0xff); b.push_back((v >> 8) & 0xff); b.push_back((v >> 16) & 0xff); }
inline int32_t get24(const uint8_t *p) {
    int32_t v = p[0] | (p[1] << 8) | (p[2] << 16);
    if (v & 0x800000) v -= 0x1000000;   // sign
    return v;
}

// Fixed size: 1 type + 1 slot + 2 tick + 9 position + 2 facing + 3 aim + 1 stance + 2 anim + 1 flags = 22 bytes.
constexpr size_t kPlayerBytes = 22;
inline std::vector<uint8_t> encodePlayer(const Player &q) {
    std::vector<uint8_t> b{ PLAYER, q.slot, (uint8_t)(q.tick & 0xff), (uint8_t)(q.tick >> 8) };
    put24(b, q.x); put24(b, q.y); put24(b, q.z);
    b.push_back(q.facing & 0xff); b.push_back(q.facing >> 8);
    uint32_t aim = ((uint32_t)(q.aimYaw & 0xfff)) | ((uint32_t)(q.aimPitch & 0xfff) << 12);
    b.push_back(aim & 0xff); b.push_back((aim >> 8) & 0xff); b.push_back((aim >> 16) & 0xff);
    b.push_back(q.stanceMode);
    b.push_back(q.anim & 0xff); b.push_back(q.anim >> 8);
    b.push_back(q.flags);
    return b;
}
inline bool decodePlayer(const uint8_t *p, size_t n, Player &q) {
    if (n != kPlayerBytes || p[0] != PLAYER) return false;
    q.slot = p[1]; if (q.slot < 1 || q.slot > 16) return false;
    q.tick = (uint16_t)(p[2] | (p[3] << 8));
    q.x = get24(p + 4); q.y = get24(p + 7); q.z = get24(p + 10);
    q.facing = (uint16_t)(p[13] | (p[14] << 8));
    uint32_t aim = p[15] | (p[16] << 8) | ((uint32_t)p[17] << 16);
    q.aimYaw = aim & 0xfff; q.aimPitch = (aim >> 12) & 0xfff;
    q.stanceMode = p[18];
    q.anim = (uint16_t)(p[19] | (p[20] << 8));
    q.flags = p[21];
    return true;
}

// ---- smoothing: a remote player is drawn from its snapshots, 100 ms behind the newest ----
struct Sample { int32_t x, y, z; bool snapped; bool extrapolated; };

class Remote {
public:
    // Keep the newest snapshots by full tick (the caller unwraps the 16-bit tick).
    void push(int64_t tick, int32_t x, int32_t y, int32_t z) {
        if (n_ && tick <= ts_[(n_ - 1) % 4]) return;   // old or duplicate: ignored (movement is never resent)
        int i = n_ % 4; ts_[i] = tick; px_[i] = x; py_[i] = y; pz_[i] = z; n_++;
        shown_ = false;
    }
    bool empty() const { return n_ == 0; }

    // The position to draw at render tick rt (= newest tick minus 3). Between two snapshots: linear blend.
    // Past the newest one: extrapolate with the last velocity, at most 8 ticks (250 ms), then hold.
    // A jump larger than 5 m from where we were drawn snaps there at once.
    Sample sample(int64_t renderTick) {
        if (n_ == 0) return { 0, 0, 0, false, false };
        int64_t newest = ts_[(n_ - 1) % 4];
        int64_t t = renderTick;
        Sample s{ 0, 0, 0, false, false };
        int last = (n_ - 1) % 4;
        if (t >= newest) {
            int prev = n_ >= 2 ? (n_ - 2) % 4 : last;
            int64_t dt = ts_[last] - ts_[prev];
            int64_t ahead = t - newest;
            if (ahead > kExtrapMaxTicks) ahead = kExtrapMaxTicks;
            if (dt > 0 && ahead > 0) {
                double f = (double)ahead / (double)dt;
                s.x = px_[last] + (int32_t)std::lround((px_[last] - px_[prev]) * f);
                s.y = py_[last] + (int32_t)std::lround((py_[last] - py_[prev]) * f);
                s.z = pz_[last] + (int32_t)std::lround((pz_[last] - pz_[prev]) * f);
                s.extrapolated = true;
            } else { s.x = px_[last]; s.y = py_[last]; s.z = pz_[last]; }
        } else {
            // find the two snapshots around t (at most 4 are kept)
            int a = -1, b = -1;
            for (int k = 0; k < (n_ < 4 ? n_ : 4); k++) {
                int i = (n_ - 1 - k) % 4;
                if (ts_[i] <= t) { a = i; break; }
                b = i;
            }
            if (a < 0) { a = b; }   // older than everything we kept: show the oldest
            if (a == b || b < 0 || ts_[b] == ts_[a]) { s.x = px_[a]; s.y = py_[a]; s.z = pz_[a]; }
            else {
                double f = (double)(t - ts_[a]) / (double)(ts_[b] - ts_[a]);
                s.x = px_[a] + (int32_t)std::lround((px_[b] - px_[a]) * f);
                s.y = py_[a] + (int32_t)std::lround((py_[b] - py_[a]) * f);
                s.z = pz_[a] + (int32_t)std::lround((pz_[b] - pz_[a]) * f);
            }
        }
        if (shown_) {
            int64_t dx = (int64_t)s.x - sx_, dy = (int64_t)s.y - sy_, dz = (int64_t)s.z - sz_;
            if (dx * dx + dy * dy + dz * dz > (int64_t)kSnapCm * kSnapCm) s.snapped = true;
        } else s.snapped = true;
        sx_ = s.x; sy_ = s.y; sz_ = s.z; shown_ = true;
        return s;
    }

private:
    int n_ = 0;
    int64_t ts_[4] = {0, 0, 0, 0};
    int32_t px_[4] = {0, 0, 0, 0}, py_[4] = {0, 0, 0, 0}, pz_[4] = {0, 0, 0, 0};
    int32_t sx_ = 0, sy_ = 0, sz_ = 0; bool shown_ = false;
};

// Unwrap a 16-bit tick against the last full tick we saw (receiver side).
inline int64_t unwrapTick(int64_t lastFull, uint16_t t16) {
    int64_t base = lastFull - (lastFull & 0xffff);
    int64_t cand = base + t16;
    if (cand < lastFull - 0x8000) cand += 0x10000;
    else if (cand > lastFull + 0x8000) cand -= 0x10000;
    return cand;
}

// ---- the two ends of the Movement lane for one partner (no Steam: bytes in, bytes out) ----
// Sender side: our position (game units, metres) and facing (degrees) as one PLAYER message.
inline std::vector<uint8_t> makePlayerBytes(uint8_t slot, uint64_t nowMs, const float pos[3], float facingDeg, bool hasFacing) {
    auto cm = [](float m) { double v = std::floor((double)m * 100.0 + 0.5); if (v > 8388607.0) v = 8388607.0; if (v < -8388608.0) v = -8388608.0; return (int32_t)v; };
    Player q; q.slot = slot; q.tick = (uint16_t)((nowMs * kTickHz / 1000) & 0xffff);
    q.x = cm(pos[0]); q.y = cm(pos[1]); q.z = cm(pos[2]);
    if (hasFacing) { double f = facingDeg / 360.0; f -= std::floor(f); q.facing = (uint16_t)((uint32_t)(f * 65536.0) & 0xffff); }
    return encodePlayer(q);
}

// Receiver side: keeps one partner's snapshots and answers "where do I draw them now". The partner's tick clock is not
// ours, so we only use the gaps between their ticks, plus our own clock for how long ago the newest one arrived.
class PartnerTrack {
public:
    // Returns false when the bytes are not a valid PLAYER message. Old or repeated snapshots are accepted and ignored.
    bool onPlayer(const uint8_t *p, size_t n, uint64_t nowMs) {
        Player q; if (!decodePlayer(p, n, q)) return false;
        int64_t full = have_ ? unwrapTick(newest_, q.tick) : (int64_t)q.tick;
        if (have_ && full <= newest_) return true;
        r_.push(full, q.x, q.y, q.z); lastPlayer_ = q; newest_ = full; arrMs_ = nowMs; have_ = true; slot_ = q.slot; facing_ = q.facing; count_++;
        return true;
    }
    // Position in metres. False when nothing arrived yet or the last snapshot is older than staleMs.
    bool position(uint64_t nowMs, float out[3], uint64_t staleMs = 2000) {
        if (!have_ || nowMs < arrMs_ || nowMs - arrMs_ > staleMs) return false;
        int64_t nowTick = newest_ + (int64_t)((nowMs - arrMs_) * kTickHz / 1000);
        Sample s = r_.sample(nowTick - kInterpTicks);
        out[0] = s.x / 100.0f; out[1] = s.y / 100.0f; out[2] = s.z / 100.0f; return true;
    }
    bool fresh(uint64_t nowMs, uint64_t withinMs = 500) const { return have_ && nowMs >= arrMs_ && nowMs - arrMs_ <= withinMs; }
    int received() const { return count_; }
    uint8_t slot() const { return slot_; }
    float facingTurns() const { return facing_ / 65536.0f; }
    // the newest snapshot as received, for the desync report (valid when received() > 0)
    const Player &newest() const { return lastPlayer_; }
private:
    Player lastPlayer_;
    Remote r_; bool have_ = false; int64_t newest_ = 0; uint64_t arrMs_ = 0; uint8_t slot_ = 0; uint16_t facing_ = 0; int count_ = 0;
};

// ---- desync check (S7): "do we both believe the same thing?" ----
// Movement is sent unreliably, so a lost snapshot is not a desync. What can go wrong is a snapshot that arrives different
// from what was sent (a bug in the framing, a corrupted field, a wrong slot). So once a second the receiver hashes its
// newest snapshot of the partner and sends the hash with that snapshot's tick; the sender looks up what it really sent at
// that tick and compares. A tick it no longer remembers is "unknown", never a mismatch.
inline uint32_t hashPlayer(const Player &q) {
    uint32_t h = 2166136261u;                      // FNV-1a over every field of the snapshot
    auto b = [&h](uint32_t v) { h ^= (v & 0xff); h *= 16777619u; };
    auto w = [&b](uint32_t v) { b(v); b(v >> 8); b(v >> 16); b(v >> 24); };
    b(q.slot); w(q.tick); w((uint32_t)q.x); w((uint32_t)q.y); w((uint32_t)q.z); w(q.facing); w(q.aimYaw); w(q.aimPitch);
    b(q.stanceMode); w(q.anim); b(q.flags);
    return h;
}
constexpr size_t kDesyncBytes = 8;
inline std::vector<uint8_t> encodeDesync(uint8_t aboutSlot, uint16_t tick, uint32_t hash) {
    return { DESYNC, aboutSlot, (uint8_t)(tick & 0xff), (uint8_t)(tick >> 8), (uint8_t)(hash & 0xff), (uint8_t)((hash >> 8) & 0xff), (uint8_t)((hash >> 16) & 0xff), (uint8_t)(hash >> 24) };
}
inline bool decodeDesync(const uint8_t *p, size_t n, uint8_t &slot, uint16_t &tick, uint32_t &hash) {
    if (n != kDesyncBytes || p[0] != DESYNC) return false;
    slot = p[1]; tick = (uint16_t)(p[2] | (p[3] << 8));
    hash = (uint32_t)p[4] | ((uint32_t)p[5] << 8) | ((uint32_t)p[6] << 16) | ((uint32_t)p[7] << 24);
    return slot >= 1 && slot <= 16;
}

// What we sent in the last 128 snapshots (about four seconds), by tick.
class SentLog {
public:
    void record(const Player &q) { buf_[n_ % kCap] = q; n_++; }
    const Player *find(uint16_t tick) const {
        for (int k = 0; k < (n_ < kCap ? n_ : kCap); k++) { const Player &q = buf_[(n_ - 1 - k) % kCap]; if (q.tick == tick) return &q; }
        return nullptr;
    }
    int count() const { return n_; }
private:
    static constexpr int kCap = 128;
    Player buf_[kCap]; int n_ = 0;
};

enum class DesyncResult { Ok, Mismatch, Unknown };

class DesyncCheck {
public:
    // sessionSecond: whole seconds since the session began, for the log line of the first mismatch.
    DesyncResult onReport(uint8_t slot, uint16_t tick, uint32_t hash, const SentLog &sent, int sessionSecond) {
        (void)slot;
        const Player *q = sent.find(tick);
        if (!q) { unknown_++; return DesyncResult::Unknown; }
        if (hashPlayer(*q) == hash) { ok_++; return DesyncResult::Ok; }
        bad_++;
        if (firstBadSecond_ < 0) { firstBadSecond_ = sessionSecond; firstBadTick_ = tick; }
        return DesyncResult::Mismatch;
    }
    int ok() const { return ok_; }
    int mismatches() const { return bad_; }
    int unknown() const { return unknown_; }
    int firstMismatchSecond() const { return firstBadSecond_; }   // -1 while there has been none
    int firstMismatchTick() const { return firstBadTick_; }
private:
    int ok_ = 0, bad_ = 0, unknown_ = 0, firstBadSecond_ = -1, firstBadTick_ = -1;
};

// ---- the session between two games (S4): handshake, host-assigned slots, keep-alive ----
// Plain code: no Steam, no game memory. The glue (jo_pkglue.h) feeds it the bytes that arrive and sends what poll() returns.
// Host rule (the only place it is decided): the player with the LOWER Steam ID is the host and has slot 1; the other
// is slot 2. This stands in for a lobby, which comes with Silver. Everything here is sent reliably (the link's channel 11 keeps
// reliable messages to one partner in order). Movement never waits for the handshake: PLAYER keeps flowing with the slot the
// rule gives, which is the slot the host will assign.
enum class SState : uint8_t { Off, Handshake, Joined, Refused, Legacy };
enum class Health : uint8_t { Ok, Trouble, Dropped };
constexpr uint64_t kPingEveryMs = 1000, kTroubleMs = 5000, kDropMs = 15000, kHandshakeMs = 8000, kHelloEveryMs = 2000, kHelloSlowMs = 10000;

class Session {
public:
    // Begin (or begin again after the link was lost, or the partner restarted): forget what was agreed.
    void start(uint64_t myId, uint64_t partnerId, uint32_t buildSum, uint64_t nowMs) {
        me_ = myId; partner_ = partnerId; build_ = buildSum;
        host_ = me_ < partner_;                    // THE host rule
        slot_ = host_ ? 1 : 2; state_ = SState::Handshake; startedAt_ = lastHeard_ = nowMs; lastHello_ = lastPing_ = 0; welcomeTick_ = 0; welcomeAt_ = nowMs;
        refusedNoted_ = trouble_ = dropped_ = conflictNoted_ = buildNoted_ = false; rtt_ = -1; minRtt_ = -1; offset_ = 0; pongs_ = 0; out_.clear(); notes_.clear();
        started_ = true;
    }
    bool started() const { return started_; }
    bool isHost() const { return host_; }
    int slot() const { return slot_; }
    SState state() const { return state_; }
    bool movementAllowed() const { return state_ != SState::Refused; }   // a refused partner is not sent movement
    int rtt() const { return (int)rtt_; }               // ms, -1 until the first PONG
    int64_t clockOffset() const { return offset_; }     // partner's clock minus ours, ms
    Health health(uint64_t now) const {
        if (!started_ || now < lastHeard_) return Health::Ok;
        uint64_t q = now - lastHeard_; return q >= kDropMs ? Health::Dropped : q >= kTroubleMs ? Health::Trouble : Health::Ok;
    }
    // Any message from the partner counts as proof of life (PLAYER and DESYNC too).
    void heard(uint64_t now) { if (now > lastHeard_) lastHeard_ = now; }
    // The session tick: counted by the host from the start, by the client from the tick in WELCOME.
    uint32_t sessionTick(uint64_t now) const {
        uint64_t base = host_ ? startedAt_ : welcomeAt_; uint32_t t0 = host_ ? 0 : welcomeTick_;
        return t0 + (uint32_t)((now > base ? now - base : 0) * kTickHz / 1000);
    }

    void onMessage(const uint8_t *p, size_t n, uint64_t now) {
        if (!started_ || n < 1) return;
        heard(now);
        switch (p[0]) {
        case HELLO: onHello(p, n, now); break;
        case WELCOME: onWelcome(p, n, now); break;
        case REFUSE: { std::string r; if (decodeRefuse(p, n, r) && state_ != SState::Refused) { state_ = SState::Refused; note("refused by the partner: " + r); } break; }
        case PING: { uint64_t ms; if (decodePing(p, n, PING, ms)) out_.push_back(encodePong(ms, now)); break; }
        case PONG: onPong(p, n, now); break;
        default: break;                           // PLAYER and DESYNC are the glue's business
        }
    }

    // Timers: the HELLO of a client, the PING of both, the fall back to the old slot rule, the health notes. Returns what to send.
    void poll(uint64_t now, std::vector<std::vector<uint8_t>> &send) {
        if (started_) {
            if (!host_ && state_ != SState::Joined && state_ != SState::Refused) {
                uint64_t every = state_ == SState::Legacy ? kHelloSlowMs : kHelloEveryMs;
                if (!lastHello_ || now - lastHello_ >= every) { lastHello_ = now; Hello h; h.buildSum = build_; h.steamId = me_; out_.push_back(encodeHello(h)); }
            }
            if (state_ == SState::Handshake && now - startedAt_ >= kHandshakeMs) {
                state_ = SState::Legacy; note(host_ ? "no HELLO from the partner after 8 s: carrying on with the standard slots (slot 1 for the lower Steam ID)" : "no WELCOME from the partner after 8 s: carrying on with the standard slots (slot 2)");
            }
            if (state_ != SState::Refused && (!lastPing_ || now - lastPing_ >= kPingEveryMs)) { lastPing_ = now; out_.push_back(encodePing(PING, now)); }
            Health h = health(now);
            if (h == Health::Dropped && !dropped_) { dropped_ = true; note("no message from the partner for 15 s: dropped"); }
            else if (h == Health::Trouble && !trouble_ && !dropped_) { trouble_ = true; note("no message from the partner for 5 s: connection trouble"); }
            else if (h == Health::Ok && (trouble_ || dropped_)) { trouble_ = dropped_ = false; note("the partner is back"); }
        }
        for (auto &m : out_) send.push_back(std::move(m));
        out_.clear();
    }
    // Lines for the log, taken once (the glue logs them outside its lock).
    std::vector<std::string> takeNotes() { std::vector<std::string> n; n.swap(notes_); return n; }

private:
    void note(const std::string &s) { notes_.push_back(s); }
    void onHello(const uint8_t *p, size_t n, uint64_t now) {
        Hello h; if (!decodeHello(p, n, h)) return;
        if (!host_) {                              // two clients: each waits for the other to host
            if (!conflictNoted_) { conflictNoted_ = true; note("the partner also says HELLO, so both PCs wait for the other to host; the Steam IDs disagree"); }
            return;
        }
        if (h.protocol != kProtocol) {
            char r[96]; snprintf(r, sizeof r, "host runs Packline %d, you run %d: update", (int)kProtocol, (int)h.protocol);
            out_.push_back(encodeRefuse(r)); state_ = SState::Refused;
            if (!refusedNoted_) { refusedNoted_ = true; note(std::string("refused the partner: ") + r); }
            return;
        }
        if (h.buildSum != build_ && !buildNoted_) { buildNoted_ = true; note("the partner's game build state differs from ours (logged only, the session goes on)"); }
        Welcome w; w.slot = 2; w.tick = sessionTick(now); out_.push_back(encodeWelcome(w));
        if (state_ != SState::Joined) { state_ = SState::Joined; slot_ = 1; note("partner joined: we are the host (slot 1), the partner is slot 2"); }
    }
    void onWelcome(const uint8_t *p, size_t n, uint64_t now) {
        Welcome w; if (!decodeWelcome(p, n, w)) return;
        if (host_) {                               // a host never asks to join: the partner thinks it hosts too
            if (!conflictNoted_) { conflictNoted_ = true; note("the partner sent WELCOME, so both PCs think they host; ignored, standard slots stay"); }
            return;
        }
        if (w.protocol != kProtocol) { state_ = SState::Refused; note("the host runs another Packline version: update both PCs"); return; }
        welcomeTick_ = w.tick; welcomeAt_ = now;
        if (state_ != SState::Joined) { state_ = SState::Joined; slot_ = w.slot; char b[64]; snprintf(b, sizeof b, "joined the host as slot %d", (int)w.slot); note(b); }
    }
    void onPong(const uint8_t *p, size_t n, uint64_t now) {
        uint64_t echo, mine; if (!decodePong(p, n, echo, mine) || echo > now) return;
        int64_t rtt = (int64_t)(now - echo); rtt_ = rtt; if (minRtt_ < 0 || rtt < minRtt_) minRtt_ = rtt;
        offset_ = (int64_t)mine + rtt / 2 - (int64_t)now; pongs_++;
        if (pongs_ == 1) { char b[80]; snprintf(b, sizeof b, "first round trip %d ms", (int)rtt); note(b); }
    }
    bool started_ = false, host_ = false, refusedNoted_ = false, trouble_ = false, dropped_ = false, conflictNoted_ = false, buildNoted_ = false;
    uint64_t me_ = 0, partner_ = 0, startedAt_ = 0, lastHeard_ = 0, lastHello_ = 0, lastPing_ = 0, welcomeAt_ = 0;
    uint32_t build_ = 0, welcomeTick_ = 0; int slot_ = 0, pongs_ = 0; int64_t rtt_ = -1, minRtt_ = -1, offset_ = 0;
    SState state_ = SState::Off;
    std::vector<std::vector<uint8_t>> out_; std::vector<std::string> notes_;
};

}  // namespace pk
