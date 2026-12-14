# 0014: Quiet development until the first playable release
Status: Accepted · Date: 2026-10-22 · Deciders: project lead

## Context
The repository, website and Discord are reachable, but there is nothing to play yet. Announcing too early would bring attention before there is a presentable version and a solid foundation that people can build on ([ADR 0009](https://github.com/Hound-Protocol/hound-protocol-web/blob/main/Lexicon/decisions/0009-departments-and-ranks.md)).

## Decision
1. **Joint Operations is not made actively public until the first playable release.** No announcements, launch posts, trailers or promotion on Reddit, forums, YouTube or social media before the first playable release.
2. The repository, website and Discord stay online. People who find them are welcome, and nothing is hidden or secret: we work in the open, we just do not advertise.
3. **Recruiting before the first playable release is personal and quiet:** direct invitations and word of mouth for the Quality and Administration departments. The recruiting kit ([recruiting.md](../recruiting.md)) is prepared but not posted.
4. Contracts stay on the website's board and are not published as GitHub issues to the public until the lead decides (tools/publish_contracts.py stays in dry run).
5. The project takes no donations ([ADR 0039](0039-no-donations.md), which replaces ADR 0010).
6. The first playable tier release is the public launch: release, announcement, recruiting posts and contracts open together. Under ADR 0028, the first playable tier is Bronze 1 (ALPHA); the launch gate still requires the playable build and lead sign-off.

## Consequences
- Dev log and releases keep being published on the website and GitHub, without promotion.
- Anyone posting about the project before the first playable release should check with Administration first.
