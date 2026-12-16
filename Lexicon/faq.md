# Frequently Asked Questions

Short answers to common questions. The current capability and evidence summary is in [Current status & Priority 1](current-status.md); the detailed plan is in the [Roadmap](../ROADMAP.md).

## Is Joint Operations playable?

Yes. The current beta provides a fully playable two-player online co-op experience in its supported areas: Mother Base, Afghanistan free roam and Africa free roam. The latest published beta is [Silver 1-F](https://github.com/Hound-Protocol/Joint-Operations/releases/tag/silver-1f). Read its release notes before installing.

## Is the whole game playable in co-op?

No. The supported baseline covers Mother Base and the two free-roam regions. The hospital prologue, story missions, side ops and cutscenes are not generally playable as co-op yet. Campaign support is a separate development phase.

## How many players can join?

The current playable baseline is **two players: one host and one guest**. Three-or-more-player sessions have not been demonstrated. Up to 16 players remains a long-term target, not a current promise.

## What can we do together?

The inherited runtime includes partner movement and presentation, supported player actions and traversal, downed-player recovery, revive and carry flows, shared enemy outcomes, selected alert/CP state, time and weather, travel/progress handoff, supply and Fulton events, and parts of vehicle and companion behaviour. Coverage varies by subsystem and some advanced features have only lab or hidden-worker evidence. See [Current status & Priority 1](current-status.md) for what is accepted, partial or still experimental.

## How do we host and join?

Both players need their own Steam copy of MGSV, the same compatible game build and the same Joint Operations release. Keep Steam running. The host chooses **Play → Host → Host game** and shares the join code or sends a Steam invite. The guest chooses **Play → Join**, selects a character, enters the code or accepts the invite, then continues into the same supported area. The host plays Snake.

## Do we need to be at the same point in the story?

Both games must be able to enter the same supported scene: Mother Base, Afghanistan free roam or Africa free roam. When the guest's co-op save is out of sync, the supported save-handoff flow can stage the host's progress for the guest at the title screen and restart the game once. Read the release notes and two-PC play guide before testing it.

## Does it work on Linux or Steam Deck?

Silver 1-F includes a native Linux launcher package. That establishes that a Linux launcher is packaged, not that in-game co-op is accepted on Linux. The launcher still needs a real desktop/Bazzite test, and Linux/Proton gameplay needs its own two-PC acceptance. Windows is the current gameplay validation path.

## Is there a Session Browser?

Not yet as a live matchmaking service. The website's Session Browser concept is not a production lobby or session registry. Current joining uses the launcher and Steam invite/code flow.

## What happens if the host leaves?

Host migration is not implemented. A host loss must be treated as a session interruption; choose a stable host and report the exact behaviour and logs if the session does not close or recover cleanly.

## Is Joint Operations connected to Konami?

No. Hound Protocol and Joint Operations are independent fan projects. The mod must not access Konami's online services, MGO, FOB or anti-cheat.

## Is Joint Operations free?

Yes. It is free and open source. Hound Protocol does not accept donations or sell the project.

## How can I help?

Testers, reviewers, documentation contributors and developers are welcome. Read [Can I Contribute?](guides/HP-GDE-017-can-i-contribute.md) and join the [Discord](https://discord.gg/N4QdnMubgM). The contract issue board is activated separately by the project lead; do not assume every planned contract is currently claimable.

## How is synchronization handled?

Each player's game still runs its own local simulation. The network layer shares selected events and world facts, with host commitment for key shared outcomes. Enemy perception and AI remain local, so enemy behaviour, animations and positions can diverge. The current model is substantial synchronization, not one perfectly identical simulation on both PCs. See the [world-sync design](../ddt/docs/world-sync-design.md) and [protocol record](../ddt/docs/world-sync-protocol.md).
