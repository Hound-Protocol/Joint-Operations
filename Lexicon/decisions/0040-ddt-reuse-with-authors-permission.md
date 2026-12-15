# 0040: Code written by the DDT author may be reused, with his permission
Status: Accepted · Date: 2026-12-14 · Deciders: project lead · Amends 0025 (point 3) · Point 2 amended by [0041](0041-continue-ddt.md)

## Context
ADR 0025 says we learn from Diamond Dogs Together (DDT) and copy no code. DDT has no licence file, so its code was read only (HP-POL-003 section 3).

On 2026-12-13 the project lead asked DDT's author (Taylor, GitHub `TrollTaylor`) in direct messages whether we may adopt some of his code. He said yes, and that this is why the project is open source. The lead holds the messages privately. This record keeps the fact and the date, not the messages.

Two limits remain:
- DDT contains parts adapted from Dynamite (unknown321, GPLv3 with Commons Clause). Taylor cannot give permission for those.
- The repository still has no licence file, so the permission exists only in the messages until he confirms it in writing.

## Decision
1. **We may reuse code that Taylor wrote in DDT**, with credit to him and a link to his repository.
2. **We do not use anything adapted from Dynamite.** That includes the controller packages, the formats built on them, and the native patches that DDT's notices name as adapted from Dynamite. Dynamite stays read only (HP-POL-003 section 3).
3. **Other third-party parts inside DDT keep their own licences.** We take one only if its licence is acceptable under HP-POL-003.
4. **Each piece we take is reviewed first.** It must follow the hard rules: no Konami online services (ADR 0006, 0033, 0034, 0036), no game files, and a state-changing game call only with the lead's explicit go. Code that fails a rule is not used, whoever wrote it.
5. **Where it lives.** Adapted code sits in its own folder with a notice file. `THIRD_PARTY_NOTICES.md` lists each file or group, the DDT commit it came from, the author and the licence status.
6. **No public release carries DDT-derived code until Taylor has confirmed the permission in writing** and, if he agrees, added a licence file to his repository. Development and tests on the lead's machine may start now.
7. **Everything else in ADR 0025 stays.** Game-derived data is still built on each player's own PC. Other projects (Infinite Heaven, Dynamite and so on) keep the clean-room rule.
8. **Honest provenance.** Notes and commits say which parts were adapted from DDT. We do not describe adapted code as independent work.

## Consequences
- The launcher, network glue and similar code written by Taylor can be studied and adapted, which saves time on plumbing.
- The second player's controller data cannot come from DDT's packages. We build that from our own findings (static reading and probes in the private lab, ADR 0038).
- HP-POL-003 gets a row for code reused with its author's permission.
- If Taylor's written reply narrows the permission, this record is updated and the narrower scope wins.

## Alternatives considered
- **Keep DDT read only:** safest, but gives up working plumbing that its author offered.
- **Ask unknown321 for Dynamite permission as well:** possible later. It would need a written grant that fits GPL-3.0. Not part of this decision.
- **Wait for the written reply before any work:** slower with no safety gain, because releases are already blocked until it arrives (point 6).

## Update 2026-12-14 (same day): the release block is lifted
The lead accepted the author's message of 2026-12-13 as the written permission that point 6 asked for. The lead holds it privately. The message is short and general: it says to go ahead because the project is open source. It does not name a licence or terms, and his repository still has no licence file.

- **Point 6 no longer blocks releases.** DDT-derived code may ship once it is adapted, reviewed (point 4) and listed in `THIRD_PARTY_NOTICES.md`.
- **Point 2 is unchanged.** Nothing adapted from Dynamite is used, by anyone's permission but unknown321's own.
- **Follow-up, not a blocker:** we ask the author to add a licence file to his repository.
- **If the author narrows or withdraws the permission**, we stop taking new code from DDT and remove adapted code from the next release.

## Update 2026-12-15: licence planned, credit added
- The author told the lead that his code is open source. The lead asked for GPL-3.0, which fits our GPL-3.0-only code. On 2026-12-15 he added the licence file to his repository: GNU GPL version 3, commit `3a03cec1` (checked in a clone of the repository, and confirmed by the lead). The lead holds the messages.
- His repository now tells visitors that it is not maintained and points to this project. The lead has agreed with him that we continue the work.
- **Credit.** The README credits the author and Dynamite by name (Dynamite as prior art, by unknown321). Adopted files carry the author's name, the DDT commit and the licence status in `THIRD_PARTY_NOTICES.md` (point 5).
- **A GPL file in his repository does not change point 2.** It covers what he wrote. Parts adapted from Dynamite keep Dynamite's own terms (GPLv3 with Commons Clause), which he cannot change. Those parts stay excluded.
- **What the licence covers.** It covers what the author wrote. Dynamite-derived parts keep Dynamite's own terms (GPLv3 with Commons Clause) and stay excluded (point 2). His notices file lists them.
