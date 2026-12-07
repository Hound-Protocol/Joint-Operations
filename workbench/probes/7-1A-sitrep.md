## 📡 Probe sitrep · after Probe 7-0A

### ✅ What we found out
1. **Panels vanishing was our bug.**
In the logs, 8 of 11 "game in front" events came right after a panel emptied. We hid empty windows, and the game took focus. Fixed: they stay on screen, invisible.
2. **The marker uses the real lens.**
Focal length is about 21 playing, 22 aiming, 36 in the iDroid.
3. **Our camera copy lags and sits high.**
The camera in the player object is not the one drawn on screen. We need the real one.
4. **Pins work between players.**
Place, move, remove and ping reach the partner.

### 🔍 What we still need to find out
- Which memory copy is the real render camera, and its lag → 7-1A
- Which classes are players and soldiers, and how many → 7-1A
- Stance and speed numbers in the player object → 7-1A
- Where the game clock and the mission number live → 7-1A
- Does it run well on Proton (Wine version, graphics)? → 7-1A

**Next up:** Probe 7-1A: camera hunt, class census, pose and clock. Read-only.
