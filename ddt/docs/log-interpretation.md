# Gameplay log interpretation guide

**Status snapshot:** 17 December 2026  
**Scope:** practical reading rules for Joint Operations / DDT gameplay logs. This guide deliberately avoids assigning universal meanings to short diagnostic tokens when their owning subsystem or source path has not been verified.

## First principles

1. Read a line in its subsystem context. The same word can be used by unrelated systems for different decisions.
2. Separate **intent**, **request**, **gate/verdict**, **engine application**, and **visible result**. A logged input or network event does not prove that the game accepted it, created an effect, or displayed it correctly.
3. Correlate sender and receiver logs by timestamp, session/sequence identifiers, player role, mission/area and build. A single guest archive cannot establish what the host received or applied.
4. Treat counters as diagnostic totals, not bug counts. One logical action may produce repeated samples; one aggregate can include expected refusals, retries or fallback paths.
5. Preserve the original line and surrounding lines. Do not normalize distinct tokens into a generic “failed” label.

## Terms with documented, subsystem-specific meaning

### Aim-truth / native puppet path

The detailed definitions below apply to the partner_native_aim_truth path documented in [anim-truth.md](anim-truth.md), not automatically to every log field using similar words.

| Token / field | Supported interpretation | What it does not prove |
|---|---|---|
| partner_aim_truth=aim | The remote pose stream reports an aim act; the aim-truth rule passes the sample. | It does not prove a projectile was created or damage was applied. |
| partner_aim_truth=loco | The remote act is locomotion in the gun lane without the required aim evidence; HOLD/FIRE are stripped from the puppet sample. | It does not mean the sender actually fired or that the game rejected a projectile. |
| partner_aim_truth=act | The remote body is in a body-owned action state; HOLD/FIRE are stripped from the puppet sample. | It does not establish a general weapon failure. |
| hold_run; result=refused | The observed HOLD run remained refused by the aim-truth decision for that run; the line records duration and first/last act context. | It is not proof of a network packet loss or an engine-side projectile rejection. |
| hold_run; result=late | The aim act arrived after an initial refused interval; the log records refusal and admission timing. | It does not mean the shot itself was late or that damage was applied. |
| hold_run; result=admitted | The run reached the admitted state in this aim-truth path. | It does not prove the weapon fired successfully. |
| partner_aim_truth=nostate | No live remote act was available to the rule; the documented path fails open to the old raw path. | It is not, by itself, evidence of a fault. |

### Other labels: do not infer from the word alone

The following tokens have appeared in weapon, native puppet, action and world-sync diagnostics. Their exact meaning depends on the owning function, build and branch. Unless the corresponding subsystem documentation or source line is cited in an investigation, preserve them as raw diagnostic values and mark interpretation as **unconfirmed**:

- masked, unrealized, fallback, miss, unsupported, no_weapon, no_resident, resource_group_bounds;
- refused outside the aim-truth hold_run context;
- partner_fire, partner_reload, partner_act and similarly named fields outside their documented producer.

Do not assume that masked means a weapon shot was attempted, that fallback means the feature failed, or that miss means a network packet was lost. Confirm the emitting function and the decision branch first.

## Weapon and damage investigations

A useful weapon-sync investigation needs both peers and a staged evidence chain:

1. **Sender intent:** local slot/equipment identity, local aim/fire/reload state and whether the local game allowed the action.
2. **Transport:** message/event sequence, send/receive result, age and any drop/retry indicators.
3. **Receiver mapping:** remote player/body identity, slot/equipment mapping and selected resource/manifest context.
4. **Receiver gate:** the exact verdict and reason emitted by the owning subsystem.
5. **Engine application:** whether the game-side action, animation, weapon state or projectile call actually ran.
6. **Outcome:** visible muzzle/projectile, target hit, damage, reload completion and both-screen agreement.

A receiver-side partner_fire line is not enough to conclude that the engine fired. A visible pose is not enough to conclude that a projectile or damage event occurred. A local ammo change is not enough to conclude that the remote copy applied the same result.

For the 16 December host/client comparison, keep the host and client archives paired. The observed slot/equipment mismatches and differing fire-event records identify a mapping/authority question; they do not yet establish actual projectile creation or damage. That requires engine-side and target-outcome evidence.

## Vehicle and action investigations

- Distinguish a **request**, a **seat/vehicle state**, and the final attachment/pose on each screen.
- A boarding request or seat-chain line does not by itself prove the local player is registered in the engine's native rider list.
- Distinguish a remote action edge from the action's visible animation. A missing animation on one screen may be a presentation gap even when the underlying state transition happened.
- For a refusal, record whether it was an intentional safety gate, a transient precondition, an unsupported state or an actual unexpected rejection. Do not count every refusal as a defect.
- For retrying systems, retain the first attempt and subsequent retry sequence; the final success can hide a delay or repeated failure.

## Minimum evidence bundle for a useful bug report

Include:
- exact game build, mod commit/package and configuration;
- host and guest role, separate PC or same-machine setup, mission/area and approximate scenario;
- both peer logs covering the same interval, plus launcher/Steam logs when connection setup is relevant;
- video or screenshots of both screens for visual/presentation issues;
- the first relevant diagnostic line and surrounding context, not only a filtered counter;
- expected result, observed result, reproducibility and whether the issue occurs in both directions.

If one peer's archive, configuration or video is missing, state that limitation explicitly. Do not infer the missing side.
