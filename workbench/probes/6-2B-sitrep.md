## 📡 Probe sitrep · after Probe 6-2A

### ✅ What we found out
1. **We found the game code that moves the player.**
On SHAK's PC it writes the player's position 60 times a second, and two other places read it. This is the update Packline will hook.
2. **The partner distance was wrong, not the game.**
Our two PCs picked different memory fields, so the 1,700–2,700 distance compared two different things.
3. **A facing direction sits right next to the position.**
It turned through 335° while SHAK turned. Seen on one PC so far.
4. **A real position field exists.**
It moves only when you move, holds when you stop and jumps on a teleport.
5. **Linking works on every setup we tried.**
Windows and Proton, through Steam's relays: 160–260 ms, under 2% lost.
6. **The game is the same everywhere.**
It loads at the same address on every start and has no Steam DRM wrapper, so our addresses carry over between PCs.
7. **The game has its own steady beat.**
A frame counter on all PCs, and controller reads 60 times a second when a pad is present.

### 🔍 What we still need to find out
- Does the position code run on Proton too? → Probe 6-2B
- Pick the same position field on every PC → Probe 6-2B
- A partner distance that matches when you stand together → Probe 6-2B
- Why small windowed games found nothing → Probe 6-2B
- Camera, stance and whether you are in a vehicle → Probe 6-3

**Next up:** Probe 6-2B is out: two players, link up and meet at the same spot.
