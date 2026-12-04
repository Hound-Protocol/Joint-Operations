# Test run 6: mapping, deeper pass (Probe 4-1A)

Date: 2026-12-04 · Tester: first outside tester · Kit: Probe 4-1A (Workbench 0.5.0, loader 0.0.7) · Windows x86_64, NVIDIA · Session 23 min 50 s, **ended cleanly** (`game closing`, 0 faults) · Previous run: [test run 5](2026-12-04-windows-mapping.md)

## Results
| Question | Result |
|---|---|
| Clean exit | **Yes.** First report made after a normal quit: the Workbench's quit-first check works, and the game notifies loaded DLLs on exit |
| Steam interfaces (R13 step 2) | **All nine available**, now including `SteamMatchMaking009` and `SteamMatchMakingServers002` (the name fix worked). Steam lobbies are usable from inside the game |
| Thread names | The game's audio runs on **Audiokinetic Wwise**: `AK::IOThread`, `AK::BankManager`, `AK::EventManager`. Also `NVFBCAsyncThread` (NVIDIA screen capture). The engine's own ~31 worker threads carry no names |
| Network at rest | No listening sockets at any time (title screen and free play). Outgoing web traffic: `public:443` from about 1:50 and `public:80` briefly. A pair of UDP ports opens and closes every 2 minutes (owner unknown; next probe tells game from Steam) |
| Steam networking inside the game | About 40 s after start, right after our interface lookup, ~29 UDP sockets open (ports 58583-58586, 64344-64375) and a `steamclient64.dll` thread starts. At exit Steam's own library logs `steamnetworkingsockets … Trying to close low level socket support, but we still have sockets open!`. **Reading: asking for the networking interfaces starts Steam's networking (relay pings) inside the game.** Good news for the transport; it also means the lookup is not purely passive, so later probes should not repeat it unless they test transport |
| Markers | **F10 works** (2 marks, beep confirmed), but both were pressed in the last minute, so the play timeline still has no landmarks |
| Debug output | Only Steam's two shutdown lines; the game itself still writes nothing |
| Stability | 23 min, 0 faults; working set 1.67 GB, private 5.3 GB, ~97-101 threads |

## Next
- Ask the tester to press F10 at each step during play (title, loading save, in control, mission loading, in control, Mother Base).
- **Probe 5 (R13 step 3):** a two-PC message test through `SteamNetworkingMessages002`, between two testers' games. This is the first probe that sends anything, so it needs both players' consent and runs only when both press a key.
- Proton: first run expected from the Linux tester.
