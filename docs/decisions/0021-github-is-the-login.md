# 0021: GitHub is the login
Status: Accepted, decision 1 superseded by [ADR 0022](0022-sign-in-returns.md) (2026-12-04) · Date: 2026-12-03 · Deciders: project lead · Supersedes: the sign-in part of [ADR 0017](0017-hound-id-sign-in.md) · Refines: [ADR 0011](0011-keycard-access.md)

## Context
Since v0.0.22 the website signed people in with GitHub through a relay on Cloudflare Workers ([ADR 0017](0017-hound-id-sign-in.md)). The relay held the GitHub App's client secret, issued guest passes and recorded contract claims. It worked, but it was one more server to deploy, update and protect, with a secret in it, and it fell behind the site more than once.

The website is static (GitHub Pages). A static page cannot finish a GitHub sign-in on its own: GitHub's web sign-in needs a secret that a browser must never hold, and its device sign-in cannot be called from a web page. So every in-site sign-in needs a server somewhere.

Everything that actually needs to know who someone is already happens on GitHub: contracts are GitHub issues, claims are assignments, restricted documents are private repositories opened by team.

## Decision
1. **No sign-in on the website and no relay.** The Cloudflare Worker is retired.
2. **A Hound ID is a GitHub account.** The site looks people up by GitHub username, through GitHub's public profile API, and shows their card: an active staff card once its signature checks out against the published records key, the owner card named in the site's configuration, or a member card (LV2) for anyone else. Certificates and contracts that name the account show with it.
3. **Proof, not trust** (revised 2026-12-03, Site 2.1.0): every looked-up card says *Not proven*. **Prove it's you** has the person sign a one-time challenge with an SSH signing key on their GitHub account (section 1 of ADR 0017); the browser checks it against GitHub's public key list, and only then does the top bar show their card, for that tab. The first version's "This is me", which remembered any username without proof, was removed.
4. **Claims happen on GitHub:** comment `/claim` on a contract's issue (`/unclaim` to leave). The claims workflow assigns the commenter, refuses suspended contributors and keeps the `status:claimed` label. The contract board reads issues from GitHub and checks again every two minutes while it is open.
5. **Restricted documents are read on GitHub:** the Library's restricted drawers link to the private repositories (`hp-staff`, `hp-leads`, `hp-admin`), which GitHub opens to the members of the right teams.
6. **Guests** are invited to the matching GitHub team for as long as they need, and removed afterwards (HP-SOP-007).
7. **Proof of identity** stays as in ADR 0017 section 1: the holder's SSH signing key, checked on the Verify page.

## Consequences
- No server, no secret and nothing to deploy beyond GitHub Pages. The site's security policy no longer allows any outside host except GitHub and Discord.
- Lost: the sign-in window and keycard reveal, guest passes on the site, and claiming with one click. Claiming takes one comment on GitHub instead.
- Anyone can look up anyone's Hound ID; it shows only public GitHub data and the project's public, signed records.
- Visitors share GitHub's limit of 60 API requests an hour per address. The board checks every two minutes and caches its answers, which stays inside it.
- The Cloudflare Worker, its storage and the GitHub App *Hound ID Sign-in* were deleted on 2026-12-03, and the site's sign-in code removed in Site 2.1.1 ([Hound ID and GitHub access](../signin.md)).

## Alternatives considered
- **Keep the Cloudflare Worker:** works and is free, but keeps a server and a secret alive for convenience features.
- **Move the relay to Netlify, Vercel or Deno Deploy:** the same server in another place.
- **Trello or another board for claims:** a second copy of the contracts that drifts away from GitHub.
