# Tester's Field Manual
Code: HP-GDE-020 · Version 1.5 · Effective 2026-12-16 · Owner: Quality · For: testers and anyone asked to test a feature

This is the hands-on manual for testing: what to click, what to try to break, and how to measure. It covers the website and the current Silver 1 beta test process. You do not need to code.

**Where it fits:**
- The [Quality Guide](HP-GDE-004-quality-testing.md) has your test rig, the kinds of tests and the bug report template.
- The [Quality Policy](HP-POL-006-quality-policy.md) has the severities (S1 to S4) and the release gates.
- [Reporting a Problem](HP-GDE-016-reporting-a-problem.md) says where reports go.
- Internal play sessions follow the test-session protocol in the Staff drawer of the Library (LV3).

## 1. The testing loop
1. **Get the assignment:** a contract to review, a release to sign off, or a feature someone asks you to try.
2. **Read what changed:** the contract's **Done when** list, the pull request, and the [CHANGELOG](../../CHANGELOG.md) entry. Know what should happen before you look at what does happen.
3. **Write a charter** (section 3), one per thing you test.
4. **Test:** check what was promised first, then try to break it.
5. **Record** every run, including the ones that passed (section 9).
6. **Report** each problem once ([HP-GDE-016](HP-GDE-016-reporting-a-problem.md)), then **retest** when the fix arrives.

## 2. Before you start
- **Note your rig:** browser and version, operating system, screen size. For the game, use the full rig table in [HP-GDE-004](HP-GDE-004-quality-testing.md).
- **Start clean:** use a private window, or clear the site's data. Set **Options** back to defaults. Do a hard refresh (Ctrl+Shift+R) so you test the new release, not a cached one.
- **Check the build:** the top bar shows the build number. It must match the release you were asked to test.
- **Open the browser console** (F12 → Console). Red errors count as findings even when the page looks fine.

## 3. Two ways of testing
**Confirm** what was promised. Go through the **Done when** list or the release checklist one line at a time, and tick each line only after you have seen it yourself.

**Explore**, then **pinch**: use the feature like a curious, impatient, clumsy person would. Explore in short, focused sessions of 30 to 60 minutes, each with a charter:

```
Charter: Explore <feature> with <method or data> to find <kind of problem>
Build:   Site 1.0.0 · Rig: Firefox 13x, Fedora, 1920×1080
Time:    45 min
Notes:   what you tried, in order, and what you saw
Found:   links to the reports
Not tested: what you ran out of time for
```

Example: *Explore the Handbook filter with odd input (empty, symbols, very long words) to find crashes or wrong results.*

## 4. The website: what to click
Go through every section. For each one, check the basics first, then pinch.

| Section | Check that | Pinch |
|---|---|---|
| **Menu and section bar** | Arrows, Enter, ← → and Esc work; every tab opens its section | Switch sections fast; the frame must not change size when you switch (layout stability rule, [HP-GDE-012](HP-GDE-012-website-maintainers.md)) |
| **About** | Text, step cards and FAQ read well; Handbook links open the right sheet | Narrow the window to phone width |
| **Roadmap** | Motherbase draws; clicking a platform shows its tasks; the numbers match ROADMAP.md | Click platforms quickly one after another; leave it running for 10 minutes and watch for slowdowns |
| **Download** | Install steps for Windows and Linux; links work | Every link and button, including ones at the bottom |
| **Contribute** | Board fits; cards open; **Done when** is readable | Claim, Unclaim, Claim again quickly; claim while signed out; claim in two tabs |
| **Team** | Roster shows every card holder in the right level and colour | Very long names; a phone-width screen |
| **Docs → Library** | Drawers open one at a time; documents open; Access denied shows on locked drawers | Search by Name and by Content: `adr 12`, `res 3`, one letter, a word that is nowhere, 200 characters, `<b>x</b>`; Enter, ↑ ↓ and Esc |
| **Docs → Handbook** | Folders lay out sheets; a sheet zooms open; Print and Download PDF work | Click another folder while sheets are still flying; filter while a sheet is opening; Calm mode |
| **Verify** | A real Hound ID and record check as valid | A made-up ID, a changed letter, an empty box |
| **Hound ID and Profile** | Your GitHub username shows your card, level, certificates and contracts; **Prove it's you** puts your card in the top bar | A username that does not exist, one with symbols, 40 characters; a signature from a key not on GitHub; someone else's signature; a new tab after proving |
| **Options** | Each setting changes what it says, and is kept after a reload | Text size largest plus a phone-width screen; Performance plus Calm |
| **Update notice** | A strip appears when a new build goes live while the page is open | Dismiss it, then switch sections |

