# Hound ID, sign-in and GitHub access (owner)

Status: Current · Updated: 2026-12-04 · Owner: project lead · Decisions: [ADR 0021](decisions/0021-github-is-the-login.md), [ADR 0022](decisions/0022-sign-in-returns.md)

A **Hound ID is a GitHub account**: the site looks people up by GitHub username and shows their card, certificates and contracts. Since Site 2.4.0 people can also **sign in** with GitHub (their Hound ID), Steam or Discord (player identities that open nothing for contributors). Everything that decides what someone may do still happens on GitHub, which checks it.

## 0. Sign-in (ADR 0022)
| Part | Where | Notes |
|---|---|---|
| Worker `hp-auth` | Cloudflare Workers, code in the website repository `tools/hp-auth` | No storage, no logs. Setup and key changes: `tools/hp-auth/README.md` |
| GitHub OAuth app *Hound Protocol Sign-in* | GitHub → Settings → Developer settings → OAuth Apps | No permissions requested. Callback: `<worker>/callback/github` |
| Discord application *Hound Protocol* | Discord Developer Portal → OAuth2 | Scope `identify`. Redirect: `<worker>/callback/discord` |
| Steam | Steam OpenID | No key, no app. Only the Steam ID is used |
| Secrets | Cloudflare secret store, typed in by the owner | `GITHUB_CLIENT_ID`, `GITHUB_CLIENT_SECRET`, `DISCORD_CLIENT_ID`, `DISCORD_CLIENT_SECRET`, `PASS_SIGNING_KEY` |
| Website settings | `site/data/config.json` → `signin.auth` | `url` (the Worker) and `passKey` (public half of the signing key). Both empty: sign-in is hidden |

The Worker gives the site a pass, signed and valid for 12 hours, saying which account someone holds. The site checks it in the browser and keeps it for that tab only. The pass is never used to act on anyone's behalf.

**If something goes wrong:** clear `signin.auth.url` to switch sign-in off at once. If the signing key may have leaked, make a new one (`keygen.mjs`) and update `passKey`; old passes stop working immediately. To remove sign-in entirely, delete the Worker, the OAuth app and the Discord redirect.

## 1. What GitHub does
| Need | Where | Who decides |
|---|---|---|
| Claim a contract | Comment `/claim` on its issue; `/unclaim` to leave | The **Contract claims** workflow assigns the commenter and refuses suspended contributors |
| Read Staff, Leads or Administration documents | The private repositories `hp-staff` (LV3), `hp-leads` (LV5), `hp-admin` (LV6) | GitHub teams: each team has read access to the repositories its level opens |
| Prove you hold a Hound ID | **Sign in with GitHub**, or sign a one-time challenge with your SSH key (*Prove it's you*) | GitHub itself, or the SSH signing key on your GitHub account ([ADR 0017](decisions/0017-hound-id-sign-in.md) section 1) |
| Temporary access for a guest | Invite them to the matching team, remove them afterwards | LV7 ([HP-SOP-007](guides/HP-SOP-007-onboarding-offboarding.md)) |

## 2. Private document repositories
| Repository | Clearance | Teams with read access |
|---|---|---|
| `hp-staff` | LV3 and up | contractors, quality, development, administration, owners |
| `hp-leads` | LV5 and up | development, administration, owners |
| `hp-admin` | LV6 and up | administration, owners |

The website's Library shows one drawer per repository, with **Open on GitHub**. The list lives in the website's `site/data/config.json` under `signin.areas`.

## 3. The owner card
The website shows the owner card (LV7) for the GitHub account number in `signin.owner` in the website's configuration. Staff cards come from the signed `data/staff.json` and count only after their signature checks out ([contributor records](contributor-records.md)).

## 4. The old sign-in (retired 2026-12-03)
Replaced on 2026-12-04 by the identity-only sign-in in section 0, which shares nothing with it. The Cloudflare Worker `hp-signin`, its storage `hp-relay` and the GitHub App *Hound ID Sign-in* were deleted on 2026-12-03, together with the website's sign-in, guest pass and relay code (Site 2.1.1). Nothing runs on our side with a secret in it. People who once authorized the app can remove it from their own list: GitHub → Settings → Applications → Authorized GitHub Apps.
