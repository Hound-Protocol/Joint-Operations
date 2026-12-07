## 📡 Probe sitrep · after Probe 7-1A

### ✅ What we found out
1. **Ctrl+Alt+F10 is a Linux terminal switch.**
It froze one desktop, not the game. The kit now ignores F10 with Ctrl or Alt held.
2. **Panels did not cause the focus losses.**
0 of 36 on Windows followed a panel emptying. Our counter counted calls, not changes. Fixed.
3. **Stance is not in the player object.**
Crouch and crawl change nothing there. Aim and speed do: focal length 21 standing, 22 aiming, speed vector near +0x9a0.
4. **The drawn camera exists as many copies.**
75 of 112 follow the view. They lag under one frame, so the marker lag is probably ours.
5. **Players are not the biggest class.**
About 4,190 classes; ours has around 520 objects.

### 🔍 What we still need to find out
- Where stance lives (state pointer, weapon, camera mode) → next probe
- Real frame times without a controller → 7-1A, fixed build
- Current mission and area numbers → 7-1A, fixed build
- Which copy of the camera is the one drawn → next probe

**Next up:** the fixed 7-1A build: every action named in the panel, exe frame counter, area numbers.
