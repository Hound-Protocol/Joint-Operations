# Using the Website and Documentation
Code: HP-GDE-015 · Version 2.1 · Effective 2026-12-16 · Owner: Administration · For: everyone

The website at **hound-protocol.github.io/joint-operations-web** is the project's front door. It reads most of its content live from the repository, so what you see is current. This guide explains each section, how to find anything in the documentation, and how your Hound ID works.

## 1. Getting around
- **Main menu:** the first screen. Arrow keys and Enter work, as in a game menu. The panels beside it describe the project and the team.
- **Section bar:** the row of tabs at the top of every page. The line under it describes the tab you point at.
- **Keyboard:** ← and → switch sections, Esc returns to the menu.
- **Position marker:** on long pages, an orange chevron beside the right-hand ruler shows how far down you are (000 to 100); it turns green at the end. It hides when the page fits, on phones and on narrow screens.
- **Top bar:** the website's version (*Site 2.0.0*, build and commit) and the mod's stage, then **messages**, **View Profile**, and your **Hound ID**: once you have proven it (section 5), your picture, name, card and level, in your level's colour; otherwise *Look up · prove it's you*. On phones only the messages, the profile button and a compact card show; the version is under **Options → Site build**.
- **Options:** effects, motion, sound, text size and contrast. Choose **Performance** on older computers, or **Calm** if motion bothers you. Settings stay in your browser.

## 2. The sections
| Section | What you find there |
|---|---|
| **About** | What Joint Operations is, and where to start: the Overview, Can I Contribute?, Linux and Proton, and this guide |
| **Roadmap** | Joint Operations Motherbase: one platform per phase, filled as tasks are done. Click a platform to see its tasks |
| **Download** | Current Silver release assets, install steps for Windows and Linux, known issues and requirements |
| **Sessions** | Session Browser concept and session information. It is not a production lobby or matchmaking service; current joining uses the launcher and Steam code/invite flow |
| **Contribute** | Planned contract catalogue, live GitHub issues when activated, difficulty and contractor grades |
| **Team** | Hound Protocol, the chain of command, departments and open positions |
| **Mods** | Mods tested to work with Joint Operations, and how to submit one |
| **Docs** | All documentation, in two zones (below) |
| **Verify** | Signed contributor records, staff keycards, and proving a Hound ID |
| **Profile** | Your keycard and your restricted documents, after signing in |

## 3. Documentation: two zones
The **Docs** tab first asks you to **choose a zone**: two large buttons, the **Library** (steel blue, a filing cabinet) and the **Handbook** (gold, a ring binder). Once inside, the same two zones sit as buttons at the top: **Switch →** takes you to the other one.

**Library:** plans, decision records, research, technical, community, project and legal documents, kept in drawers like a filing cabinet. It always opens on the **Overview**. The Project drawer also holds the **Changelog** (every release) and the **Dev Log** (news and notes, updated regularly).
- Open a drawer to see its folders; each folder shows a file number such as ADR-0012 or RES-03. One drawer is open at a time: opening another closes the rest.
- The open document lies on the right. Its paper shows its class: ruled paper for decisions, triangle grid for research, millimetre paper for technical, green bars for community, pinstripes for project, a yellow pad for legal.
- **Clearance:** a line above every document shows **Access granted** and its level: LV1 (public) for everything in the public repository, LV3 to LV6 for restricted documents. The **Staff**, **Leads** and **Administration** drawers hold restricted documents: you see their files when your card and GitHub both allow it. Otherwise the drawer is locked, and opening it shows **Access denied** with the level required. Contact Administration if you think you should have access.
- **GitHub** opens the source file; **Suggest an edit** lets you propose a change ([GitHub Basics](HP-GDE-014-github-basics.md)); **Copy link** copies a direct link to that document.

**Handbook:** the guides, policies and procedures, as A4 sheets you can print or download as PDF, kept in three colour-coded folders (Guides, Policies, Procedures). The Handbook always opens on its folders: click one to lay its sheets out; another folder sends them back first. **Return to Handbook Library** on a sheet brings you back to its folder.
- **Filter:** choose **Name** or **Content** beside the box, then type a word, part of one, or a topic (Ctrl+K or / jumps there). The sheets narrow as you type; the text of every document counts too, and everyday words find their handbook terms (`ban` finds suspensions, `linux` finds Proton, `login` finds sign-in). Enter opens the first sheet, Esc clears.
- Filter by audience: Players, Contributors, Quality, Administration. Both filters work together.
- The coloured stripe on the right edge names the type: Guide (ochre), Policy (red), Procedure (blue).
- **Print** prints the sheet on A4; **Download PDF** saves it.

