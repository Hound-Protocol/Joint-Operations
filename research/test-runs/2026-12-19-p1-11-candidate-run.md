# P1-11 candidate run, 2026-12-19 (two real PCs)

Contract F202 follow-up, issue #387. Build under test: `0.15.5+20d61a4`. Claim labels: CONFIRMED, OBSERVED, INFERRED, UNKNOWN.

**Result: the candidate is NOT accepted.** The equipment writer made no write on either PC, in either role, on both maps. Nothing here moves the candidate into the stable package.

Scope of this record. It reviews three pairs of tester log sets and a sample of tester video. It is not an acceptance of any case. Mission 30050 (Mother Base) was **not run**. Exact counts and field values stay out of this public record on purpose (ADR 0038); they belong in the private lab repository.

## 1. What was tested

| Item | Value |
|---|---|
| Players | Two testers, here called PC A and PC B. They are in different time zones. |
| Maps | Afghanistan free roam (mission 30010) and Africa free roam (mission 30020), daytime |
| Roles | Session 1 and 2: PC A host, PC B guest. Session 3: roles swapped (PC B host, PC A guest). Role mapping is INFERRED from collection times and the testers' notes. |
| Weapons | A rifle and a pistol |
| Not run | Mission 30050 (Mother Base). Africa and Afghanistan were not repeated with a second weapon pair. |

## 2. Build identity (CONFIRMED)

| Check | PC A | PC B |
|---|---|---|
| Package version | 0.15.5, `package_ok=True` | 0.15.5, `package_ok=True` |
| Game executable, loader and runtime data hashes | identical on both PCs | identical on both PCs |
| Build text in `early.log` | `0.15.5+20d61a4` (older launches in the kept window show `0.15.4+623af1a` or `0.15.5+b365deb`) | `0.15.5+20d61a4` (older launches show `0.15.4+623af1a`) |

Only launches of `20d61a4` are counted. The commit hash `20d61a4` is also the head of `main` at the Silver 1-H release notes (OBSERVED in git history). Whether the published package was built from exactly that commit is UNKNOWN until the lead confirms the binary provenance.

## 3. Equipment writer (OBSERVED, latest launches only)

| Question | PC A | PC B |
|---|---|---|
| Writer dispatches / native calls | 0 / 0 | 0 / 0 |
| Refusal reason, missions 30010 and 30020 | `resource_group_count_mismatch` (waits, backoffs, then `refused`) and one `no_base` | `local_handle_resources` and `stock_optional_dict` (once `stock_optional_header`) |
| `equip_writer=resource_groups` snapshot line | written | never written |
| Old generic reason `resource_group_bounds` | not seen in `20d61a4` launches | not seen |

- **CONFIRMED:** the refusal reason follows the PC, not the host or guest role. With the roles swapped the reasons stayed with the same PC.
- **CONFIRMED:** missions 30010 and 30020 give the same reasons on each PC.
- **OBSERVED:** PC B refuses for reasons that are not resource-group refusals, and it wrote no snapshot line. This fits how the snapshot is described in the template, but whether that is the intended rule is UNKNOWN.
- **UNKNOWN:** why the two PCs differ (install state, game data, or something else). This needs the private lab repository.
- Old `resource_group_bounds` lines appear only in launches before the candidate bootstrap (CONFIRMED by line position). This is why the template now says to judge each launch by its own build.

## 4. Weapon visibility (OBSERVED)

| Signal | Result |
|---|---|
| `partner_weapon_ctx ... gate=` | Mostly `mismatch`; some `unsupported` (remote slots 3 and 6 mostly) and `support`; only 1 to 2 `match` per PC per session |
| `partner_reload` | `fallback` only |
| Launcher status | "gun unavailable" shown beside the partner link in many samples |

Testers report no partner weapon, no weapon animation (reload, aim, fire) and no gun sound on either PC. Brief gun and CQC sound was heard once on Africa in the first session (tester report only, not seen in logs).

## 5. Video sample (OBSERVED, contact sheets only)

About 12 of about 70 clips were viewed as six-frame contact sheets. They were not checked frame by frame.

- The partner is seen with the weapon holstered or the hand empty while the shooter's own HUD ammo falls. This holds in both directions and on both maps.
- Sleep, carry and wake-up (CQC state) are visible on both maps. The "downed, revive" state appears in the Africa pistol-damage clip.
- Whether shots alone reduced the target's health is **UNKNOWN**: the sampled clips also contain CQC and cannot separate the two. The testers were asked to repeat with a pistol only.
- Tester reports (not verified): NPC position and visibility desync at times (possible separate NPC instances), a micro stutter when the client joins, and a ladder glitch.

## 6. Decision

| Case | Result |
|---|---|
| A: mission 30050 readiness fallback | NOT RUN |
| B: mission 30010 resource-group refusal | FAIL (refused on both PCs, both directions) |
| Africa 30020 (extra) | FAIL (same reasons) |
| Partner weapon visible, aim, fire, reload, damage | FAIL for visible weapon, aim, fire, reload; damage from shots UNKNOWN |

Candidate 0.15.5 stays out of the stable package. Do not read this as a verdict on mission 30050.

## 7. Next steps (for the lead to decide)

1. Compare the two PCs in the private lab repository to find the reason for the different refusal reasons.
2. Collect a mission 30050 run with both roles.
3. Repeat the damage test with a pistol only and no CQC.
4. Keep exact group counts and field values out of public text.

Privacy: logs held no IP addresses, no full Steam IDs and no home folders or user names. Crash dumps were not part of the upload. Local scratch copies are deleted when the testers say they are done.
