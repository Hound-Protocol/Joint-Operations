## 📡 Probe sitrep · after Probe 6-2I

### ✅ What we found out
1. **The marker was mirrored.**
It slid the wrong way when you turned the camera: left and right were swapped. Fixed.
2. **No stance, aim or weapon in the first 4 KB of the player object.**
Pause and menu state look like they sit in two numbers further in.
3. **Pins work between players.**
Dropping, moving, removing and pinging a pin all arrive on the partner's screen.

### 🔍 What we still need to find out
- Is the field of view right, and are the distances in the game's units? → Probe 6-2J
- Where are stance, aim and pause kept? → Probe 6-2J
- How steady is the link over a long run? → Probe 6-2J
- How the game adds a second player to the world → Probe 6-3

**Next up:** Probe 6-2J: the full stack test.
