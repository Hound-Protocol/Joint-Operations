**Bronze 1 (ALPHA)** is the first build of the Bronze tier: the goal is two players in one game.

**What it does now**
- Links your game to your partner's through Steam (press F9, or it links by itself).
- Shows your partner's position as a marker on your screen, with a compass strip.
- Sends your position 30 times a second (Packline) so the marker moves smoothly.
- Chat with your partner (press T).
- A read-only route scan that looks for the game's second player object. It is **off by default**; it only runs when `[bronze] route_scan=1` is set, and it writes `route-scan.log`.

**What it does not do yet**
- It does not put a second character into the game. That comes later and needs the lead's approval.
- It changes nothing in the game's memory, apart from blocking the game's keys while the chat is open.

**How to help**
- Install with the Workbench, start the game, and link with your partner.
- Walk around together and say if the marker lags, jumps or points the wrong way.
- When you close the game, send the report zip that the Workbench makes.