## 4. Searching
Choose **Search by Name** (file numbers and titles, the default) or **Content** (what the documents say). The search box in the Library searches **the Library only**, and shows its results **as the folders themselves**: drawers without a match disappear, and the matching folders stay in their drawers, best match first. Press **Ctrl+K** or **/** anywhere on the page to jump to it.
- Every word you type must appear, in the file number, the title or the text. Add words to narrow the results: `steam sockets`.
- **File numbers** work, even shortened: `adr 12` finds ADR-0012, `res 3` finds RES-03.
- Word endings are forgiven: `appeals` also finds `appeal`.
- A folder marked **In text** matches inside the document, not in its title.
- **↑ ↓** move between the matching folders, **Enter** opens the selected one, **Esc** clears the search. You stay in the Library.
- The opened document highlights your words and scrolls to the first one.
- Guides, policies and procedures live in the **Handbook**, which has its own filter (section 3).

## 5. Your Hound ID
Your Hound ID is your **GitHub account**. The website has no sign-in of its own ([ADR 0021](../decisions/0021-github-is-the-login.md)): everything that needs to know who you are happens on GitHub, which checks it.
1. **See your card:** open **Profile** (the gear in the top bar), type your GitHub username and press **Show my Hound ID**. Every account holds a member card (**LV2**). Staff see their signed staff card, which counts only after its signature checks out in your browser. Your certificates and the contracts you work on show beside it.
2. **Prove it's you:** anyone can look up anyone, so every card says *Not proven*. On your own card, press **Prove it's you**, run the command it shows (it signs a one-time challenge with your SSH signing key) and paste what it prints. Once the browser has checked it against your GitHub account, your card shows in the top bar for that tab. The key must be added on GitHub as a **signing key** ([HP-GDE-009](HP-GDE-009-grades-records-hound-ids.md)).
3. **Claim a contract:** first confirm the board is in live-issue mode. A catalogue plan is not claimable until its GitHub issue has been published and is open. Then press **Claim on GitHub** on the issue card. It copies `/claim` and opens the issue; paste it as a comment. GitHub assigns you, and the board shows your claim within about two minutes. `/unclaim` leaves it ([HP-SOP-001](HP-SOP-001-contract-lifecycle.md)).
4. **Restricted documents** (Staff LV3, Leads LV5, Administration LV6) live in private GitHub repositories. The Library's restricted drawers show **Open on GitHub**; GitHub opens them to the members of the matching Hound-Protocol team. GitHub shows *404* when your account is not in the team yet: ask Administration.
5. **Guests** the owner knows are invited to the right GitHub team for as long as they need it, then removed ([HP-SOP-007](HP-SOP-007-onboarding-offboarding.md)).

**Access granted and access restricted:** a profile lists what every level opens, split at that person's clearance.

**Roster:** the Team page lists everyone holding a signed card, grouped by clearance.

**Banned accounts (LV0)** cannot claim contracts or join sessions ([HP-SOP-012](HP-SOP-012-bans.md)).

**New versions:** when a new release is live while you have the site open, a small notice at the top offers to reload.

## 6. Checking people and records
- **Verify → Hound staff:** look up a Hound ID, GitHub name or Discord ID to see whether someone is real staff.
- **Prove a Hound ID:** a card can be copied, so ask the person to sign a one-time challenge with their SSH key ([HP-GDE-009](HP-GDE-009-grades-records-hound-ids.md)).
- **Records:** every completed contract earns a signed record; the page checks each signature in your browser.

## 7. If something looks wrong
- Hard-refresh the page (Ctrl+Shift+R) after a release; your browser may be showing a cached copy.
- **Options → Refresh now** reloads the data read from GitHub.
- "GitHub unreachable · showing bundled data" means GitHub's API did not answer (often a rate limit). The page still works with the copy built into the site.
- **Firewalls and privacy tools** (Portmaster, uBlock Origin, Pi-hole, NextDNS, school or work networks) can block GitHub's addresses. Allow these for your browser:

  | Address | Used for |
  |---|---|
  | `hound-protocol.github.io` | The website |
  | `api.github.com`, `raw.githubusercontent.com` | Contracts, releases, Hound IDs and documents |
  | `github.com`, `avatars.githubusercontent.com` | Claiming contracts, restricted documents, profile pictures |

  In **Portmaster**: open your browser in the app list → **Settings** → **Rules** (Outgoing Rules) and add one line per address, for example `+ api.github.com`. Then reload the page.
- Still wrong? [Report it](HP-GDE-016-reporting-a-problem.md).
