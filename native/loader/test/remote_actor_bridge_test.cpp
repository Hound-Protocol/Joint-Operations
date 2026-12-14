// SPDX-License-Identifier: GPL-3.0-only WITH LicenseRef-JO-Steamworks-MGSV-exception
// Copyright (C) 2026 Hound Protocol and contributors
#include "../jo_remote_actor_bridge.h"

#include <cmath>
#include <cstdio>
#include <unordered_map>

using jo::actorbridge::ActorPort;
using jo::actorbridge::Pose;
using jo::actorbridge::RemoteActorBridge;

namespace {
int g_passed = 0;
int g_failed = 0;

#define CHECK(expr) do { \
    if (expr) { ++g_passed; } \
    else { ++g_failed; std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #expr); } \
} while (0)

class FakeActorPort final : public ActorPort {
public:
    bool allowSpawn = true;
    bool allowUpdate = true;
    int spawnCalls = 0;
    int updateCalls = 0;
    int destroyCalls = 0;
    std::unordered_map<uint8_t, Pose> actors;

    bool spawn(uint8_t slot, const Pose &pose) override {
        ++spawnCalls;
        if (!allowSpawn || actors.count(slot)) return false;
        actors[slot] = pose;
        return true;
    }
    bool update(uint8_t slot, const Pose &pose) override {
        ++updateCalls;
        if (!allowUpdate || !actors.count(slot)) return false;
        actors[slot] = pose;
        return true;
    }
    void destroy(uint8_t slot) override {
        ++destroyCalls;
        actors.erase(slot);
    }
};

Pose pose(uint8_t slot, float x, float y, float z) {
    Pose p;
    p.slot = slot;
    p.x = x; p.y = y; p.z = z;
    p.facingTurns = 0.25f;
    p.aimYaw = 1024;
    p.aimPitch = 2048;
    p.stanceMode = 0x12;
    p.animation = 17;
    p.flags = 1;
    return p;
}
}

