# 0019: Bans across linked accounts (LV0)
Status: Accepted · Date: 2026-10-23 · Deciders: project lead

## Context
Hound Protocol needs a way to keep a person out who must not take part any more, even if they rename accounts, use a VPN or make new accounts. A static website cannot enforce anything by itself, and IP or device bans are both easy to get around and personal data under EU law.

## Decision
1. **GitHub is the root identity for contributors.** Contributor work needs a GitHub sign-in. Bans use the GitHub **account number**, which survives renames. A Steam-only account is a standard member (LV2, [ADR 0011](0011-keycard-access.md)) and has no GitHub number, so it is banned by **Steam ID** in the private ban list (amended by [ADR 0029](0029-web-api-and-identity.md), 2026-12-07).
2. **Sessions need Steam** (with the session browser, ADR 0008). The Steam account is linked to the GitHub account. A Steam ban is expensive to dodge: a new account must buy the game again.
3. **One ban covers every linked account:** GitHub, Discord and Steam. A linked account is banned under both its GitHub number and its Steam ID. The signed roster and the private ban record in `hp-admin` hold the links.
4. **Enforced where it cannot be bypassed:** GitHub's organization block stops comments (and so `/claim`), issues and pull requests, and removing the account from its teams closes the restricted documents (since 2026-12-03 there is no website sign-in, [ADR 0021](0021-github-is-the-login.md)); Discord bans the linked user; the session registry and hosts refuse banned Steam IDs.
5. **No IP bans and no device fingerprinting.**
6. **New-account gate:** accounts younger than 30 days get nothing above LV2 without a check by Administration.
7. **The ban list is private.** The public roster lists only members in good standing. Administration (LV6) and the owner may ban; appeals stay open through HP-SOP-011.

The procedure is [HP-SOP-012](../guides/HP-SOP-012-bans.md).

## Consequences
- ~~The relay holds the banned GitHub numbers as a secret setting.~~ Retired with the relay on 2026-12-03; the organization block does this job.
- Linking Discord and Steam to GitHub becomes part of the Hound ID (signed roster), so a ban reaches all three.
- A determined person can still make a new GitHub account; the 30-day gate, Administration's checks and the Steam purchase make it slow and costly.

## Alternatives considered
- **IP bans:** rejected. Trivial to bypass with a VPN, they hit innocent people on shared networks, and they are personal data.
- **Device fingerprinting:** rejected. Invasive, needs consent, and is bypassed by another browser.
- **A public ban list:** rejected for now. It names people; a private record with appeals is fairer.
