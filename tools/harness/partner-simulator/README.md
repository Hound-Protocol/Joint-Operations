# Packline UDP peer (harness only)

Runs the loader's own Packline code (`native/loader/jo_packline.h`) over UDP on one PC: no game, no Steam, no Windows.
Two copies talk like two players: handshake, host-assigned slots, PING/PONG, 30 Hz movement, JOIN/LEAVE events and the
desync check. It can drop, delay and jitter its own packets. Nothing here ships in a release (contract C11, test harness).

## Run
```bash
bash tools/harness/partner-simulator/run_pair.sh 8 0 0 0       # 8 s, no loss: expect PASS
bash tools/harness/partner-simulator/run_pair.sh 10 15 40 30   # 10 s, 15% loss, 40 ms delay, 30 ms jitter: expect PASS
```
Arguments: seconds, loss percent, delay ms, jitter ms. Builds `pk_peer` with `g++` (needs `g++`, Linux). Uses local UDP ports 47001 and 47002.

```bash
bash tools/harness/partner-simulator/run_scenarios.sh          # about 1 minute: four scenarios
```
Scenarios: (1) a client quits and a new one starts, (2) a protocol mismatch gets a plain REFUSE and no movement,
(3) partners without the Events lane, (4) the client goes silent and the host drops it after 15 s and shows one player.

## What PASS means
Both peers joined, the lower Steam ID is host and slot 1, both rosters hold 2, each received at least 30 snapshots,
there is no desync mismatch and the link health is ok. It proves the Packline code works over a real socket with loss and
delay. It does **not** prove anything about Steam Networking Messages or the game.

## Options of `pk_peer`
`--me --partner --port --to` (required), `--seconds`, `--loss`, `--delay`, `--jitter`, `--build` (game build sum; a
different value is only logged), `--lane 0|1` (Events lane off or on), `--path circle|line|still`, `--leave-at SECONDS`, `--fake-protocol N` (the HELLO says protocol N), `--start-delay SECONDS`, `--silent-after SECONDS` (drop every packet after that time).
The last line on stdout is one JSON object per peer.
