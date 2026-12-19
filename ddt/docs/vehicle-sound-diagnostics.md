# Vehicle sounds: the client hears nothing when the partner drives

Status: **cause UNKNOWN.** This change adds read-only diagnostics on both PCs. It does not start, stop or change any sound.
Nothing here has run in a game. Labels: CONFIRMED (read in source, or run on the host), OBSERVED (seen in a log), INFERRED, UNKNOWN.

## 1. Problem

When your partner drives a vehicle, you see it move but hear no engine, horn or other vehicle audio (lead's report,
2026-12-19). Not found in any issue, test run or doc before this change.

## 2. What is known

| Fact | Label |
|---|---|
| The driver's PC streams the vehicle's pose at 20 Hz (RIDE_FAST) and the other PC places its own copy of that vehicle with `SetPosition` every frame, 100 ms behind. | CONFIRMED (world_ride_pose.lua header and code) |
| That placement "neither mounts, dismounts, nor arms": the copy has no driver of its own. | CONFIRMED (same header) |
| No code in the vehicle Lua, the ride pose Lua or the vehicle mirror reads or sets engine, horn, RPM or any other vehicle sound state. | CONFIRMED (searched) |
| The game starts a vehicle's engine audio from the vehicle's own simulation: a driver, inputs, wheel speed. A copy that is only moved has none of that, so its engine stays silent. | INFERRED |
| Horn: the driver's input fires the horn on the driver's PC only; nothing sends it. | INFERRED |
| The mirror code ("replica ride") may attach the partner as a real driver in some cases. Which path is live in a normal game is not known from the source. | UNKNOWN |
| A game call that starts a vehicle's engine audio on a copy. | UNKNOWN: it needs a live game to find; not guessed here |

## 3. Most likely causes (INFERRED, in order)

1. The viewer's copy has no rider, so the engine audio never starts.
2. Even with a rider attached, the copy's inputs are idle (no throttle), so only an idle sound would play, or none.
3. The sound is started but muted or too far (the copy and the driver's puppet are placed 100 ms behind).

## 4. What this change adds

Lua, the new `lua/coop/world_ride_sound.lua` (spliced after `world_readback.lua`; `world_ride_pose.lua` has no room left under the
32000-byte chunk limit), both roles, a line every 2 s while a vehicle is being streamed (new state at once,
the same state again every 10 s, at most 60 per pairing, 100 characters each):

`event=ride_sound;role=viewer|driver;id=<vehicle id>;speed_mmps=<n|?>;moving=0|1;riders=<n|?>;engine_audio=unknown`

- `viewer`: the copy of your partner's vehicle on your PC. `riders` is the number of filled seats the game reports for that
  copy (`GetRiderId`, a read, already used by vehicle sync). Speed is from the last two pose samples.
- `driver`: your own vehicle, so the two PCs can be compared.
- `engine_audio=unknown` is fixed text: no sound state is read.

Reading the result: `role=viewer; moving=1; riders=0` fits cause 1. `riders=1; moving=1` points to cause 2 or 3. If the viewer
line never appears, no RIDE_FAST track reached that PC and the problem is not sound.

## 5. Tested

Host: `tests/world_ride_sound_lua_check.lua` (31 checks, Lua 5.1; written first, red, then green): speed from samples, rider
count, the line text, both roles, cadence, change at once, 10 s repeat, 60-line cap, a new pairing, a failing read or log, the
tick wrapper. `world_ride_pose` and its dependants are unchanged and still pass.
Not run: anything in a game.

## 6. What the lead or a tester does

Two PCs, same mission in free roam. Partner A drives a jeep for about 20 s, then stops, then gets out. Both PCs keep the logs.
On each PC, one block:

```bash
bash <<'EOF'
found=""
for root in "$HOME/.local/share/Steam" "$HOME/.steam/steam" "$HOME/.var/app/com.valvesoftware.Steam/.local/share/Steam" /var/home/*/.local/share/Steam; do
  d="$root/steamapps/common/MGS_TPP/mgs-coop"
  [ -f "$d/script-observer.log" ] && { found="$d"; break; }
done
[ -n "$found" ] || { echo "FAIL: no script-observer.log found (Windows: use the mgs-coop folder in the game folder)"; exit 1; }
echo "OK: log found"
out="$HOME/jo-vehicle-sound-$(date +%Y%m%d-%H%M).txt"
grep -E 'event=ride_sound|event=ride_fast' "$found/script-observer.log" | tail -200 > "$out" || true
n=$(grep -c 'event=ride_sound' "$out")
[ "$n" -gt 0 ] && echo "OK: $n ride_sound lines in $out" || { echo "FAIL: no ride_sound line. Was this build installed and a vehicle driven while paired?"; exit 1; }
echo "Write down which PC was the driver and what you heard. The lines hold no Steam ID, IP or user name."
EOF
```

On Windows, open `mgs-coop\script-observer.log` in the game folder and copy the `event=ride_sound` lines.

## 7. Next step (needs a live game)

If the lines show `riders=0` on the viewer: find, in a live game, the call that makes the copy's engine audio run (a rider
attach, or an engine start command on the vehicle object) and send the driver's engine on/off and horn as one small op with a
lab key, default off. Nothing of that is written: the right call is UNKNOWN.
