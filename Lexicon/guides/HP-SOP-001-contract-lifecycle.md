# Contract Lifecycle
Code: HP-SOP-001 · Version 1.3 · Effective 2026-12-03 · Owner: Development · Used by: Development, Quality, contractors

## Purpose
How a piece of work goes from an idea to a signed contributor record.

## Stages
| # | Stage | Who | Done when |
|---|---|---|---|
| 1 | **Draft** | Development | Entry in `data/contracts.json` with goal, deliverable, acceptance criteria, and difficulty |
| 2 | **Publish** | Development | Issue created with `tools/publish_contracts.py`, labels `contract`, `module:*`, `difficulty:easy|medium|hard`, and `core` where it applies |
| 3 | **Claim** | Contractor | Press **Claim** on the contract's card in Discord `#jobs` (the website's **Claim in Discord** button opens the server). The bot records the claim on the issue and the website shows it on the card. Commenting `/claim` on the GitHub issue still works: the Contract claims workflow assigns them at once. Several people can claim one contract (up to 10) |
| 4 | **Deliver** | Contractor | Pull request with `Closes #<issue>`, template filled in |
| 5 | **Review** | Quality | Every acceptance criterion checked, CI green ([HP-SOP-002](HP-SOP-002-pull-request-review.md)) |
| 6 | **Merge** | Quality | Pull request merged, issue closes |
| 7 | **Record** | Administration | Signed record issued ([HP-SOP-004](HP-SOP-004-records-and-ranks.md)) |

## Writing a good contract
- One clear outcome. If it has two, split it.
- Acceptance criteria a stranger can check without asking you.
- Difficulty by the skill it needs: Easy (clear steps, small scope), Medium (some research or a test rig), Hard (unknown ground, deep skills). Mark **Core** for anything on the Bronze 1 critical path.
- List dependencies, and background links to research and decisions.

## Claiming
- **Claim** to join a contract and **Leave** to leave it, both buttons on the card in `#jobs` (or `/claim` and `/unclaim` on the GitHub issue). Several people can work on one contract together. Agree who does what on the issue.
- One open contract per person, two from grade B upward ([departments.md](https://github.com/Hound-Protocol/hound-protocol-web/blob/main/Lexicon/departments.md)). Difficulty never limits who can take a contract.
- Claims made in Discord: if there is no sign of life (an **Update**, a post in the contract's thread, or an open pull request) for 14 days, the bot asks "Still on it?" in the thread. After 7 more days without an answer it releases the claim. Claims made on GitHub: a maintainer asks after 14 days and unassigns after 7 more.

## Handoff when leaving
Post on the issue:
```
Handoff: what is done / what is not / where the work is (branch link) / anything surprising
```
Then a maintainer unassigns the contract. Partial work can still be credited when someone finishes it, by agreement.

## Changing a contract
Changes to acceptance criteria after a claim need the contractor's agreement, recorded on the issue.
