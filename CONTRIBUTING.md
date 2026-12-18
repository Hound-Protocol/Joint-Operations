# Contributing to MGSV: Joint Operations

Status: Current · Updated: 2026-12-16

Hound Protocol works like a contract network. Anyone can pick up a contract, deliver it, and leave. Contractors form the **Contractor Department**, one of four departments alongside Administration, Development and Quality ([departments.md](https://github.com/Hound-Protocol/hound-protocol-web/blob/main/Lexicon/departments.md)). This file explains how.

> **Current milestone: Silver 1 (BETA).** Joint Operations has a playable two-player online co-op baseline in Mother Base and Afghanistan/Africa free roam. Testers and reviewers are welcome. Planned contracts become claimable only when the project lead publishes them as open GitHub issues and activates the live board. See [Current status & Priority 1](Lexicon/current-status.md).
>
> **Not sure you can contribute?** Read [Can I Contribute?](Lexicon/guides/HP-GDE-017-can-i-contribute.md): almost certainly yes. Using AI tools? See [Working with AI Assistants](Lexicon/guides/HP-GDE-018-working-with-ai-assistants.md).
>
> **New to GitHub?** Start with [GitHub Basics](Lexicon/guides/HP-GDE-014-github-basics.md) and [joining the Discord](Lexicon/guides/HP-GDE-008-discord-members.md).

## Ground rules
- AI agents (Claude Code and others) read [CLAUDE.md](CLAUDE.md) first; it is also the short version of these rules.
- Fork the repo and open a pull request. Nobody pushes to `main`.
- Sign off every commit (`git commit -s`). Your sign-off certifies that the work is yours and that you license it under the project license.
- Never commit game files, extracted assets, executables, archives, or third-party mod code.
- Research is written in your own words, with sources, in `research/`.
- Nothing may touch Konami's online services, FOB features, or anti-cheat.
- Only builds compiled from reviewed code are tested by the team.

## The contract board
Only published GitHub issues with the `contract` label are claimable. The planned catalogue in `data/contracts.json` is not a live issue until it has been published. The website's Contribute page reads live issues after the project lead activates the board.

| Label | Meaning |
|---|---|
| `contract` | The issue is a contract on the board |
| `module:<name>` | Module it belongs to: `launcher`, `hooks`, `session`, `net`, `modapi`, `lobby`, `web`, `docs`, `testing`, `legal` |
| `difficulty:easy`, `difficulty:medium`, `difficulty:hard` | How demanding the work is. Information only: anyone can take any difficulty |
| `core` | On the Bronze 1 critical path. Development Department only |
| `status:review` | Work is submitted and waiting for review |
| `blocked` | Waiting on another contract |

Dependencies are written in the issue body as `Depends on #12`.

Status on the board:
- **Open:** no assignee.
- **Claimed:** someone has claimed it, in Discord (shown on the issue) or by `/claim` on GitHub (assigned).
- **In review:** has the `status:review` label.
- **Done:** the issue is closed.

## How to take a contract
1. In the **#jobs** channel on Discord press **List jobs**, or look at the Contribute page, and pick an open contract whose dependencies are done. A planned catalogue entry without a published issue cannot be claimed.
2. Press **Claim** on the contract's card in **#jobs**. You sign in as your Discord account and nothing else is needed. The bot writes your Discord name on the GitHub issue, and it shows in the card's Contributors list on the website. Use **Update** to share progress. Several people can claim the same contract. Prefer GitHub? Comment `/claim` on the issue instead (`/unclaim` leaves it).
3. Do the work on a branch in your fork. You need a GitHub account from here on.
4. Open a pull request that says `Closes #<issue>`.
5. The Quality Department reviews it against the acceptance criteria and merges. The contract closes, you get a signed [contributor record](Lexicon/contributor-records.md), and it counts toward your grade.

## Leaving a contract
Leaving is fine. Press **Leave** on your contract's card in **#jobs** and pick a reason (a note is optional); the bot posts the handoff on the issue and frees the contract. If you claimed on GitHub, post a short handoff note on the issue (what is done, what is not, and where the work is) and a maintainer unassigns the contract.

A claim with no sign of life for 14 days gets a "Still on it?" ping in the contract's thread, and is released 7 days later if there is still none. A contract with an open pull request is never released this way.

## Grades
Contractors are graded like Mother Base staff, from E to S++, in each field. Each completed contract also earns a signed [contributor record](Lexicon/contributor-records.md), and grades are counted from those records.

Every completed contract (delivered, reviewed by Quality and merged) earns **points in its field**: 🟢 Easy 2, 🟡 Medium 5, 🔴 Hard 10. The fields are the board's columns: Code, Architecture research, Testing, Design and web, Docs and legal.

- Like Mother Base staff, who hold a grade in each unit, you hold a **grade in each field**. Your **overall grade** is your best one, and that is the role you get on Discord.
- Each grade needs more points than the last, as in the game, so the S grades take sustained, serious work.
- **Commendations** work like medals: Administration can award one for exceptional work. It adds 5 points to every field and is listed publicly with the reason.
- A contract shared by several people gives full points to each of them. Hand-written and AI-assisted work count the same.
- Grades never go down. Leaving and coming back is normal.
- **Grades give no authority over other people** ([HP-POL-007](Lexicon/guides/HP-POL-007-chain-of-command.md)). Reviews by graded contractors are advice: Quality checks and Development decides.

| Grade | Points in the field | Unlocks |
|---|---|---|
| **E** | 1 | Contractor role on Discord, listed on the contributor wall |
| **D** | 4 | Experience in the field |
| **C** | 8 | Experience in the field |
| **B** | 14 | Hold two contracts at once |
| **A** | 22 | Review Easy contracts in this field, as advice to Quality |
| **A+** | 32 | Review Medium contracts in this field |
| **A++** | 50 | Mentor new contractors in this field |
| **S** | 80 | Review Hard contracts in this field |
| **S+** | 125 | Can be invited into a department |
| **S++** | 200 | Candidate for a lead position |

Each contract has a **difficulty**, 🟢 **Easy**, 🟡 **Medium** or 🔴 **Hard**, so you know what you are about to take on. It is information, not a gate: anyone can take any contract. Contracts marked **Core** are reserved for the Development Department when designated in the live issue. The full structure, with the four departments, is in [departments.md](https://github.com/Hound-Protocol/hound-protocol-web/blob/main/Lexicon/departments.md).

## Submitting a mod to the repository
Open an issue with the `mod-submission` label. Include the mod name, version, author, link, and what you tested. Reviewed mods are listed as Compatible or Known issues on the website.
