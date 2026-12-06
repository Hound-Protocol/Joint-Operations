## 📡 Probe sitrep · after Probe 6-2F

### ✅ What we found out
1. **Snake's body position is in the player object.**
Three numbers at +0xf0 move with walking and sprinting and stay put when only the camera turns, on both PCs. The camera's position (+0x60) sits about 5 units away.
2. **Chat is done.**
It works on Windows and on Proton, with the game's input stopped while you type.
3. **The object also holds Snake's joints.**
Many numbers from +0x3f0 up move together near his position: likely his skeleton.
4. **Still not found:** movement state, stance, pause.

### 🔍 What we still need to find out
- Does the body position bring the partner distance to near zero? → Probe 6-2G
- Where do movement state, stance, aiming and weapon live? → Probe 6-2G, from the recorder
- Markers on the iDroid map → a later probe (the game stores them elsewhere)
- Vehicle and area → Probe 6-3

**Next up:** Probe 6-2G uses the body position and records the player object so we can read the rest off the trace.