## 5. The pinch list
Try these on anything new. Each line is a classic way software breaks.

**Input:** nothing at all, one character, very long text, emoji, other alphabets (日本語, Ελληνικά), spaces only, pasted text, HTML like `<script>`.

**Timing:** double-click, click twice quickly on two things, click while something is still loading or animating, press Esc halfway.

**Navigation:** Back and Forward, reload in the middle of an action, open the same page in two tabs, bookmark a deep link and open it cold, copy a link and open it in another browser.

**Screens:** phone width (DevTools → device toolbar), a very wide screen, browser zoom at 200 %, the largest text size in Options, portrait and landscape on a phone.

**Accessibility:** keyboard only (Tab, Shift+Tab, Enter, Esc). Can you see where the focus is? Turn on reduced motion in your system settings: animations must stop or shorten.

**Network:** slow network (DevTools → Network → Slow 4G), offline after the page has loaded, blocked pop-ups, ad blockers and privacy extensions on.

**Browsers:** Chromium (Chrome, Edge, Brave), Firefox, and Safari or another WebKit browser. Our checks test all three engines automatically, but people find what scripts miss.

**State:** nothing proven, proven as yourself, a proof with a wrong key or an edited signature, and after **End**.

## 6. Benchmarking the website
Measure, so we can compare releases.

1. Open the site in Chrome or Edge, in a private window with no extensions.
2. DevTools → **Lighthouse**. Choose **Mobile**, categories **Performance** and **Accessibility**, then **Analyze page load**.
3. Run it **3 times** and keep the middle result.
4. Repeat for **Desktop**, and for the Roadmap, Docs and Contribute pages.
5. Write down the scores and these three numbers. The "good" limits are Google's Core Web Vitals:

| Number | What it means | Good |
|---|---|---|
| **LCP** (Largest Contentful Paint) | When the main content appears | 2.5 s or less |
| **CLS** (Cumulative Layout Shift) | How much things jump around while loading | 0.1 or less |
| **TBT** (Total Blocking Time) | How long the page cannot react | 200 ms or less |

**Animations:** DevTools → **Performance**, set CPU to **4× slowdown**, record 10 seconds on the Roadmap and while opening a Handbook sheet. Look for long red bars (slow frames). Compare with **Options → Performance**.

**Compare:** put the numbers next to the previous release's. A drop of more than 10 points, or a Core Web Vital crossing its limit, is a finding (S3 normally, S2 if a page becomes hard to use).

## 6b. Current game builds and release checks

