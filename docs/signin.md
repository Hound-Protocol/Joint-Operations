# Hound ID and GitHub access (owner)

Status: Current · Updated: 2026-12-03 · Owner: project lead · Decision: [ADR 0021](decisions/0021-github-is-the-login.md)

The website has no sign-in. A **Hound ID is a GitHub account**: the site looks people up by GitHub username and shows their card, certificates and contracts. Everything that needs to know who someone is happens on GitHub, which checks it. There is no server and no secret to look after.

## 1. What GitHub does
| Need | Where | Who decides |
|---|---|---|
| Claim a contract | Comment `/claim` on its issue; `/unclaim` to leave | The **Contract claims** workflow assigns the commenter and refuses suspended contributors |
| Read Staff, Leads or Administration documents | The private repositories `hp-staff` (LV3), `hp-leads` (LV5), `hp-admin` (LV6) | GitHub teams: each team has read access to the repositories its level opens |
| Prove you hold a Hound ID | Sign a one-time challenge with your SSH key on the Verify page | The SSH signing key on your GitHub account ([ADR 0017](decisions/0017-hound-id-sign-in.md) section 1) |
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

## 4. Retiring the old sign-in (once, after Site 2.0.0 is live)
The relay and the sign-in app are no longer used. Remove them so nothing is left running with a secret in it:
1. **Cloudflare:** Workers & Pages → `hp-signin` → Settings → **Delete**. Then Workers KV → the namespace bound as `HP_KV` → **Delete**.
2. **GitHub:** Hound-Protocol → Settings → Developer settings → GitHub Apps → **Hound ID Sign-in** → Advanced → **Delete GitHub App**. This also revokes every token it issued.
3. People who authorized it can remove it from their own list too: GitHub → Settings → Applications → Authorized GitHub Apps.
