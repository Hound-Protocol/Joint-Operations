# 0038: A private lab for new second-slot research, published at milestones
Status: Accepted (lead's go, 2026-12-14) · Date: 2026-12-14 · Deciders: project lead

## Context
The second-slot work (how the game builds and activates a second player) is the hard part of Bronze 1. Our public records already carry exact offsets and field layouts, and another modder showed an unproven claim that he has a similar mod. The lead wants a head start without giving up open source. Everything already published stays in the public git history, because we never force-push.

## Decision
1. A **private repository** `Hound-Protocol/joint-operations-lab` holds new second-slot test records, exact offsets and unfinished probe code.
2. At each milestone the lead decides what is published. The record is then copied here in our own words with a summary, and the lab commit hash goes into the release notes.
3. Seven existing test-run records of the second-slot work moved to the lab. Their files here are now short stubs with a public summary and no offsets, so links keep working.
4. **Amendment (2026-12-14, lead's go):** the manager probe and manager watch code, with their host tests, moved to the lab (`loader-overlay/`). Public `main` keeps no-op stubs under the same file names, so the loader builds and starts the same. New probe code is written in the lab. Test blocks build a clean copy of public `main` with the lab files laid over it. Earlier versions stay in the public history.
5. Everything else stays public: loader, Workbench, website, documents, decisions, releases, licence. The older static research notes also stay, because many documents link to them.
6. New code is licensed as before. Publishing later does not change the licence (GPL-3.0-only, CC BY-SA 4.0 for text).

## Consequences
- Future test blocks build from the lab repository. The lead's PC needs access to it; the blocks check that.
- The public CI does not cover the lab. The same checks run before each lab push.
- Old history stays visible. This protects new work only.
- A build given to testers still comes with its source under the GPL, and the GPL does not allow a ban on sharing it. Watermarks can trace a leak but not prevent one. Private testing depends on trust.
- The lab is a delay, not a closed project. We say so in the documents.

## Alternatives considered
- **Stay fully public:** open and simple, but gives away the new findings while they are the lead we need.
- **Everything private until release:** the strongest delay, but it breaks the open-source promise, the website and the contract board, and does not hide old history.
- **A non-open licence:** rejected in the licence discussion of 2026-12-14; it would end the open-source project.