int main() {
    // A snapshot arriving before JOIN is buffered but never creates an actor.
    {
        RemoteActorBridge bridge;
        FakeActorPort port;
        CHECK(bridge.submitPose(pose(2, 1, 2, 3), 1000));
        auto r = bridge.tick(1000, jo::actorbridge::rosterBit(1), 1, port);
        CHECK(r.spawned == 0 && port.actors.empty());

        r = bridge.tick(1016, jo::actorbridge::rosterBit(1) |
                             jo::actorbridge::rosterBit(2), 1, port);
        CHECK(r.spawned == 1 && bridge.isSpawned(2));
        CHECK(port.actors.count(2) == 1);
        CHECK(std::fabs(port.actors[2].x - 1.0f) < 0.001f);
    }

    // A new smoothed pose updates the existing actor without respawning it.
    {
        RemoteActorBridge bridge;
        FakeActorPort port;
        const uint32_t roster = jo::actorbridge::rosterBit(1) |
                                jo::actorbridge::rosterBit(2);
        bridge.submitPose(pose(2, 2, 0, 4), 2000);
        CHECK(bridge.tick(2000, roster, 1, port).spawned == 1);
        CHECK(bridge.submitPose(pose(2, 2.5f, 0, 4), 2033));
        auto r = bridge.tick(2033, roster, 1, port);
        CHECK(r.updated == 1 && r.spawned == 0);
        CHECK(port.spawnCalls == 1 && port.updateCalls == 1);
        CHECK(std::fabs(port.actors[2].x - 2.5f) < 0.001f);
    }

    // A LEAVE removes the roster bit; the actor is destroyed once, then its slot is cleared.
    {
        RemoteActorBridge bridge;
        FakeActorPort port;
        bridge.submitPose(pose(2, 5, 0, 0), 3000);
        const uint32_t joined = jo::actorbridge::rosterBit(1) |
                                jo::actorbridge::rosterBit(2);
        CHECK(bridge.tick(3000, joined, 1, port).spawned == 1);
        auto r = bridge.tick(3033, jo::actorbridge::rosterBit(1), 1, port);
        CHECK(r.destroyed == 1 && port.actors.empty());
        r = bridge.tick(3066, jo::actorbridge::rosterBit(1), 1, port);
        CHECK(r.destroyed == 0 && port.destroyCalls == 1);
        CHECK(!bridge.hasPose(2) && !bridge.isSpawned(2));
    }

    // The local slot is never represented by a remote actor, even if a snapshot exists.
    {
        RemoteActorBridge bridge;
        FakeActorPort port;
        const uint32_t roster = jo::actorbridge::rosterBit(1) |
                                jo::actorbridge::rosterBit(2);
        bridge.submitPose(pose(1, 7, 0, 0), 4000);
        bridge.submitPose(pose(2, 8, 0, 0), 4000);
        auto r = bridge.tick(4000, roster, 1, port);
        CHECK(r.spawned == 1 && !bridge.isSpawned(1) && bridge.isSpawned(2));
        CHECK(port.actors.count(1) == 0 && port.actors.count(2) == 1);
    }

    // Invalid slot, non-finite position, invalid angle and out-of-range aim are rejected.
    {
        RemoteActorBridge bridge;
        Pose p = pose(0, 0, 0, 0); CHECK(!bridge.submitPose(p, 1));
        p = pose(17, 0, 0, 0); CHECK(!bridge.submitPose(p, 1));
        p = pose(2, NAN, 0, 0); CHECK(!bridge.submitPose(p, 1));
        p = pose(2, 0, 0, 0); p.facingTurns = 1.0f; CHECK(!bridge.submitPose(p, 1));
        p = pose(2, 0, 0, 0); p.aimYaw = 0x1000; CHECK(!bridge.submitPose(p, 1));
    }

    // A failed native-side create is retried; it is not falsely marked as active.
    {
        RemoteActorBridge bridge;
        FakeActorPort port;
        port.allowSpawn = false;
        bridge.submitPose(pose(2, 1, 0, 0), 5000);
        const uint32_t roster = jo::actorbridge::rosterBit(1) |
                                jo::actorbridge::rosterBit(2);
        CHECK(bridge.tick(5000, roster, 1, port).spawned == 0);
        CHECK(!bridge.isSpawned(2) && bridge.activeCount() == 0);
        port.allowSpawn = true;
        CHECK(bridge.tick(5016, roster, 1, port).spawned == 1);
        CHECK(bridge.isSpawned(2));
    }

    // A pending pre-JOIN sample expires; late roster membership cannot resurrect stale state.
    {
        RemoteActorBridge bridge;
        FakeActorPort port;
        bridge.submitPose(pose(2, 1, 0, 0), 7000);
        bridge.tick(7000, jo::actorbridge::rosterBit(1), 1, port);
        auto r = bridge.tick(9001, jo::actorbridge::rosterBit(1) |
                                  jo::actorbridge::rosterBit(2), 1, port);
        CHECK(r.spawned == 0 && !bridge.hasPose(2) && port.actors.empty());
    }

    // If an engine actor vanishes, an update failure destroys the stale handle and retries later.
    {
        RemoteActorBridge bridge;
        FakeActorPort port;
        const uint32_t roster = jo::actorbridge::rosterBit(1) |
                                jo::actorbridge::rosterBit(2);
        bridge.submitPose(pose(2, 1, 0, 0), 8000);
        CHECK(bridge.tick(8000, roster, 1, port).spawned == 1);
        port.allowUpdate = false;
        auto r = bridge.tick(8033, roster, 1, port);
        CHECK(r.destroyed == 1 && !bridge.isSpawned(2));
        port.allowUpdate = true;
        r = bridge.tick(8066, roster, 1, port);
        CHECK(r.spawned == 1 && bridge.isSpawned(2));
    }

    // An invalid local slot is fail-closed: it must not create remote actors.
    {
        RemoteActorBridge bridge;
        FakeActorPort port;
        bridge.submitPose(pose(2, 1, 0, 0), 9000);
        auto r = bridge.tick(9000, jo::actorbridge::rosterBit(1) |
                                  jo::actorbridge::rosterBit(2), 0, port);
        CHECK(r.spawned == 0 && port.actors.empty());
    }

    // clear() is an idempotent shutdown path.
    {
        RemoteActorBridge bridge;
        FakeActorPort port;
        const uint32_t roster = jo::actorbridge::rosterBit(1) |
                                jo::actorbridge::rosterBit(2) |
                                jo::actorbridge::rosterBit(3);
        bridge.submitPose(pose(2, 2, 0, 0), 9500);
        bridge.submitPose(pose(3, 3, 0, 0), 9500);
        bridge.tick(9500, roster, 1, port);
        bridge.clear(port);
        bridge.clear(port);
        CHECK(port.actors.empty() && port.destroyCalls == 2 && bridge.activeCount() == 0);
    }

    // The bridge can map several remote slots in synthetic tests; this does NOT
    // assert that today's one-partner Packline transport can supply those slots.
    {
        RemoteActorBridge bridge;
        FakeActorPort port;
        uint32_t roster = jo::actorbridge::rosterBit(1) |
                          jo::actorbridge::rosterBit(2) |
                          jo::actorbridge::rosterBit(3);
        bridge.submitPose(pose(2, 2, 0, 0), 6000);
        bridge.submitPose(pose(3, 3, 0, 0), 6000);
        auto r = bridge.tick(6000, roster, 1, port);
        CHECK(r.spawned == 2 && bridge.activeCount() == 2);
        CHECK(port.actors.count(2) == 1 && port.actors.count(3) == 1);
    }

    std::printf("remote actor bridge tests: %d passed, %d failed\n", g_passed, g_failed);
    return g_failed ? 1 : 0;
}
