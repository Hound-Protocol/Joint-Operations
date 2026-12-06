## 📡 Probe sitrep · after Probe 6-2E

### ✅ What we found out
1. **The position we read is the camera's.**
Both PCs: it moves when only the camera turns (about 10 units), as well as when Snake walks. That is why the meeting distance was only just under 1.5.
2. **Snake's body is in the same object.**
SHAK's scan found numbers around +0xec to +0x100 that move with walking and sprinting (31 and 44 units) and not at all with the camera.
3. **Chat works on Windows.**
It stops the game's input, and typing works.
4. **On Proton the chat's focus trick backfires.**
Taking window focus minimised the game, so it is now off by default.
5. **Three paces were told apart on one PC.**
Still, jog, slow walk and sprint gave different whole numbers; the other PC found none.

### 🔍 What we still need to find out
- Does the body position bring the partner distance down to near zero? → Probe 6-2F
- Does the chat stop Snake on Proton without the focus trick? → Probe 6-2F
- Where do stance (stand, crouch, prone) and pause live? → later
- Vehicle and area → Probe 6-3

**Next up:** Probe 6-2F lists every moving number in the object and switches the link to Snake's body position.
