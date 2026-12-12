# 0029: Web API and identity (first draft)
Status: Accepted (lead's go, 2026-12-12; A to D take their proposed answers) · Date: 2026-12-07 · Deciders: project lead · Amends: [ADR 0008](0008-browser-launch.md) · Builds on: [ADR 0011](0011-keycard-access.md), [ADR 0019](0019-bans-across-accounts.md), [ADR 0022](0022-sign-in-returns.md)

> Accepted by the lead on 2026-12-12, with the proposed answers to A to D. Accepting the record builds nothing: none of the registry features below are built, and the website sign-in stays hidden until the owner sets it up. Any new endpoint or secret still needs the owner.
> A to D have proposed answers (section 9). E to I were answered by the lead on 2026-12-07 (section 9). One new question, J, is open.

## 1. What exists today (survey)

**Workbench** (`workbench/src/core.rs`): outbound HTTPS to GitHub only.
| Call | Purpose |
|---|---|
| `GET api.github.com/repos/Hound-Protocol/Joint-Operations/releases?per_page=20` | Find the newest tier build (Bronze, Silver, ...) and loader |
| `GET …/releases/tags/{tag}` | Find the asset URLs of one release |
| `GET github.com/…/releases/download/<tag>/<asset>` and `SHA256SUMS.txt` | One-click update; hash checked; URLs outside the project's own releases are refused |

The Workbench has no account, no upload and no server of ours. Reports are zips that testers post by hand in `#probe-reports`.

**Loader** (`native/loader`): no HTTP. Its only network is Steam Networking Messages and Sockets between players. Steam IDs are masked in every log (`7656...2572`). The partner is set in `jointops.ini` under `[handshake]`.

**CI** (`.github/workflows`): `workbench.yml` publishes tier builds and posts to Discord through a webhook secret; `claims.yml` and `standing.yml` run the claim and standing bots.

**Data** (`data/*.json`, public, read by the site): contracts, docs, guides, records, staff, certificates, infractions, `records-key.json` (signature key). Records, staff, certificates and infractions are empty today.

**Website** (`Hound-Protocol/joint-operations-web`, read on `main`, not in this checkout): static GitHub Pages. It reads GitHub's public API (contract issues, releases, commits, public profiles and SSH signing keys).

**`hp-auth`** (`tools/hp-auth` in the website repository, merged in Site 2.4.0, PR #6):
| Route | What it does |
|---|---|
| `/start/<github\|discord\|steam>?n=…` | Sends the visitor to the provider. Sets a one-time state cookie (10 minutes, HttpOnly) on the Worker's own address |
| `/callback/<provider>` | Confirms the account, signs a pass, redirects to `SITE_URL#/signin/<pass>` |
| `/health` | Which settings are present, yes or no |

The pass is `base64url(JSON).base64url(Ed25519 signature)`. Fields: `v` (1), `p` (provider), `id` (account number as text), `login`, `name`, `avatar` (GitHub only), `n` (the tab's one-time number), `iat`, `exp` (12 hours). Steam passes carry only `id`; `login` and `name` are empty. The website checks the signature against `signin.auth.passKey`.

**Sign-in is not switched on.** On `main`, `site/data/config.json` has `signin.auth.url` and `passKey` both empty, so the site hides sign-in. The code is merged; whether the Worker is deployed is unknown (the lead said an earlier Worker was deleted and a new one scrapped).

**Sessions page** (`site/src/js/14-sessions.js`): a working mock-up reading `site/data/servers.json`, which is an empty list. Its fields are `name`, `host`, `details`, `players`, `maxPlayers`, `status`, `ping`, `region`. It sorts and filters in the browser, has a "live hook" flag, and its "Host a session" button is disabled until 0.1.

**Not surveyed:** the Discord bot, and the lead's own write-up of the API standard (promised, not yet in the repository).

## 2. Principles
1. **One identity issuer.** `hp-auth` stays the only place that talks to GitHub, Discord and Steam sign-in. It stays stateless (ADR 0022).
2. **The keycard is authorization.** It is derived, never stored by the API: LV0 from the ban record, LV2 for any signed-in account, LV3 and up from GitHub teams or the signed staff roster (ADR 0011). A banned card loses every tool.
3. **Checked on the server.** The site only shows or hides. Every call is checked by the API.
4. **GitHub still decides what GitHub decides.** Claims, restricted documents and releases stay on GitHub. No API is built for them.
5. **Little state, all of it listed** in the privacy notice before launch.

## 3. Proposal: two Workers
| Worker | Job | State |
|---|---|---|
| `hp-auth` (exists, ADR 0022) | Confirm a GitHub, Discord or Steam account; sign a pass | None |
| `hp-registry` (new) | Session registry, join tickets, account links, bans | Small key-value or SQL store |

`hp-registry` never sees a provider token. It verifies the pass signature against the public key published as `signin.auth.passKey`, checks `exp`, and reads `p` and `id` from it. It ignores `login`, `name` and `avatar`, so it stores none of them. Because `n` binds a pass to one browser tab, the website sends the pass and the registry must not require `n` to match. The pass is short-lived, so every call also re-checks the ban list.

### Who calls what
| Caller | Identity it presents | Calls |
|---|---|---|
| Website (signed in) | The 12-hour pass as a bearer token | Everything below |
| Any registered user (GitHub or Steam pass) | The pass as a bearer token | Session list and detail. Anonymous bots and community sites can no longer read it |
| Host plugin | A **host key** from registering (ADR 0008) | Heartbeat, end, tickets |
| Workbench | Nothing in v1: it only reads public GitHub Releases | None |
| Launcher | The join ticket from the `jointops://` link | Joins with that ticket; no sign-in (question A) |
| Host plugin (before it has a host key) | A one-time host code made on the website | Redeems it for a host key |

## 4. Registry API v1
The machine-readable draft is `Lexicon/api/openapi.json` (OpenAPI 3.1, 12 operations). `Lexicon/api/mock-sessions.json` is a made-up `GET /sessions` answer for contract C24. Both are drafts; the folder is a placeholder until question H is answered.

Base `/v1`, JSON, UTF-8. Changes inside `/v1` only add. The contract lives in one OpenAPI file in the repository.

| Call | Auth | Notes |
|---|---|---|
| `GET /sessions` | pass (GitHub or Steam) | Registered users only (question F). Public fields only. Filters: `region`, `mission`, `free_slots`, `mod_version`, `password`. Cursor paging |
| `GET /sessions/{id}` | pass (GitHub or Steam) | One session |
| `POST /sessions/prepare` | pass at LV2+ with a linked Steam account | Website only. Returns a one-time host code (valid 10 minutes). Host must opt in to public listing |
| `POST /sessions` | one-time host code | Host plugin redeems the code. Returns the session ID and a private host key |
| `PUT /sessions/{id}` | host key | Heartbeat every 30 s. No heartbeat for 90 s removes the session |
| `DELETE /sessions/{id}` | host key | End it |
| `POST /sessions/{id}/reserve` | pass at LV2+ with a linked Steam account | Returns a join ticket valid 2 minutes. One open ticket per account |
| `GET /sessions/{id}/tickets` | host key | Pending tickets, to check joiners |
| `POST /sessions/{id}/redeem` | the join ticket | **New, a gap in ADR 0008.** The launcher trades a valid ticket for the Steam lobby ID. ADR 0008 says only the launcher receives the lobby ID, but lists no call that gives it |
| `GET /me` | pass | Account, keycard level, linked providers |
| `POST /me/links/steam` | pass (GitHub) plus a Steam pass | Link a Steam account to the GitHub account (contract F08) |
| `POST /sessions/{id}/report` | pass at LV2+ | Report a server; moderators remove listings |

**Public fields:** session ID, display name, host name (opt-in), region, mission or free roam, players (n/16), mod version, game build, password flag, created time. **Never public:** lobby ID, Steam IDs, IP addresses. The lobby ID goes only to a launcher holding a valid ticket.

### Compatibility
- **Breaking changes** need `/v2`: removing or renaming a field or endpoint, changing a type or meaning, making an optional field required, or adding a required request parameter. Adding endpoints, optional request fields and response fields is not breaking and stays in `/v1`.
- **Clients ignore unknown fields.** The Workbench, the loader and the website must not fail on a response field they do not know. This is what makes additions safe.
- **Deprecation.** When `/v2` ships, `/v1` stays available for at least 6 months (proposed; the lead sets the period). A retiring version answers with `Deprecation` and `Sunset` headers (RFC 8594) and the date is announced in the changelog.
- **Conventions.** Timestamps are RFC 3339 in UTC. A 429 answer carries `Retry-After`. Error bodies keep the simple `Error` shape in the OpenAPI file (moving to RFC 9457 problem details is possible later and would be additive).

### Mapping to the website's Sessions page
The page's `servers.json` fields and the public fields above differ. The website would read `GET /sessions` and map as follows. Fields with no source stay empty; new fields are added to the page later.
| `servers.json` field | Registry field | Note |
|---|---|---|
| `name` | display name | |
| `host` | host name | Opt-in, so often empty |
| `details` | mission or free roam, mod version | The page joins them as text today |
| `players`, `maxPlayers` | players (n/16) | |
| `status` | derived | Open, Full or In progress, from players and session state |
| `ping` | none | The registry cannot measure ping. The launcher measures it (ADR 0008). The page shows a dash until then |
| `region` | region | |
| (none) | game build, password flag, created time | New columns or filters |

**Errors:** `{ "error": { "code": "banned", "message": "…" } }` with codes `unauthorized`, `banned`, `forbidden`, `not_found`, `rate_limited`, `session_full`, `ticket_expired`, `invalid`.
**Limits:** per-IP rate limit on registration and reservation; CORS limited to the site's origin; request bodies capped.

## 5. Identity and bans
- **Link record.** When someone holds both a GitHub pass and a Steam pass, `POST /me/links/steam` stores `github_id ↔ steam_id` in the registry's store, one key-value record each way and nothing else. One Steam account links to one GitHub account. It is deleted on request or if the account is removed (question B).
- **Ban check.** Every call checks the GitHub account number and the linked Steam ID against the ban list. Banning a GitHub account bans its linked Steam account too (ADR 0019). The list is a private namespace in `hp-registry` holding only IDs and dates; reasons and appeals stay in the private `hp-admin` record (question D).
- **Keycard level.** Player calls need LV2 (a valid pass) and a linked Steam account. The few staff calls (such as removing a listing) check the signed `staff.json` roster. The registry holds no GitHub org-read secret (question C).
- **New accounts.** GitHub accounts younger than 30 days stay at LV2 (ADR 0019).

## 6. Other surfaces from the lead's list
| Surface | Proposal |
|---|---|
| Tier build releases | **No API.** GitHub Releases already provide versions, assets and checksums, and the Workbench already refuses anything else |
| Contribution panel | **No API.** The contract board reads GitHub issues. The pass only gates what the panel shows |
| Tester status | `GET /me` (level, grade from the signed records) |
| Report upload | **Later.** Reports can hold crash dumps (game memory) and Steam names. Needs consent, dump stripping on the client, size limits and a retention rule first. Today's manual upload to `#probe-reports` stays |

## 7. Privacy delta (notice to update before launch)
`Lexicon/privacy.md` says the sign-in service stores nothing. The registry stores: live session data (deleted when the session ends), join tickets (minutes), rate-limit records (24 hours), the GitHub-Steam link (until the person asks for removal or is banned), and the ban list (private, with appeals under HP-SOP-011). Full Steam IDs are stored privately and never published (public text keeps `7656...1234`).

## 8. Order of work
0. `hp-auth` deployed and switched on by the owner (secrets typed by the owner, then `signin.auth.url` and `passKey` set). Nothing below works for signed-in users until then.
1. This ADR reviewed. Privacy notice drafted.
2. OpenAPI file and a **mock registry JSON**: unblocks contract C24 with no server.
3. `hp-registry` read-only: list and detail.
4. Host registration, heartbeat, Steam link, bans.
5. Reserve and tickets, with the launcher (R14).
6. Optional: reports upload.

## 9. Questions A to E: proposed answers
- **A. How do desktop tools prove who they are? Proposed: they don't, in v1.** The Workbench needs no account. The launcher joins with the ticket in the link. A host signs in on the website, calls `POST /sessions/prepare` and gets a one-time code; the host plugin redeems it for a host key. This needs no OAuth in the game and no new `hp-auth` endpoint, but the host must open the website once. Revisit with GitHub device flow exchanged at `hp-auth` if the Workbench ever needs account actions such as report upload.
- **B. Where does the GitHub-Steam link live? Proposed: the registry's store, not the roster.** The roster is public, and full Steam IDs must never be public (ADR 0008, CLAUDE.md rule 5). Read ADR 0019's "the roster and the private ban record hold the links" as the private `hp-admin` record. List the retention in the privacy notice.
- **C. How does the registry learn the keycard? Proposed: v1 needs only LV2 for players.** Staff calls use the signed `staff.json` roster, which is public and needs no secret. No GitHub org-read secret in the Worker (the long-lived secret ADR 0021 removed). Caveat: ADR 0011 derives LV3 contractors from GitHub teams, not the roster, so revisit if contractors need registry powers.
- **D. Where is the private ban list kept? Proposed: a private namespace in `hp-registry`,** IDs and dates only, written by the owner or LV6 through an owner-run command, never an agent. The GitHub side stays with the organization block (ADR 0019).
- **E. Answered: the keycard is not linked to the Hound bot at all** (lead, 2026-12-07). The registry has nothing to align with.

## Answered by the lead (2026-12-07)
- **F. The session list is open only to registered users.** One of a GitHub or a Steam sign-in is enough. A Steam ID is required to play Joint Operations, because that is how sessions connect. This replaces ADR 0008's "anyone". The lead confirmed in writing (2026-12-07) that "anyone" was an old-document habit: anyone logged in with GitHub or Steam has access. ADR 0008 is to be amended to match (its two `Anyone` rows become `Signed-in (GitHub or Steam)`). Consequences: the website must sign people in before the Sessions page shows anything, and the Discord bot or a community site cannot read the list without a pass of its own.
- **G. Hosting: the same Cloudflare account as `hp-auth`.** Agreed. The lead keeps three hidden repositories on GitHub for secrets and data (the private `hp-staff`, `hp-leads` and `hp-admin`).
- **H. The OpenAPI file lives in `Joint-Operations`**, here under `Lexicon/api/`.
- **I. The lead offered to deploy `hp-auth`.** Accepted in principle: only the owner can deploy it and type the secrets. See step 0 of the order of work.

## Decisions made
- **Versioning (2026-12-08).** The version is in the path (`/v1`). It goes up to `/v2` only for a major, breaking change. Ordinary development and new endpoints stay in the same version, so clients never break. Added fields and endpoints are therefore allowed in `v1`; renaming or removing one, or changing its meaning, needs `v2`. The OpenAPI file's `info.version` follows the same rule. Naming rules beyond that were not given, so we keep the style of the ADR 0008 table (plural nouns, lowercase, `snake_case` fields).
- **Steam-only accounts (2026-12-07).** A Steam account is a standard member, LV2, the same as a GitHub sign-in. A Steam-only account has no GitHub number, so it is banned by Steam ID in the private ban list. A linked account is banned under both. ADRs 0011, 0019 and 0008 are amended to match.

## Still open
- Whether a PR needs one approval before merge, or only passing checks (a project rule, not an API decision).