The current player-facing build is **Silver 1-F (BETA)**. Use only a release linked from the official website or the [Joint Operations GitHub releases](https://github.com/Hound-Protocol/Joint-Operations/releases). Old Probe kits and Probe reports are historical evidence, not the current game test process.

1. Read the release notes and confirm both PCs use the same Joint Operations release and supported MGSV build.
2. Follow the [Player Guide](HP-GDE-001-player-guide.md) for the relevant platform. Windows is the current gameplay validation path.
3. For each run, record the release tag, game build, OS, Steam version and Proton version (if used).
4. Collect logs from both PCs after quitting MGSV normally. Do not send game files, raw memory dumps, passwords or unredacted personal data.
5. Post the report in the relevant Quality channel: **#windows**, **#proton-linux** or **#bug-reports**. Use **#test-sessions** to arrange a paired run.

Silver 1-F includes a native Linux launcher, but the real desktop launch and Linux/Proton gameplay test are still outstanding. Do not mark Linux gameplay as passed from launcher-only tests.

Historical Probe records remain in `research/test-runs/` and **#probe-reports**. Keep them as evidence; do not create new Probe releases.

## 7. The game and the mod (current Silver beta)

**Safety first:**
- Test offline from Konami's online services. Nothing we test may touch MGO, FOB or anti-cheat ([HP-POL-003](HP-POL-003-clean-room-and-ip.md)).
- Back up your save folder before a test day. Joint Operations uses a separate co-op save copy.
- Never attach game files or memory dumps to a public report. Attach the mod logs only, with identifiers and personal paths removed.
- Test with no other mods unless the test specifically concerns compatibility.

**Two-PC acceptance flow:**
1. **Install:** use the release instructions and the [Player Guide](HP-GDE-001-player-guide.md). Verify the game version and the launcher/package version on both PCs.
2. **Smoke:** the launcher finds the game, installs the correct files, starts MGSV and shows the expected release. Record failures before attempting fixes.
3. **Host and join:** one PC hosts; the other joins with the current code or a Steam invite. Do not use the Session Browser as if it were a live lobby service.
4. **Core play:** meet in Mother Base, Afghanistan free roam and Africa free roam as separate test cases. Test partner movement and supported actions in both directions.
5. **World events:** test only the events listed in the feature charter. Record both screens for enemy outcomes, alert/CP state, clock/weather, travel, supply/Fulton and any vehicle or companion system in scope.
6. **Progress and recovery:** test supported save handoff, checkpoint/continue and downed-player recovery separately. Record what occurs on each PC.
7. **Connection quality:** run the specified network profile and record latency, drift, packet loss, recovery and any log gaps.
8. **Exit:** both players quit normally. Check that the session closes cleanly and the normal saves remain separate.

**Scope:** the accepted baseline is two players in Mother Base and the two free-roam areas. Story missions, hospital prologue, side ops, cutscenes, host migration and larger sessions are not release features. Linux/Proton gameplay requires a separate live acceptance.

**Do not generalize:** a hidden-worker test, one-PC/two-copy run, fixture test or simulator can support engineering confidence, but it is not a real two-PC acceptance result.

**Pinch the game:**
- Disconnect a client for the exact duration in the charter, then reconnect only if the feature is meant to recover.
- Have both players interact with the same target at once, where the test plan says it is safe.
- Cross supported area boundaries and test travel only when it is in scope.
- Compare host and guest screens before, during and after a synchronized event.
- Record guard/vehicle/companion drift instead of relying on memory.
- Mix controller and keyboard only when both input paths are part of the test.

## 8. Benchmarking the game
**Method:** the same save, the same route, the same settings, run **3 times** for 90 seconds each. Always measure **without the mod first** (baseline), then with it as host, then as a client. The cost of the mod is the difference.

**Frame rate and frame time:**

| Platform | Tool |
|---|---|
| Linux / Proton | **MangoHud** with logging on (records FPS, frame times, CPU and GPU load) |
| Windows | **PresentMon** or **CapFrameX** |

Record the **average FPS**, the **1 % low** (how bad the worst moments are) and any frame-time spikes over 50 ms. A smooth average with bad 1 % lows still feels like stutter.

**Network:** note the ping shown in the session, desync moments (players or enemies in different places on different screens) and rubber-banding. Test the three standard profiles:

| Profile | Delay | Packet loss | Jitter |
|---|---|---|---|
| Good | 30 ms | 0 % | 5 ms |
| Typical | 80 ms | 1 % | 15 ms |
| Bad | 200 ms | 5 % | 40 ms |

Shape the network with **clumsy** on Windows or `tc netem` on Linux, on a client, never on someone else's machine without asking.

**Soak:** in a 2-hour session, note memory use every 15 minutes (MangoHud or Task Manager). Memory that only ever goes up is a leak.

## 9. Recording results
Write down every run, also the passes: "it worked" is a result.

```
Test:     <charter or checklist name>
Build:    mod 0.x.y · Site 1.x.y · game 1.0.15.4
Rig:      <OS / Proton / browser / GPU>
Result:   Pass / Fail / Blocked
Numbers:  <Lighthouse scores, FPS avg / 1 % low, ping>
Found:    <links to reports>
Not tested: <what and why>
```

- **Contract review:** post it on the pull request and tick each **Done when** line ([HP-SOP-002](HP-SOP-002-pull-request-review.md)).
- **Release sign-off:** it goes into the release quality report ([HP-POL-006](HP-POL-006-quality-policy.md)).
- **Play sessions:** the note-taker posts in **#test-sessions**.

## 10. Pinch responsibly
- Test only our things: our website, our builds, our sessions. Do not probe GitHub, Discord, Steam or Cloudflare themselves.
- Do not flood GitHub or the claims bot with scripted `/claim` comments. A handful of quick clicks is a test; thousands is an attack.
- Never test bans or clearances on someone else's account without their agreement.
- Found a way to see what you should not, or to harm others? Stop, and report it privately ([SECURITY.md](../../SECURITY.md)). Do not post it in public.
- Being slow or finding nothing is fine. Write down what you tried; that is useful too.
