## 📡 Probe sitrep · after Probe 6-2B

### ✅ What we found out
1. **We found the player in the game's memory.**
The game code that moves Snake runs on Windows and on Proton, and every time it points at the same kind of object, with the position at the same spot inside it.
2. **A facing direction comes with it.**
Next to the position, the same code holds a direction of length 1 that changes as Snake moves. Seen on both PCs.
3. **The same-field check works.**
The two PCs still picked different copies of the position, and this time the HUD said so instead of showing a false distance.
4. **The position has copies.**
The game keeps several copies of Snake's position, refreshed every frame, which is why each PC picked a different one.
5. **Linking works on every setup we tried.**
Windows and Proton, through Steam's relays: 160–260 ms, under 2% lost.
6. **The game is the same everywhere.**
It loads at the same address on every start and has no Steam DRM wrapper, so what we find carries over between PCs.
7. **The game has its own steady beat.**
A frame counter on all PCs, and controller reads 60 times a second when a pad is present.

### 🔍 What we still need to find out
- Read the position straight from the player object on every PC → Probe 6-2C
- A partner distance that matches when you stand together → Probe 6-2C
- Is the new direction really where Snake faces? → Probe 6-2C
- Find the player object without the processor watch → Probe 6-2C
- Camera, stance and whether you are in a vehicle → Probe 6-3

**Next up:** Probe 6-2C reads Snake's position the way the game does, and brings in-game chat with your partner.
