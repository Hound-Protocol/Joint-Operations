## 📡 Probe sitrep · after Probe 6-2C

### ✅ What we found out
1. **The game keeps the player object in a fixed place.**
Two places in the game always lead to Snake's object, the same on Windows and Proton. The position sits at the same spot inside it.
2. **The facing direction follows Snake.**
Next to the position there is a direction that turned 473° during a 10 s turn on the spot (Windows).
3. **Chat works in both directions.**
Messages went both ways and arrived, over Steam's relays at 160–260 ms. Typing stops Snake on Windows.
4. **Two bugs kept the distance from counting.**
One PC sent a different copy of the position than the other. Fixed in 6-2D.
5. **A bad start is fixed.**
Probe 6-2C's first build stopped the game from starting; the fixed build ran for everyone.

### 🔍 What we still need to find out
- Does the partner distance drop under 1.5 when we stand together? → Probe 6-2D
- Do all three paces show up in one small number in the game? → Probe 6-2D
- Why T did not open the chat for one player until the Steam overlay was open → Probe 6-2D
- Stopping Snake while typing on Proton → waiting for the lead's decision
- Camera, stance and whether you are in a vehicle → Probe 6-3

**Next up:** Probe 6-2D makes both PCs compare the same position, and tests walking, jogging and sprinting.
