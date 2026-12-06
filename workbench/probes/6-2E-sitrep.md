## 📡 Probe sitrep · after Probe 6-2D

### ✅ What we found out
1. **Both PCs now compare the same position.**
The partner distance counts, and standing together read 1.44 and 1.48 on the two PCs.
2. **The player object has a fixed place in the game.**
It is found at once after loading, with no stutter, on Windows and Proton.
3. **Chat works both ways, with one catch.**
It opens and sends on both PCs. On Proton Snake keeps moving while you type, and on one Windows PC the chat's key hook stays silent.
4. **A load screen has its own position.**
A PC on a load screen reads the same fixed point, so the HUD can say "partner loading".
5. **The "movement state" we found may be the camera.**
The number that changes with pace on one PC is a camera setting on the other.

### 🔍 What we still need to find out
- Is the position we read Snake or the camera? → Probe 6-2E
- Where are Snake's body, pace and stance in the object? → Probe 6-2E
- Does the chat stop the game on Proton and with a controller? → Probe 6-2E
- Does the fast travel step end by itself? → Probe 6-2E
- Vehicle and area → Probe 6-3

**Next up:** Probe 6-2E scans Snake's object to tell Snake from the camera, and makes the chat stop the game.
