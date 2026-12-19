-- Vehicle sound diagnostics (issue #424; docs/vehicle-sound-diagnostics.md). Spliced after world_readback.lua; needs
-- world_ride_pose.lua (W.ridePose). Read-only: nothing here starts, stops or changes any sound.
-- The client hears no engine when the partner drives. Every 2 s while a vehicle is streamed, both PCs log
--   event=ride_sound;role=viewer|driver;id;speed_mmps;moving;riders;engine_audio=unknown
-- viewer: this PC's copy of the partner's vehicle (a RIDE_FAST track); driver: this PC's own vehicle. riders is the filled
-- seats GetRiderId reports (a read vehicle sync already uses). A copy moved by SetPosition with no rider is what the
-- engine's own vehicle audio never sees [I: not yet confirmed in a game]. A change prints at once, the same state every
-- 10 s, at most 60 lines per pairing.
do
local W = e.MgsCoopWorld
local R = type(W) == "table" and W.ridePose
if type(R) == "table" and type(R.fast) == "table" and type(W.pairedHooks) == "table" then
local floor, fmt, sqrt = math.floor, string.format, math.sqrt
local SOUND_MS, REPEAT_MS, MAX_LINES, MOVING_MMPS, GAP_MS = 2000, 10000, 60, 500, 5000
local SS = {seen = {}, lines = 0, at = 0, prev = nil}
W.rideSound = SS
-- Speed in mm/s from the last two samples ({t ms, x, y, z mm}); nil when there is no honest answer.
function SS.speedMmps(samples)
    if type(samples) ~= "table" then return nil end
    local b, a = samples[#samples], samples[#samples - 1]
    if not a or not b then return nil end
    local dt = b.t - a.t
    if dt <= 0 or dt > GAP_MS then return nil end
    local dx, dy, dz = b.x - a.x, b.y - a.y, b.z - a.z
    return floor(sqrt(dx * dx + dy * dy + dz * dz) * 1000 / dt + 0.5)
end
-- Filled seats of a GetRiderId answer (65535 is an empty seat); nil when the answer is unreadable.
function SS.riderCount(r)
    if type(r) ~= "table" then return nil end
    local n = 0
    for _, v in pairs(r) do
        if type(v) ~= "number" or v ~= floor(v) or v < 0 or v > 65535 then return nil end
        if v ~= 65535 then n = n + 1 end
    end
    return n
end
function SS.line(role, id, speed, riders)
    return fmt("event=ride_sound;role=%s;id=%d;speed_mmps=%s;moving=%d;riders=%s;engine_audio=unknown", role, id,
        speed and tostring(speed) or "?", (speed and speed >= MOVING_MMPS) and 1 or 0, riders and tostring(riders) or "?")
end
local function one(role, id, samples, now)
    local api, riders = W.api, nil
    if type(api) == "table" and type(api.send) == "function" then
        local ok, r = pcall(api.send, id, {id = "GetRiderId"})
        if ok then riders = SS.riderCount(r) end
    end
    local line = SS.line(role, id, SS.speedMmps(samples), riders)
    local seen = SS.seen[role]
    if seen and seen.line == line and now - seen.at < REPEAT_MS then return end
    SS.seen[role] = {line = line, at = now}
    if SS.lines >= MAX_LINES then return end
    SS.lines = SS.lines + 1
    W.log(line)
end
function SS.step(now)
    if type(W.log) ~= "function" or now < SS.at then return end
    SS.at = now + SOUND_MS
    for id, track in pairs(R.fast.tracks) do
        if id ~= R.fast.localId and type(track) == "table" then one("viewer", id, track.samples, now) end
    end
    local own = R.fast.localId
    if own and type(R.vehiclePose) == "function" then
        local x, y, z = R.vehiclePose(own)
        local last = x and {id = own, t = now, x = x, y = y, z = z}
        local prev = SS.prev
        SS.prev = last
        if last then one("driver", own, (prev and prev.id == own) and {prev, last} or {last}, now) end
    end
end
W.pairedHooks[#W.pairedHooks + 1] = function(changed) if changed then SS.seen, SS.lines, SS.prev = {}, 0, nil end end
local tick = W.tick
function W.tick(...)
    if tick then tick(...) end
    if not (W.paired and W.eff and W.eff >= 3 and type(W.now) == "function") then return end
    pcall(SS.step, W.now())
end
end
end
