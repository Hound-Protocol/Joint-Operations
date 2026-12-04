# 0022: Sign-in returns, identity only
Status: Accepted · Date: 2026-12-04 · Deciders: project lead · Supersedes: decision 1 of [ADR 0021](0021-github-is-the-login.md) · Keeps: the rest of ADR 0021 and [ADR 0017](0017-hound-id-sign-in.md) section 1

## Context
ADR 0021 removed the website's sign-in and its Cloudflare relay on 2026-12-03: the relay held long-lived secrets, kept storage, and did more than sign people in (guest passes, claims). That left one gap. Proving a Hound ID now takes an SSH signing key, and players have no way at all to say who they are on the site. Upcoming features (suggestions, the session browser) need to know at least that much. Players are usually on Steam or Discord rather than GitHub.

A static page still cannot finish a GitHub, Discord or Steam sign-in on its own: GitHub and Discord need a client secret, and Steam's OpenID answer has to be confirmed with Steam from a server.

## Decision
1. **A sign-in Worker returns, doing only sign-in.** `hp-auth` (website repository, `tools/hp-auth`) runs on Cloudflare Workers. It has no storage and keeps no logs. Its only job is to confirm which GitHub, Discord or Steam account a visitor holds.
2. **Identity only.** GitHub is asked for no permissions (public identity) and Discord for `identify`. Each access token is used once to read the account and then revoked; it never leaves the Worker. Steam uses OpenID 2.0, which the Worker confirms with Steam; there is no Steam key and only the Steam ID is used.
3. **A signed pass, checked in the browser.** The Worker signs a short pass (provider, account number, name, picture address for GitHub, 12-hour expiry, the tab's one-time number) with an Ed25519 key that only it holds. The pass travels back in the address fragment, so it never reaches any server. The website checks it against the public key in its configuration (`signin.auth.passKey`) and keeps it in session storage for that tab.
4. **What each account means.** GitHub is the Hound ID, the contributor identity, as before. Steam and Discord are player and community identities and open nothing on the contributor side.
5. **GitHub still does the deciding.** Claims stay `/claim` on the issue, and restricted documents stay in private repositories opened by team. The pass is never used to act on anyone's behalf. Anything that needs write access goes through GitHub's own pages.
6. **Unchanged from ADR 0021.** Looking up any Hound ID by username, *Prove it's you* with an SSH signing key (ADR 0017 section 1), guests through GitHub teams, bans through GitHub's organization block.
7. **Secrets stay with the owner.** The two client secrets and the pass signing key are typed into Cloudflare's secret store from the owner's own computer (`wrangler secret put`). They are never written to a file, a repository or a chat.

## Consequences
- One small server again, but with nothing stored and no write access anywhere. If it leaks, the worst case is forged identity passes until the key is changed (`keygen.mjs`, then `signin.auth.passKey`). Passes grant nothing that GitHub does not check again itself.
- The site's data security policy (`connect-src`) is unchanged. The Worker is only navigated to, never fetched.
- Sign-in stays hidden until `signin.auth.url` and `passKey` are set. Clearing them switches it off; deleting the Worker and the two apps removes it entirely.
- Login protection: a one-time state in an HttpOnly cookie on the Worker, plus the tab's one-time number inside the signed pass. A pass started elsewhere, replayed or expired is refused.

## Alternatives considered
- **Stay without sign-in (ADR 0021):** leaves players with no identity, and contributors with SSH signing as the only proof.
- **Bring back the old relay:** it held storage, guest passes and claims, which is the complexity 0021 removed.
- **Discord's browser-only (implicit) sign-in:** works without a server for Discord alone, but GitHub and Steam still need one, and two mechanisms are harder to keep safe than one.
- **A hosted login service:** a third party sees every sign-in, and costs money at scale.
