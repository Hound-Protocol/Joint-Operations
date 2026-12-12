# Test harness: the real game, driven by a machine

Author: TrueMan, with Claude (AI agent) · Date: 2026-12-07 · Status: **Draft for review**. Phase 0 was run on 2026-12-07 with the unchanged loader and **passed** ([results](#phase-0-results)); nothing else is built. Proposes [ADR 0030](decisions/0030-test-harness.md) and contracts. Needs the lead's "go" before any loader change.

Today every probe answer waits for human testers: install, launch, play the steps, pack the zip, post it. A round takes hours to a day, and two-player answers need two people online at the same time. This plan describes a **harness**: the real game, in containers on the homelab, driven by scripts, that answers most probe questions in minutes. Human testers stay for what only they can give: many PCs, Windows, real networks, and judgement.

## Contents
1. [Goals and non-goals](#1-goals-and-non-goals)
2. [Feasibility](#2-feasibility)
3. [Architecture](#3-architecture)
4. [Steam login and licences](#4-steam-login-and-licences)
5. [Roadmap](#5-roadmap)
6. [Risks and fallbacks](#6-risks-and-fallbacks)
7. [ADR and contracts](#7-adr-and-contracts)
8. [Open questions for the lead](#8-open-questions-for-the-lead)
9. [Sources](#9-sources)

## 1. Goals and non-goals

### Goals
| # | Goal | Measured by |
|---|---|---|
| G1 | Run MGSV 1.0.15.4 with our loader in a container on the homelab, with no person at the keyboard | The loader log reaches the title screen and free roam |
| G2 | Drive the game with scripted input: menus, walking, the F11 routine, the probe keys | A probe's routine finishes with verdicts, unattended |
| G3 | Read the game's state while it runs, and assert on it (log lines, positions, link state) | A script fails with a clear message when a check fails |
| G4 | Produce the same report zip as a tester, so `probe_digest.py` and the test-run records work unchanged | `jo-workbench report` output from a harness run |
| G5 | Two-player link debugging without two people: first against a simulated partner, then two real games | The link, chat, pin and marker lines appear from both sides |
| G6 | Check a probe before it goes to testers: a "harness pass" becomes a step in the release routine | A smoke run per kit, under 15 minutes |

### Non-goals
- **Not a replacement for testers.** The harness is one Linux machine with one GPU. Windows, other GPUs, Steam Deck and real home networks still need people.
- **No game files leave the homelab.** No game files in the repository, in images, in a registry or in CI. Images are built locally and never pushed (rule 1).
- **No cloud or GitHub-hosted game runs.** GitHub CI cannot hold the game and never will.
- **Not a cheat or a bot for online play.** Everything runs offline from Konami (rule 3). The harness code never ships to testers or players.
- **No automatic memory writes now.** Writing into the game is a Probe 7 question with its own green light (ADR 0023 item 7). The harness gets a write command only after that, and only in harness builds.

## 2. Feasibility

Confidence key, as in our research notes: **confirmed** (primary source or our own test), **likely** (one credible source or strong inference), **unknown** (needs the spike).

### 2.1 Verdict per question
| Question | Verdict | Confidence | Main evidence |
|---|---|---|---|
| Can the game run headless on Proton in Docker? | **Yes, with the host's NVIDIA GPU.** Software rendering is a fallback that may be too slow for movement tests | likely (GPU), unknown (software speed) | §2.2 |
| Can we drive it with real input? | **Yes**, best from inside the process: a synthetic controller in our `xinput1_3.dll` stand-in, then raw input through the loader's existing `GetRawInputData` wrapper; X11 input (xdotool) for menus before the loader is ready | likely | §2.3 |
| Can we read (and later write) its memory? | **Yes.** Reading already works in the loader. A command server in the loader exposes it. Writing is technically easy and a policy question | confirmed (read), likely (write) | §2.4 |
| Can two game copies run on one host and link? | **Technically yes; licences decide.** Two real games need two Steam accounts that each own MGSV. One copy can test the link against a simulated partner | likely | §2.5, §4 |
| Does it stay clear of Konami? | **Yes, if we enforce it**: solo runs without network, link runs with Konami's domains blocked and every connection logged | likely | §2.6 |
| What could stop it all? | **Denuvo's activation limit** (MGSV has Denuvo Anti-tamper): changing Proton or CPU topology can lock the account out of the game for 24 hours | confirmed (Denuvo), likely (limit) | §2.7 F1, F2 |

### 2.2 Headless game on Proton in Docker
**What the host has** (checked 2026-12-07 from the dev container, read only):

| Item | Value |
|---|---|
| CPU | Intel Core i5-10400, 6 cores / 12 threads, AVX2 |
| RAM | 31 GB |
| GPU | NVIDIA GeForce RTX 3060 Ti, 8 GB, proprietary driver 580.173.02 |
| Docker | 29.6.2 on Fedora 43, cgroup v2, SELinux on, `nvidia` runtime registered |
| Shared with | Other services on the host that may use the same GPU |
| Dev container | No `/dev/dri`, no `/dev/uinput`: harness containers are started as **siblings** through the host's Docker, never inside the dev container |

**Rendering options:**

| Option | How | For | Against | Verdict |
|---|---|---|---|---|
| **C. NVIDIA GPU, Xvfb** | `--gpus all` (or CDI) with `NVIDIA_DRIVER_CAPABILITIES=all`; Xvfb display; DXVK (Proton's default) renders on the NVIDIA Vulkan driver and presents into Xvfb | Simplest; no driver inside the image beyond what the toolkit mounts; `xwd` screenshots work | Works in one user report, with tearing at high resolutions (F15); tearing does not matter for tests | **Try first** (cheapest) |
| **A. NVIDIA GPU, Xorg headless** | As C, but Xorg with the NVIDIA driver and a virtual screen (`nvidia-xconfig`, no monitor) | The way Steam-Headless does it (F16); no tearing | The NVIDIA user-space driver in the image must match the host's 580.173.02 exactly, and be rebuilt after every host driver update | **Primary if C fails** |
| **B. NVIDIA GPU, Gamescope headless** | `gamescope --backend headless -- %command%` | No X server to configure; Valve's compositor | Needs a GPU anyway (F13); NVIDIA support has been weaker than AMD's; screenshots go through Gamescope | Third choice |
| **G. Wayland headless (sway/wlroots, `WLR_BACKENDS=headless`, with Xwayland)** | Proton's game runs on Xwayland | No X server config | Not researched; Proton targets X11 here, and NVIDIA support in wlroots is weaker | Not chosen |
| **D. Software, Xvfb + lavapipe** | Mesa's software Vulkan; DXVK on the CPU | No GPU needed; fully reproducible | Very likely seconds per frame (F11); needs a recent Mesa; a renderer change may cost a Denuvo activation (F2) | **Fallback** for boot and menu checks only |
| **E. Software, WineD3D + llvmpipe** | `PROTON_USE_WINED3D=1`, OpenGL on the CPU | No Vulkan needed | Also slow; a different renderer from what testers use | Fallback to D |
| **F. Xvfb + VirtualGL** | OpenGL on the GPU, read back into Xvfb | Classic way for GL apps | Only for OpenGL, so only with WineD3D; DXVK is Vulkan | Not chosen |

No speed is measured yet. The spike measures it with the loader's own counters (§5, Phase 0).

**How the GPU reaches a game container.** The dev container never sees the GPU. The harness starts game containers as siblings through the host's Docker daemon, with `--gpus all` (or `runtime: nvidia` / CDI in compose), `NVIDIA_VISIBLE_DEVICES=<the 3060 Ti's UUID>` and `NVIDIA_DRIVER_CAPABILITIES=all` (F14). Same-path bind mounts let the container see the repository's built loader.

**Two games on one RTX 3060 Ti.** Both containers share the GPU like any two programs (F18). Budget: 1280×720, low settings, frame rate capped at 30 (enough for tests, and it halves GPU and CPU load). Expected under 3 GB of video memory each, leaving room for the host's other GPU users; measured in Phase 5 with `nvidia-smi`. The game does not use the video encoder, so other services' video encoding is not affected except through shared GPU time. CPU: a fixed CPU set per container (for example 4 threads each), which also keeps Denuvo's view of the CPU stable (F2).

**Steam and Proton in the container:**
- The game calls `SteamAPI_Init`, so a **full Steam client** must run in the same container, logged in. `steamcmd` can download the game but cannot stand in for the client (F4, F5). *(confirmed)*
- Proton is installed by Steam itself. Newer Proton runs inside the Steam Linux Runtime container (pressure-vessel), which needs user namespaces; Steam-Headless runs with `SYS_ADMIN`, unconfined seccomp and `/dev/fuse` (F16). Our minimum set is **unknown** and is a spike check; each privilege is the owner's approval, since the Docker daemon is root on the host.
- **Pin one Proton version** (not Experimental, which updates itself) because of Denuvo (F2).
- Steam starts MGSV through Konami's small settings launcher (Play button) *(likely, [launch-and-second-player.md](../research/launch-and-second-player.md))*. Whether a Steam launch option or a direct start of `mgsvtpp.exe` skips it, and what the first start asks (licence agreement, online agreement), is **unknown**: spike checks.

### 2.3 Real input
| Route | Where | Reaches the game? | Determinism | Verdict |
|---|---|---|---|---|
| **Synthetic controller** | Our `xinput1_3.dll` stand-in returns scripted stick and button values from `XInputGetState` | The game already reads the pad through it (6-0B rhythm, 6-2E pad blank) | Exact: stick values are numbers | **First choice** for movement (jog, slow walk, sprint, turn, camera) |
| **Raw input in the loader** | The loader already wraps the game's `GetRawInputData` (6-2E chat block). It could add key presses and mouse moves to the game's own raw input | Yes, but only when Windows hands the game a `WM_INPUT` message to fill; we would need a way to cause one | Good | Second, for keys the pad cannot press |
| **X11 input (XTest, xdotool)** | In the container's X display | Wine turns XTest events into Windows input, including raw input; mouse only as relative moves, and only while the game clips the cursor (F10) | Timing depends on the frame rate | **Menus and the title screen**, before the loader is ready |
| **uinput** | A virtual device in the kernel | Needs `/dev/uinput` from the host: root-level access | Good | Not chosen |
| **Windows `SendInput` from a helper exe** | Inside the Wine prefix | Goes the same way as XTest under Wine | Medium | Not needed |

One more reason to prefer the loader routes: the loader's own keys (F6 to F11) are read with `GetAsyncKeyState` and count only while the game window is in front. A headless display with no window manager may not have a "front" window. The command server (§3) calls the same functions directly, so the harness needs no keys for our own features. **But the routine itself also pauses while the game is not in front** (`pvTick(front)` sets `paused`), and the marker keys take `front` too. So the harness build can force "in front" (§3.4), and Phase 0 reads the `focus:` lines to see what Wine reports under Xvfb.

**Spike question:** does the game take pad input while it is in keyboard-and-mouse mode, and does it switch its on-screen prompts? *(unknown)*

### 2.4 Memory access
| Route | How | For | Against | Verdict |
|---|---|---|---|---|
| **In-loader command server** | The loader opens a TCP port on `127.0.0.1`; Wine's sockets are real Linux sockets, so a Linux program in the same container can connect | Reuses the loader's safe reads (`plRead`, `pvLiveRead`), the player object, named fields; one protocol for reads, input and asserts | A listening socket in the game is new (needs the ADR) | **Chosen** |
| Named pipe | Windows named pipe in the loader | Common on Windows | Wine's pipes are not visible to Linux programs; the harness would need a Windows helper | Not chosen |
| `process_vm_readv` / ptrace from Linux | Read the Wine process from outside | No loader change | Needs `CAP_SYS_PTRACE`; addresses must be found again from outside; nothing for input | Emergency tool only |
| Windows helper exe in the prefix | `ReadProcessMemory` from a second Wine process | Works under Wine | A second program to build and keep in step | Not chosen |

Reading is what the loader already does for every probe. The new part is only that a script, not a key, asks for it.

### 2.5 Two instances on a LAN
| Question | Answer | Confidence |
|---|---|---|
| CPU and memory for two games | Two MGSV instances plus two Steam clients fit in 12 threads and 31 GB with limits per container (for example 5 CPUs and 10 GB each), leaving room for the media stack | likely; measure in Phase 5 |
| One RTX 3060 Ti for two games | Two containers can share one NVIDIA GPU. 8 GB of video memory is the limit: at low settings and 1280×720 each game should need well under 4 GB | likely; measure |
| Steam networking between two containers | Steam Networking Messages works by Steam ID through Valve's relays, so two containers on one host link like two homes. Steam may also connect them directly (F8) | likely (the probe link already works between testers) |
| Same Steam account in both | **No.** Starting the game on a second computer ends the first session (F7), and both sides would have the same Steam ID, so the link could not tell them apart | likely |
| Family Sharing | **No** for two at once: one copy, one player at a time (F6) | confirmed |
| Two accounts that each own MGSV | **Yes**: the clean way | — |
| No second licence | Test the link logic against a **partner simulator** over a harness-only UDP transport (§3.6). Steam's own relay path then stays a job for real testers | design |

### 2.6 Konami, anti-cheat and online safety
- MGSV lists no anti-cheat, only Denuvo Anti-tamper (F1). Denuvo is copy protection: the loader already reads memory and uses the processor's watch (6-2A) without trouble, so reads are not the risk; activations are (F2). The real rule is our rule 3. **Nothing of ours may touch Konami's services**, and the harness must not make the *game* reach them either.
- The game tries to connect to Konami's server at the title screen by default. Players report playing offline by declining the online agreement, by Steam's offline mode, or by "disconnect" in the pause menu *([Steam forum](https://steamcommunity.com/app/287700/discussions/0/1319962514592398758), user reports, unverified on 1.0.15.4)*.
- **Solo runs:** the game container has **no network** (`--network none`) once Steam has logged in once; Steam runs in offline mode. Nothing can reach anyone. *(Unknown, spike check: whether Steam offline mode starts with no network at all, and whether Denuvo accepts a start without network. Denuvo activates online, so a fresh prefix or an expired activation may need one start with the network on. Denuvo's servers are not Konami's and may be allowed; Konami's stay blocked.)*
- **Link runs:** Steam must be online for Steam networking. The container uses a DNS sidecar (dnsmasq) that **blocks Konami's domains** and logs every lookup, and the loader's `net (…)` lines show every outgoing connection by category. A run fails if any Konami lookup was answered.
- **The loader stays dormant outside `mgsvtpp.exe`** as today (MGO never runs in the harness). Harness code adds a second gate (§3.5).
- **No firewall rules on the host.** The host also runs the media stack. Anything on the host is the owner's action, done by the owner.

### 2.7 External facts (web research, 2026-12-07)
| # | Fact | Confidence | Source |
|---|---|---|---|
| F1 | **MGSV uses Denuvo Anti-tamper** (the store page: "Incorporates 3rd-party DRM: Denuvo Anti-tamper"). No anti-cheat is listed | confirmed | [Steam store, app 287700](https://store.steampowered.com/app/287700/) |
| F2 | On Linux, Denuvo counts a change of Proton version (or of `WINE_CPU_TOPOLOGY`) as a new activation; about 5 a day, then a 24-hour lock-out. One tester's measurement on another game, no statement from the vendor. Whether a rebuilt container or a GPU change counts too is **unknown** | likely | [GamingOnLinux, May 2025](https://www.gamingonlinux.com/2025/05/denuvo-will-lock-you-out-of-games-on-linux-steamos-steam-deck-if-you-keep-changing-proton-versions/) |
| F3 | Minimum requirement: "NVIDIA GeForce GTX 650 (2GB) or better (DirectX 11 card Required)" | confirmed | Steam store |
| F4 | `SteamAPI_Init` needs a running, logged-in Steam client that owns the app, in the same user context. SteamCMD is for servers; games started from it fail with "Steam not found" | confirmed | [Steamworks: steam_api](https://partner.steamgames.com/doc/api/steam_api), [Valve wiki: SteamCMD](https://developer.valvesoftware.com/wiki/SteamCMD) |
| F5 | umu-launcher runs Proton without the Steam client, but the game would still need a logged-in client for `SteamAPI_Init` (Proton's `lsteamclient` forwards to the Linux `steamclient.so`) | likely | [umu-launcher](https://github.com/Open-Wine-Components/umu-launcher) |
| F6 | Steam Families: one copy is played by one person at a time; two copies allow two at once | confirmed | [Steam Families FAQ](https://help.steampowered.com/en/faqs/view/054C-3167-DD7F-49D4) |
| F7 | One account, two computers: starting the game on the second ends the first session. Community reports only, no Valve page found | likely | user reports |
| F8 | Steam networking relays by default and connects directly "when appropriate"; its ICE settings have an option for private (LAN) addresses | confirmed | [Steamworks: networking](https://partner.steamgames.com/doc/features/multiplayer/networking), GameNetworkingSockets `steamnetworkingtypes.h` |
| F9 | Open-source GameNetworkingSockets: BSD-3, "Steam is not needed", `ConnectByIPAddress` over plain UDP; relay and Steam sign-in are Steam-only | confirmed | [GameNetworkingSockets](https://github.com/ValveSoftware/GameNetworkingSockets) |
| F10 | X11 XTest input creates XInput2 raw events (also in Xvfb), and Wine's X11 driver turns them into raw input. Use *relative* mouse moves (`xdotool mousemove_relative`); Wine reads raw mouse motion only while the cursor is clipped. Proton's Wine may differ | likely (source read, not tested) | X server `Xext/xtest.c`, `dix/getevents.c`; Wine `winex11.drv/mouse.c` |
| F11 | Software Vulkan (Mesa lavapipe) offers the Vulkan 1.3/1.4 features DXVK needs, **in current Mesa**; older distribution Mesa (for example Debian 12) is likely too old for the newest DXVK. No frame-rate reports exist for DX11 games on it; a DXVK maintainer: "don't expect it to work properly". A 2021 test of DOOM (2016) on lavapipe ran at 5–6 seconds per frame | confirmed (features), likely (speed) | Mesa `Lexicon/features.txt`, [DXVK #2351](https://github.com/doitsujin/dxvk/issues/2351), [Airlie's blog, 2021](https://airlied.blogspot.com/2021/04) |
| F12 | Current versions: Proton 11.0-3, DXVK 3.2 (late November 2026). Which DXVK Proton 11 bundles: not checked | confirmed (releases) | GitHub releases |
| F13 | Gamescope's headless backend still needs Vulkan, in practice a GPU | likely | Gamescope fork PR notes |
| F14 | NVIDIA in containers: `NVIDIA_DRIVER_CAPABILITIES` must include `graphics` (Vulkan, OpenGL) and `display` (X11); the default is only `utility,compute`. The toolkit mounts the Vulkan ICD at `/etc/vulkan/icd.d/nvidia_icd.json` (some loaders look elsewhere; set `VK_ICD_FILENAMES`) | confirmed | [NVIDIA container toolkit docs](https://docs.nvidia.com/datacenter/cloud-native/container-toolkit/latest/docker-specialized.html), [toolkit #191](https://github.com/NVIDIA/nvidia-container-toolkit/issues/191) |
| F15 | NVIDIA Vulkan presenting into **Xvfb** works in one user report (games under Wine, with tearing at high resolutions); Xorg with the NVIDIA driver had none | likely (one report) | [NVIDIA forum](https://forums.developer.nvidia.com/t/screen-tearing-with-games-on-linux-using-wine-steam/323161) |
| F16 | Steam-Headless installs the host's exact NVIDIA user-space driver into the container (no kernel module) and runs Xorg on it; without a GPU it uses the dummy Xorg driver. Its compose files ask for `/dev/fuse`, `/dev/uinput`, `SYS_ADMIN`, `NET_ADMIN`, unconfined seccomp and AppArmor, and host networking | confirmed (source read) | [docker-steam-headless](https://github.com/Steam-Headless/docker-steam-headless) |
| F17 | Wolf (Games on Whales) needs NVIDIA driver 530.30.02 or newer with `nvidia-drm modeset=1`, and toolkit 1.16 or newer (or a driver volume) | confirmed | [Wolf quickstart](https://games-on-whales.github.io/wolf/stable/user/quickstart.html) |
| F18 | Several containers can share one GPU like any processes. Video memory for two MGSV instances plus the host's other GPU users on 8 GB: no data | confirmed (sharing), unknown (memory) | [NVIDIA container FAQ](https://nvidia.github.io/container-wiki/toolkit/faq.html) |
| F19 | Players report playing MGSV offline by declining the online agreement, Steam offline mode, or "disconnect" in the pause menu. Old reports (2015–2017), not checked on 1.0.15.4 | unknown | [Steam forum thread](https://steamcommunity.com/app/287700/discussions/0/1319962514592398758) |

**What the research changes:**
- **Denuvo (F1, F2) is the biggest practical risk.** Every Proton change, CPU topology change, and perhaps every fresh container, may use up an activation. The harness pins one Proton version, keeps the Wine prefix on a persistent volume, pins the container's CPU set, and never switches between GPU and software rendering casually. The software test in Phase 0 runs last, once, in its own prefix.
- **Steam must run as the full client** (F4, F5). Steam-Headless shows it can be done in Docker, but with broad privileges (F16). Our image aims for fewer; which ones Steam's runtime really needs is a spike question, and each one is the owner's approval.
- **Software rendering is very likely too slow** for anything past the menus (F11). The GPU is the route.

## 3. Architecture

### 3.1 Picture
```
 Dev container (Codeman)                       Homelab host: Docker daemon, RTX 3060 Ti
 ┌─────────────────────────┐                   ┌───────────────────────────────────────────────────────┐
 │ jo-harness CLI          │  docker compose   │ network: jo-harness-net (bridge)                       │
 │  scenarios/*.toml       │──────────────────▶│                                                        │
 │  run → report → digest  │  docker exec      │  ┌───────────────── game container "a" ─────────────┐ │
 │ tools/probe_digest.py   │◀──────────────────│  │ Xorg (NVIDIA) or Xvfb  :1   x11vnc (owner only)  │ │
 └───────────┬─────────────┘  results, zips    │  │ Steam client (logged in, volume steam-a)          │ │
             │                                 │  │  └ Proton ─ mgsvtpp.exe                           │ │
             │ same-path bind mount            │  │       ├ dinput8.dll  (HARNESS build)              │ │
             ▼                                 │  │       │   command server 127.0.0.1:47700 ◀──┐     │ │
 /mnt/cache/.../Joint-Operations               │  │       │   log, reads, routine, link          │     │ │
   native/loader/out/dinput8-harness.dll       │  │       └ xinput1_3.dll (HARNESS build)        │     │ │
   harness/  (Dockerfile, compose, scenarios)  │  │            synthetic controller              │     │ │
                                               │  │ harness agent (Linux) ───────────────────────┘     │ │
                                               │  │   xdotool, xwd → PNG, log tail, report zip         │ │
                                               │  └────────────────────────────────────────────────────┘ │
                                               │  ┌──────────── game container "b" (Phase 5) ─────────┐ │
                                               │  │ same, second Steam account, volume steam-b        │ │
                                               │  └────────────────────────────────────────────────────┘ │
                                               │  ┌── dns sidecar (dnsmasq): blocks Konami, logs all ─┐ │
                                               │  └────────────────────────────────────────────────────┘ │
                                               │  ┌── partner simulator (Phase 4, no game, no Steam) ─┐ │
                                               │  │ python3 stdlib, speaks the link's test transport  │ │
                                               │  └────────────────────────────────────────────────────┘ │
                                               │  Game files: /opt/jo-harness/games (NOT under the     │
                                               │  Syncthing folder, never in an image)                 │
                                               └───────────────────────────────────────────────────────┘
```

### 3.2 Components
| Component | Language, place | What it does | Ships to testers? |
|---|---|---|---|
| **Game image** `jo-harness-game` | `harness/docker/Dockerfile` | Debian or Steam runtime base, Steam client, Xorg-NVIDIA or Xvfb, xdotool, x11vnc, ImageMagick, the harness agent. No game files, no credentials. Built locally, never pushed | No |
| **Compose file** | `harness/docker/compose.yml` | Game containers a and b, DNS sidecar, simulator, volumes, CPU and memory limits, GPU reservation | No |
| **Harness loader build** | `native/loader`, built with `-DJO_HARNESS` to `out/dinput8-harness.dll` | The normal loader plus the command server, synthetic input hooks and (later) allow-listed writes | **Never** |
| **Harness controller build** | `native/xinput`, `-DJO_HARNESS` to `out/xinput1_3-harness.dll` | Returns the command server's stick and button values | **Never** |
| **Harness agent** | Rust, in the image | Runs inside a game container: talks to the command server on loopback, runs xdotool, takes screenshots, tails logs. The CLI reaches it through `docker exec` | No |
| **jo-harness CLI** | Rust, `workbench/src/bin/jo-harness.rs` (reuses `core.rs`: install, report, VDF reading). Needs a small split of the Workbench into `lib.rs` plus the two programs, and `required-features = ["harness"]` so the normal Windows and Linux builds never build it | `up`, `login` (opens the owner's VNC), `run <scenario>`, `report`, `down`. Calls the install and report logic directly | No (not in `package.sh`) |
| **Scenarios** | `harness/scenarios/*.toml` | Steps and checks per probe, kept next to `workbench/probes/<probe>.md` | No |
| **Partner simulator** | Python 3 stdlib, `tools/partner_sim.py` | Plays the partner over the test transport: position, chat, pin, quality test | No |

Why Rust for the CLI: the Workbench is Rust, and `core.rs` already finds the game, installs, writes `jointops.ini`, builds the report zip and scrubs it. Rust is not installed in the dev container; builds run in a `rust` container with the same-path bind mount, as the release builds can. A Python prototype of the agent is fine for the Phase 0 spike only.

**Install order in a harness container** (the Workbench would otherwise fight the harness DLL: it backs up a `dinput8.dll` it does not know, repairs the game folder and updates an older loader by itself):
1. `jo-workbench install --game …` from the command line, with `JO_NO_UPDATE_CHECK=1`.
2. Then copy `dinput8-harness.dll` and `xinput1_3-harness.dll` over the installed files, and write `JointOps\harness.ini`.
3. Never run the Workbench window in a harness container. `jo-workbench report` (command line) is fine: it only reads.

A **Workbench "Lab" panel** (start a scenario, see the live state) is possible later behind a cargo feature that tester builds never enable. It is not needed for the first phases.

### 3.3 The command protocol
One TCP connection to `127.0.0.1:<port>` inside the game container (port from `harness.ini`, default 47700). One JSON object per line, UTF-8.

**Handshake:** the first line must be `{"cmd":"hello","token":"…"}`. The token is a random value the harness agent writes into `JointOps\harness.ini` before launch; it is not a secret of anyone's account, only a guard against other programs on the loopback.

Requests carry an `id`; replies echo it with `ok` and data or `error`. The loader can also push events (`{"ev":…}`) without an `id`.

| Command | Phase | Effect | Kind |
|---|---|---|---|
| `hello` | 2 | Loader, probe, build check, Steam state, harness flags | read |
| `state` | 2 | Display mode, focus, loads seen, player object found, routine step, link state, partner field | read |
| `wait` `{"log": "<regex>", "timeout_s": n}` | 2 | Replies when a new `jointops.log` line matches | read |
| `mark` `{"text": "…"}` | 2 | Same as F10, with the text in the log line | log only |
| `routine` `{"do": "start"\|"skip"\|"reset"}` | 2 | Same as F11, F11-skip and F6 | same as keys |
| `link` `{"do": "begin"\|"cancel", "partner": "…", "search_s": n}` | 2 | Same as F9 | same as keys |
| `read` `{"name": "player.pos"\|"player.facing"\|"camera"\|"field"…}` | 2 | Named reads the loader already makes | read |
| `peek` `{"module": "exe", "rva": "0x…", "len": n}` | 2 | Raw read, at most 4 KB, only where `VirtualQuery` says readable (as `plRead`) | read |
| `pad` `{"lx", "ly", "rx", "ry", "lt", "rt", "buttons", "ms"}` | 3 | Synthetic controller state for `ms` milliseconds, then rest | **input** |
| `key` `{"vk": "…", "ms": n}` | 3b | Raw-input key press through the loader's wrapper | **input** |
| `write` `{"name": "…", "value": …}` | 6 | Allow-listed fields only, each logged | **write**, Probe 7 rules |
| `quit` | 2 | Asks the game window to close (`WM_CLOSE`) | same as Alt+F4 |

Screenshots are not taken by the loader. The agent takes them from the X display (`xwd -root | convert xwd:- shot.png`) and checks regions with Pillow (for example: is the HUD banner there). Exact image comparison is avoided: game frames differ from run to run.

**A scenario**, for example the 6-2I solo check (a sketch of the format):
```toml
probe = "6-2I"
report = true
digest = true
steps = [
  { wait_log = "steam: Steam API is up", timeout_s = 180 },
  { x11_keys = ["Return"] },                              # title screen
  { wait_log = "LOAD \\d+ end", timeout_s = 300 },
  { routine = "start" },
  { pad = { ly = 0.0 }, ms = 8000 },                      # STAND STILL
  { pad = { ly = 0.7 }, ms = 8000 },                      # JOG FORWARD
  # … the routine's other steps, timed from kPv in jo_prove.h
  { wait_log = "probe6: verdict player object", timeout_s = 120 },
]
checks = [
  { read = "player.pos", changed_since_step = 4 },
  { log_absent = "crash: UNHANDLED" },
]
```

### 3.4 What changes in the loader
| Change | Today's rule | Needs |
|---|---|---|
| Command server on loopback (reads, waits, marks, routine and link commands) | Observation only. Reads are allowed; a listening socket is new | ADR 0030 |
| "Game in front" forced to true (`[harness] front=1`), so the routine does not pause on a display without a window manager | Changes only our own logic | ADR 0030 |
| Synthetic controller in the xinput stand-in | The 6-2E exception lets us *blank* input while the chat is open; *adding* input is new | ADR 0030, lead's approval |
| Raw-input keys through the `GetRawInputData` wrapper | As above | ADR 0030, lead's approval |
| Harness-only UDP test transport behind `JoLink` | Link messages go through Steam only today | ADR 0030; fits ADR 0003's direct path |
| Allow-listed memory writes | Writes need their own green light (ADR 0023 item 7, Probe 7) | ADR 0030 **and** the Probe 7 green light |

All of these live in `#ifdef JO_HARNESS` blocks. The tester loader is built from the same files without the flag and **does not contain the code at all**.

### 3.5 Gates: harness code never reaches testers
1. **Compile time.** `build.sh` builds the normal `dinput8.dll` (reproducible, hash pinned, as today) and, only with `--harness`, `dinput8-harness.dll`. The Workbench embeds only the normal file; `package.sh`, `workbench.yml` and `release.py` never touch the harness file. `KNOWN_JO_LOADERS` never lists a harness hash.
2. **A check in the publishing run.** `workbench.yml` (which builds the published loader; `checks.yml` builds nothing native) gains one step: the loader it publishes must not contain the string `harness:`.
3. **Run time, three conditions**, all needed: the process is `mgsvtpp.exe` (as today), `JointOps\harness.ini` has `[harness] enabled=1`, and the environment variable `JO_HARNESS=1` is set (the container sets it; a tester's Steam does not).
4. **Visible.** A harness loader logs `harness: ON (build …, port …)` as its second line, puts `HARNESS` in the HUD watermark, and its version reads `0.14.0+harness`. A report from it can never pass for a tester's report.
5. **Loopback only.** The server binds `127.0.0.1`, never `0.0.0.0`.

### 3.6 Two-player testing, in three steps
| Step | Setup | Licences | Tests |
|---|---|---|---|
| **1. Partner simulator** | One game container plus `partner_sim.py`. The harness loader's `JoLink` sends over a UDP test transport (`[link] transport=udp`, harness builds only) instead of Steam | One copy | Our link logic: position sharing, field check, chat, pin, marker maths, quality counters, reconnects, bad networks (`tc netem` in the container's network) |
| **2. Two games, test transport** | Two game containers, the test transport between them | Two copies (two accounts) | Two real games: markers on screen, distance from both sides, timing |
| **3. Two games, Steam** | Two game containers, Steam Networking as testers use it | Two copies | The real Steam path end to end, including relays |

Step 1 also covers most of contract C11's goal ("test multiplayer on one PC") without a mock Steam DLL. A mock `steam_api64.dll` would have to answer every Steam call the game makes, and replace a Valve file in the game folder; it stays a later option (§6).

### 3.7 Records, probes and releases
- A harness run writes the **same report zip** (`JO-Report_Probe-<probe>_harness-<scenario>_<time>Z.zip`, tester name `harness-a`) through `core.rs`, so `probe_digest.py` and `probe_map.py` work as they are.
- Results are recorded in `research/test-runs/<date>-harness-<topic>.md`, the usual format, with the rig line: "Tester: harness (automated), container a, Proton <version>, GPU or software, scenario <name>". Harness findings are marked as such in sitreps.
- **Release routine:** before `release.py publish`, run the probe's scenario on the harness build of the same commit. A fail blocks the release; a pass does not replace testers (Windows and real networks stay untested by the harness). Later, `release.py` can show the last harness result.
- Probe timing (`probe-plan.ini`) can be tuned on the harness first: for example `routine_scale` for shorter steps.

### 3.8 CI
- GitHub's hosted runners cannot hold the game. Only the homelab can run it.
- **Do not attach a self-hosted runner to this public repository** for pull requests: a pull request from a fork could run code on the homelab. If CI is wanted later: a runner limited to `workflow_dispatch` on `main`, in its own container without the Docker socket, or a runner on a private mirror.
- **Recommended now:** run the harness from the dev container by hand or on a timer, and paste the result into the pull request.

## 4. Steam login and licences

### 4.1 Rules
- **Secrets never pass through an agent** (rule 4). The agent never asks for, reads, copies or prints a password, Steam Guard code, login token, `config.vdf`, `loginusers.vdf` tokens, `ssfn*` files or the Steam volumes.
- The harness never puts the Steam volume into a report. `core.rs` already scrubs reports; the harness adds a check that no file from the Steam folder is in the zip.

### 4.2 The owner's login, once per account
1. The agent starts the game container with Steam on its display and `x11vnc` bound to the host's `127.0.0.1` (or the tailnet only), with a VNC password the **owner** sets with `read -s` on the host.
2. The owner opens the VNC view **on their own machine**, types the account name and password into Steam, approves Steam Guard on their phone, and ticks "remember me".
3. Steam keeps its login in the named volume `jo-steam-a`. The container can restart without a new login, until Steam asks again.
4. The owner downloads MGSV in the same view (or copies an existing install into `/opt/jo-harness/games`, see 4.4), sets the launch option, and turns off automatic updates for the game.
5. The agent never runs `steamcmd +login` with a password on the command line. If the owner wants steamcmd, they run it themselves.

### 4.3 Licence options for a second game
| Option | Two games at once? | Clean? | Note |
|---|---|---|---|
| Same account in both containers | No | — | Steam allows one session per account; the link also needs two Steam IDs |
| Family Sharing (Steam Families) | No | — | One person at a time per copy |
| **Second account with its own copy of MGSV** | Yes | Yes | The owner buys it, or a team member lends a test account they own (their own login, typed by them) |
| One copy + partner simulator | One game | Yes | Covers our link logic; not Steam's relay path |
| Offline/LAN without Steam | — | — | The game itself needs Steam running; our test transport covers the LAN part |

**Recommendation:** start with one copy and the simulator (Phases 0 to 4). Buy or borrow the second licence only when Phase 4 works and two real games are the next question.

### 4.4 Game files
- One read-only copy of the game in `/opt/jo-harness/games/base`, and a per-container writable layer (an overlay mount) so each container has its own `JointOps` folder and settings. Or two plain copies (twice the disk).
- **Never under the Syncthing projects folder**: it syncs to the laptop, and the repository must never see game files.
- Steam's own copy and the build pin: the harness refuses to start when `mgsvtpp.exe`'s hash is not `085c2f82…` (the loader's build check already logs it).

## 5. Roadmap
Efforts in agent-days of work, with the owner's time listed separately. Each phase ends with a short write-up in `research/test-harness.md` (the R8 deliverable).

### Phase 0: the spike (smallest test that proves or kills the idea)
**Question:** does MGSV with our current, unchanged loader reach the title screen in a container on this host, and how fast does it run?

| Step | Detail |
|---|---|
| 1 | Build one image locally (recent Debian or Steam runtime base, Steam client, Xvfb, xdotool, x11vnc, ImageMagick). Run it as a sibling container with `--gpus all`, `NVIDIA_DRIVER_CAPABILITIES=all`, a fixed CPU set, volumes for Steam and the game. Start with the fewest privileges; add only what Steam's runtime asks for, each with the owner's OK. Check `vulkaninfo` sees the 3060 Ti |
| 2 | Owner logs in through VNC (§4.2), installs MGSV, picks **one pinned Proton version**, sets the Workbench's launch option. The agent runs `jo-workbench install --game …` |
| 3 | Launch through Steam. Click through Konami's launcher and the first-start prompts with xdotool (or the owner, once, through VNC). Watch `jointops.log` |
| 4 | If Xvfb cannot present NVIDIA's Vulkan: Xorg on the NVIDIA driver (matching 580.173.02); then Gamescope headless |
| 5 | Only if the lead wants the number, and only last: software rendering (lavapipe), in its own prefix, accepting that it may cost a Denuvo activation |

**Pass:** `jointops.log` shows `platform: Wine/Proton …`, `display: …`, `steam: Steam API is up`, `rhythm:` lines and a `LOAD … end`, and an `xwd` screenshot shows the title screen. **Speed:** the `rhythm:` lines (controller polls per second, about the game's frame rate) give frames per second without any new tool. **Also recorded:** the `focus:` lines (does Wine count the game as in front with no window manager?), which privileges Steam needed, whether the game started with the network off, and the `net (…)` lines (no unexpected public connections).

**Kill or fall back:**
- No title screen in 10 minutes with the GPU, after the three display options: the container route is dead for now; go to a physical test PC or a VM with a passed-through GPU (§6).
- With the GPU, under 20 frames per second in free roam at 1280×720: movement tests are unreliable; look at the display option first, then a physical PC.
- A Denuvo lock-out during the spike: stop, wait 24 hours, and change nothing about Proton or the CPU set afterwards.
- Software rendering under 5 frames per second at the title: software is boot-checks only.
- Steam cannot run in the container at all (pressure-vessel): try `--security-opt` options the owner approves, then a VM.

Effort: 1 to 2 agent-days; owner 30 minutes (login, download).

#### Phase 0 results
Run on 2026-12-07 on the homelab host, one container (`jo-harness-a`), the published Probe 6-2J loader (0.15.0, unchanged), Proton Experimental `experimental-11.0-20261203b`, game build 1.0.15.4 (hash checked). Nothing was committed, and no game file left the container volume.

**Verdict: the idea works. The kill rules did not trigger.**

| Question | Result |
|---|---|
| Title screen on the GPU in a container? | **Yes**, at 1280×720, on the RTX 3060 Ti, with Xvfb. Xorg and Gamescope were not needed |
| Our loader under Proton in the container? | **Yes**, unchanged. The log shows `platform: Wine/Proton 11.0`, `steam: Steam API is up`, build 1.0.15.4, the HUD, load markers and the controller counter |
| Speed | About **60 controller reads a second**, 99% of gaps under 17 to 20 ms, no stalls, in the title screen, the loads and 18 minutes in the world (a helicopter scene). Free roam itself is **not measured yet**. GPU use 19%, video memory 2 GB (two games would fit on this card) |
| Loading | First start 24 s; later starts 3 to 5 s. The first Steam launch spent about 90 s building shaders and the Wine prefix |
| Container privileges | Only `seccomp=unconfined` and `apparmor=unconfined` (Steam's sandbox needs user namespaces). Not privileged, no extra capabilities, no `/dev/fuse` |
| Display | Xvfb at 1280×720 works. 1920×1080 made VNC slow; the VNC server needed `-noxdamage -wait 10 -defer 10` |
| Game online at first start? | The game tries Konami's server by itself ("Logged in to server"). With the block below it says "Failed to log in to server" and goes on |
| Konami block | A DNS allow-list sidecar (`jo-dns`, Steam names only) plus a host rule that drops DNS from the container to any other server. Konami names are refused. **Not covered:** a hard-coded IP address. Open sockets were Steam's CDNs and Steam's own server only |
| Keyboard | Works **once the game window has X input focus**. With no window manager nothing sets it, so Wine gives the game no raw input. `xdotool windowfocus <game window>` fixes it; `tools/harness/focus-keeper.sh` keeps it. Menu clicks (window messages) worked even without focus |
| Mouse movement (look) | **Does not work** through VNC or `xdotool`: the game reads the mouse through Raw Input and the X test events do not reach it (not proven). Needs the loader route (Phase 3 or 3b) |
| `focus:` lines | The F11 routine was not run. Whether "game in front" is true with the focus keeper is still to be checked |
| Denuvo | One start per run, no lock-out seen. The container was recreated several times **before** the first game launch (to add Steam's permissions); after the first launch it was never recreated. Its Wine prefix and Steam folder are in a volume |

Things learned that change the plan:
1. **Phase 3 is less urgent for keys.** `xdotool` plus window focus drives menus and keys. Mouse look and the controller still need the loader (Phase 3 or 3b).
2. **Click first, then hold the key.** In menus a bare `xdotool key Return` was ignored; a mouse click, then `keydown`, 0.25 s, `keyup` worked.
3. **Steam needs `dbus-launch`** (package `dbus-x11`) in the image, or the client exits right after its update.
4. **The saved game starts in a helicopter scene.** It shows "Overall Completion 1%" on the title screen but the iDroid shows GMP 230,480. The scene accepts the iDroid (E) and nothing else we tried by keyboard. How to reach free roam is open (question 12).
5. **A typo in the Steam launch option** (`xinout1_3`) cost one run: the Workbench's xinput stand-in did not count. The Workbench could check the option text (the Linux install check reads it already).
6. **Killing the game:** use `docker exec <container> pkill -TERM -f 'S:.steamapps.common.MGS_TPP.mgsvtpp.exe'` (no shell around it, or the pattern kills the shell). It is a hard stop; the log ends without a closing line. A menu quit from inside the game is better for tests that need a clean log.
7. **Where the files are:** `tools/harness/` (Dockerfile, entrypoint, compose, `net-lock.sh`, `focus-keeper.sh`, `dns/`). The state is in `/opt/codeman-docker/harness-state` on the host, outside Syncthing and the repository.
8. **`net-lock.sh` has to be run again** after the container restarts (Docker rewrites its resolver file) and after a host reboot (the firewall rules are not saved).

Not yet checked: the F11 routine and its "game in front" pause, free roam speed, a second game, and anything with Xorg or Gamescope (not needed so far).

### Phases 1 to 6
| Phase | What | Acceptance criteria | Effort | Needs |
|---|---|---|---|---|
| **1. Solo smoke, no loader change** | Image, compose, DNS sidecar, `--network none` for solo runs, Python agent prototype, xdotool for menus, screenshot, report through `jo-workbench report`. Scenario: boot → title → load save → free roam → quit | One command runs it; 5 runs in a row pass; report zip goes through `probe_digest.py`; DNS log shows no Konami answer; run time under 10 minutes | 3–5 days | Phase 0 pass |
| **2. Command server (read side)** | ADR 0030 accepted. `-DJO_HARNESS` build of the loader; `hello`, `state`, `wait`, `mark`, `routine`, `link`, `read`, `peek`, `quit`; Rust `jo-harness` CLI and agent | Tester loader's hash unchanged by the change; CI string check in place; scenario starts the routine by command and waits on log lines; 3 runs equal | 4–6 days | Lead's go on ADR 0030 |
| **3. Synthetic controller** (keys already work with `xdotool` plus window focus, see Phase 0 results; mouse look does not) | Harness xinput build; `pad` command; the F11 routine driven by scripted sticks | The 6-1A/6-2x routine finishes unattended with POSITION and FACING verdicts in 3 of 3 runs; steps never "repeat" | 3–4 days | ADR 0030 input clause |
| **3b. Raw-input keys** (if needed) | `key` command through the `GetRawInputData` wrapper | Keys like T, Y, Ctrl+Alt+P work without X11 focus | 2–3 days | As 3 |
| **4. Partner simulator** | UDP test transport in `JoLink` (harness only); `tools/partner_sim.py`; `tc netem` profiles (C12) | The 6-2I pin, chat, marker and quality lines appear with the simulator; a 5% loss profile shows in the QUALITY line | 4–6 days | Phase 2 |
| **5. Two real games** | Second account and licence; container b; Steam path and test transport | A link test from both sides in one command; both report zips; distance lines agree within 1.5 units | 3–5 days | Second licence, owner's login |
| **6. Writes** | `write` command, allow-listed fields | Only after the Probe 7 green light | — | Probe 7, ADR 0023 item 7 |
| **7. Workbench Lab panel** (optional) | Live state and scenario buttons in a Lab build of the Workbench | Lab build never published | 3–4 days | Phases 2–3 |

Total to Phase 4: about 15 to 24 agent-days, spread over the probe work. The order can change: if Phase 0 shows a slow game, Phases 2 and 4 (no movement needed) come before 3.

## 6. Risks and fallbacks
| Risk | Likelihood | Effect | Fallback |
|---|---|---|---|
| **Denuvo locks the account out** after Proton, CPU or container changes (F2) | Medium | No game for 24 hours | One pinned Proton, persistent prefix, fixed CPU set; no casual switching; rebuild images without touching the prefix volume |
| NVIDIA Vulkan will not present on a headless display in the container | Low to medium (F15) | No GPU speed | Xorg with the NVIDIA driver (matching 580.173.02), then Gamescope; then a VM with the GPU, or a physical test PC |
| Software rendering far too slow | High | Only boot checks without GPU | Keep the GPU route; use software only for title-screen smoke tests |
| Steam client or pressure-vessel refuses to run in Docker | Medium | No game | Owner-approved security options; a full VM (KVM) on the host or another PC |
| The GPU is busy with other services on the host | Medium | Slow or failed runs | Run at quiet hours; container limits; ask the owner which jobs may share the GPU |
| Host driver update breaks the image's Xorg driver | Medium | Image rebuild | Pin the image's driver to the host's version; rebuild after every host driver update (part of the runbook) |
| Proton or the game updates itself | Medium | Different results | Pin the Proton version (not Experimental); game updates off; the build pin catches a new exe |
| Harness runs and the lead's own testing on the same account | High if one account is used | A harness start ends the lead's game session elsewhere (F7); the homelab may count as another Denuvo machine | Agree times; better, a separate account for the harness |
| Steam asks for a new login | Low to medium | Runs stop | The owner logs in again through VNC; the harness reports "login needed" and stops |
| Konami's launcher or prompts block automation | Medium | Manual first start | Owner clicks once through VNC; then xdotool; spike finds a direct start |
| Game reaches Konami despite the block (fixed IP) | Low | Rule 3 | Solo runs have no network at all; link runs: the loader's `net` lines and the DNS log are checked; any unknown public connection fails the run |
| Harness code leaks into a tester build | Low | Policy breach | Compile-time flag, CI string check, separate file name, hash pin |
| Harness results differ from Windows testers | Certain for some questions | False confidence | Harness results are labelled; Windows stays a tester job |
| Pad input not taken in keyboard mode | Medium | Phase 3 slower | Raw-input keys (3b) or xdotool |
| Steam account flagged for automation | Low | Account trouble | Only our own game, offline from Konami, no Steam API calls beyond what testers' loaders make; low run counts |

**Last-resort fallback:** a small physical Windows or Linux PC (or the owner's desktop) with the same harness agent, but no containers: the command server, the synthetic controller and the scenarios work the same there. Only the container layer is lost.

## 7. ADR and contracts

### ADR
**0030: Automated test harness: the game in containers, an in-loader command server, harness-only builds** (Status: Proposed). Numbering is shared with `hound-protocol-web` (0009, 0013, 0015, 0016, 0021 live there); 0030 is used because 0025 to 0029 are taken (0029 is the web API and identity draft).

It would decide:
1. The harness exists, on the homelab only, never in GitHub's CI and never public as a service.
2. A harness build of the loader and the controller stand-in (`-DJO_HARNESS`), never published, never in `KNOWN_JO_LOADERS`, with the three run-time gates of §3.5.
3. New capabilities **in harness builds only**: a loopback command server; synthetic controller and raw-input keys (adding input, beyond the 6-2E exception); a UDP test transport for the link.
4. Memory writes are **not** decided here: they follow the Probe 7 green light (ADR 0023 item 7) and then come to harness builds first.
5. Konami: solo runs without network, link runs with Konami blocked and logged; nothing on the host firewall without the owner.
6. Steam credentials: typed by the owner on their own machine, kept in Docker volumes the agent never reads.

**Rule changes needing the lead's approval**, listed so none is missed:
- CLAUDE.md's repository map: "observation only, with one lead-approved exception" gets a second sentence for harness builds.
- `native/loader/README.md`: the same.
- HP-POL-003 note that the harness and its builds are internal tools.

### Contracts (proposed; added with `tools/work.py` only after the lead's go)
| ID | Contract | Module | Difficulty | Depends on |
|---|---|---|---|---|
| C11 (reshaped) | One-PC multiplayer testing: **partner simulator and UDP test transport** instead of a mock Steam DLL | testing | Hard | C31, C32 |
| C12 (as is) | Bad-network profiles: `tc netem` in the harness network, clumsy for Windows | testing | Easy | — |
| C31 (new) | Harness spike: MGSV to the title screen in a container on the homelab GPU (Phase 0) | testing | Medium | — |
| C32 (new) | Harness container, compose and solo smoke scenario (Phase 1) | testing | Medium | C31 |
| C33 (new) | Loader command server, harness build, `jo-harness` CLI (Phase 2) | testing | Hard | C32, ADR 0030 |
| C34 (new) | Synthetic controller and raw-input keys (Phase 3) | testing | Hard | C33 |
| C35 (new) | Two real games over Steam and the test transport (Phase 5) | testing | Medium | C11, second licence |
| C36 (new) | `research/test-harness.md` and the harness runbook (login, driver updates, records) | docs | Easy | C32 |

The IDs C31 to C36 are the next free C numbers today; `tools/work.py` assigns the final ones.

## 8. Open questions for the lead
1. **Go for Phase 0?** It needs no rule change: the current loader, unchanged, in a container.
2. **GPU sharing:** may the harness use the RTX 3060 Ti while the host's other services use it, or only at set hours?
3. **Steam account:** the owner's own account for container a? That account is also the lead's Bazzite test account: a harness run would end a game session there (F7), and the homelab may count as another Denuvo machine. Is a separate account with its own copy of MGSV acceptable for the harness (and a second one later for two games)?
4. **ADR 0030:** are input injection (synthetic controller, raw-input keys) and the loopback command server acceptable in harness-only builds?
5. **The game's online agreement:** may the harness decline it at first start, so the game never tries Konami's server?
6. **C11:** replace the mock Steam DLL with the partner simulator and test transport, or keep both?
7. **Records:** should harness runs count as test runs in `research/test-runs/` (labelled), or go to their own folder?
8. **Release gate:** should a harness pass become a required step before `release.py publish`?
9. **Disk:** about 30 to 60 GB under `/opt/jo-harness` on the host: acceptable, and on which disk?
10. **Privileges:** Steam's runtime may need `SYS_ADMIN`, unconfined seccomp or `/dev/fuse` in the game container (as Steam-Headless uses). Which of these may the owner allow on this host?
11. **Denuvo:** accept the risk of a 24-hour lock-out during the spike, on the owner's account?

**Answered by Phase 0 (2026-12-07):** question 1 (Phase 0 ran and passed), 2 (the GPU was used while the host's other services ran), 3 (the owner's account was used for the spike), 10 (only `seccomp=unconfined` and `apparmor=unconfined` were needed, approved by the owner), 11 (no lock-out seen). The lead still needs to confirm 3 and 11 for continued use.

12. **Free roam:** how do we reach it? The saved game loads into a helicopter scene. Options: let Steam Cloud bring down an advanced save from the owner's Bazzite machine (turn cloud sync off in the container afterwards, so test runs cannot change that save), copy a save in by hand, or script the early missions.
13. **Konami hard-coded IPs:** is the DNS block enough, or should the host firewall allow only Steam address ranges?
14. **Mouse and controller:** approve Phase 3 (scripted controller in the xinput stand-in) first, then 3b (Raw Input keys and mouse)?

## 9. Sources
- Our notes: [proton.md](../research/proton.md), [launch-and-second-player.md](../research/launch-and-second-player.md), [exe-analysis.md](../research/exe-analysis.md), [steam-networking.md](../research/steam-networking.md), [steam-networking-api.md](../research/steam-networking-api.md), [packline.md](packline.md), [HP-GDE-002](guides/HP-GDE-002-linux-proton.md), [HP-GDE-004](guides/HP-GDE-004-quality-testing.md), [HP-GDE-020](guides/HP-GDE-020-testers-field-manual.md), [loader README](../native/loader/README.md), [test run 22](../research/test-runs/2026-12-06-same-field-6.md), [test run 23](../research/test-runs/2026-12-06-same-field-7.md).
- Decisions: [0003](decisions/0003-transport.md), [0004](decisions/0004-loader.md), [0018](decisions/0018-steam-networking-sockets.md), [0023](decisions/0023-code-analysis-with-ghidra.md), [0024](decisions/0024-spotter-cinematic-tools.md).
- Host facts: read on 2026-12-07 from the dev container (`docker info`, `/sys/class/drm`, `/proc/driver/nvidia`, `lscpu`). Nothing was started.
- Web sources: the table in §2.7, each with its link. Facts marked "source read" were checked in the upstream code (X server, Wine, Steam-Headless, GameNetworkingSockets); behaviour was not tested.
