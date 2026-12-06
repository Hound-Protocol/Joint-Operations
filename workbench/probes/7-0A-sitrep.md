## 📡 Probe sitrep · after Probe 6-2J

### ✅ What we found out
1. **The game has a real focal length we can read.**
It is about 21 when you play, 22 when you aim and 36 in the iDroid. Markers should hide at 36.
2. **Our old field-of-view guess was about 20% off.**
It used a vertical angle. The game locks the lens to the picture's width, so the marker drifted. Fixed with the real lens.
3. **The camera position is not Snake's body.**
The player object holds both: camera at one place, body at another. The marker uses the camera for the picture and the body for distance.
4. **Pins work between players.**
Dropping, moving, removing and pinging arrive on the partner's screen.

### 🔍 What we still need to find out
- Does the marker now hold on the partner when you turn? → Probe 7
- What is the focal length in binoculars, hiding and vehicles? → Probe 7
- Which fixed numbers change when a game marker appears? → Probe 7 (memory diff)
- Where does the game allocate a second player? → Ghidra check by the lead, then Probe 8

**Next up:** Probe 7: camera maths, read-only look-around and memory diff.
