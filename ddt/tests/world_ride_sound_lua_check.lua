-- Vehicle sound diagnostics (issue #424): lua/coop/world_ride_sound.lua on top of world_ride_pose.lua, against a fake world.
-- Read-only log lines; no sound is started or changed. No game process.
-- Usage: lua51 world_ride_sound_lua_check.lua <world_ride_pose.lua> <world_ride_sound.lua>
-- Written first: without the module every check after the chunk size failed.
local checks = 0
local function check(value, why)
    checks = checks + 1
    if not value then error(checks .. ': ' .. why, 2) end
end
local W = {
    OP = {}, handlers = {}, stopHooks = {}, startHooks = {}, pairedHooks = {}, unpairedHooks = {}, paired = true, eff = 3, mission = 30010,
    epoch = 7, now = function() return 1000 end, tx = function() return true end, tick = function() end, tick32 = function(n) return n end,
}
local logs, riders = {}, {65535}
W.log = function(l) logs[#logs + 1] = l end
W.api = {send = function(id, cmd) if cmd.id == 'GetRiderId' then return riders end end}
local env = setmetatable({e = {MgsCoopWorld = W}}, {__index = _G})
local function load(path)
    local f = assert(io.open(path, 'rb'))
    local text = f:read('*a')
    f:close()
    check(#text:gsub('\r\n', '\n') <= 32000, path .. ' is within the 32000-byte world chunk limit')
    local chunk = assert(loadstring and loadstring(text, '=' .. path) or load(text, path))
    setfenv(chunk, env)
    chunk()
end
load(assert(arg[1]))
local R = W.ridePose
check(type(R) == 'table', 'world_ride_pose.lua is loaded')
check(W.rideSound == nil, 'the sound module is not there before its chunk')
load(assert(arg[2]))
local SS = W.rideSound
check(type(SS) == 'table', 'the sound module registers W.rideSound')

check(SS.speedMmps({{t = 0, x = 0, y = 0, z = 0}, {t = 100, x = 1000, y = 0, z = 0}}) == 10000, 'speed from the last two samples (mm/s)')
check(SS.speedMmps({{t = 0, x = 0, y = 0, z = 0}, {t = 100, x = 300, y = 0, z = 400}}) == 5000, 'speed uses the axes together')
check(SS.speedMmps({{t = 0, x = 0, y = 0, z = 0}}) == nil and SS.speedMmps({}) == nil and SS.speedMmps(nil) == nil, 'under two samples: no speed')
check(SS.speedMmps({{t = 100, x = 0, y = 0, z = 0}, {t = 100, x = 1, y = 0, z = 0}}) == nil, 'no time between samples: no speed')
check(SS.speedMmps({{t = 0, x = 0, y = 0, z = 0}, {t = 6000, x = 1, y = 0, z = 0}}) == nil, 'a gap over 5 s: no speed')
check(SS.riderCount({65535, 65535}) == 0 and SS.riderCount({65535, 12}) == 1 and SS.riderCount({1, 2, 3}) == 3, 'filled seats counted (65535 is empty)')
check(SS.riderCount(nil) == nil and SS.riderCount('x') == nil and SS.riderCount({65535, 'a'}) == nil and SS.riderCount({1.5}) == nil,
    'an unreadable rider list is nil')
check(SS.line('viewer', 25603, 10000, 0) == 'event=ride_sound;role=viewer;id=25603;speed_mmps=10000;moving=1;riders=0;engine_audio=unknown',
    'a line for a moving copy with no rider')
check(SS.line('driver', 25603, 100, 1) == 'event=ride_sound;role=driver;id=25603;speed_mmps=100;moving=0;riders=1;engine_audio=unknown',
    'a slow copy is not moving (500 mm/s)')
check(SS.line('viewer', 25603, nil, nil) == 'event=ride_sound;role=viewer;id=25603;speed_mmps=?;moving=0;riders=?;engine_audio=unknown',
    'unknown values print a question mark')
check(#SS.line('viewer', 26111, 2147483647, 15) <= 160, 'a line stays within the 160 characters W.log keeps')

-- step: both roles, 2 s cadence, a change prints at once, the same state every 10 s, 60 lines at most per pairing.
R.fast.localId = 25601
R.fast.tracks = {[25603] = {samples = {{t = 0, x = 0, y = 0, z = 0}, {t = 100, x = 1000, y = 0, z = 0}}}}
SS.step(10000)
check(#logs == 1 and logs[1] == 'event=ride_sound;role=viewer;id=25603;speed_mmps=10000;moving=1;riders=0;engine_audio=unknown',
    'the viewer logs the partner-driven copy with its rider count read from the copy')
SS.step(10500)
check(#logs == 1, 'not again within 2 s')
SS.step(12100)
check(#logs == 1, 'the same state 2 s later is not logged again')
riders[1] = 12
SS.step(14200)
check(#logs == 2 and logs[2]:find('riders=1', 1, true), 'a change (a rider sits down) is logged at once')
SS.step(25000)
check(#logs == 3, 'the same state is repeated after 10 s')
-- the driver: its own vehicle's speed from two reads 2 s apart
R.fast.tracks = {}
local y = 0
R.vehiclePose = function() y = y + 20000; return 0, 0, y, 0 end
SS.step(40000)
check(#logs == 4 and logs[4]:find('role=driver;id=25601;speed_mmps=?', 1, true), 'the driver\'s first read has no speed yet')
SS.step(42100)
check(logs[#logs]:find('role=driver;id=25601;speed_mmps=9524;moving=1;riders=1', 1, true), 'then its speed from the two reads (20 m in 2.1 s)')
R.fast.localId = nil
local n = #logs
SS.step(44200)
check(#logs == n, 'no vehicle, no line')
-- the cap
R.fast.localId = 25601
for i = 1, 100 do riders = {}; for k = 1, i do riders[k] = 12 end; SS.step(50000 + i * 2100) end
check(#logs == 60, "at most 60 lines per pairing, got " .. #logs)
-- a new pairing starts again
for _, f in ipairs(W.pairedHooks) do f(true) end
riders = {12}
SS.step(900000)
check(#logs == 61 and logs[#logs]:find('riders=1', 1, true), 'a new pairing logs again')
-- a failing read prints riders=?
for _, f in ipairs(W.pairedHooks) do f(true) end
W.api = {send = function() error('boom') end}
R.fast.localId = nil
R.fast.tracks = {[25603] = {samples = {{t = 0, x = 0, y = 0, z = 0}, {t = 100, x = 1000, y = 0, z = 0}}}}
SS.step(950000)
check(logs[#logs]:find('role=viewer;id=25603;speed_mmps=10000;moving=1;riders=?', 1, true), 'a failing read prints riders=?')
-- the tick wrapper: runs only while paired at level 3, and a failing step never escapes
local before = #logs
W.paired = false
W.tick()
check(#logs == before, 'not paired: no step')
W.paired = true
W.now = function() return 990000 end
SS.at = 0
check(pcall(W.tick), 'the tick wrapper does not raise')
check(#logs >= before, 'the tick wrapper may log')
W.log = function() error('log failed') end
SS.at = 0
check(pcall(W.tick), 'a failing log never escapes the tick')
print('world_ride_sound_lua_check: ' .. checks .. ' checks passed')
