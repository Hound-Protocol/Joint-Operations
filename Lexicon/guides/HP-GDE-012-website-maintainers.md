# Website Maintainer Guide
Code: HP-GDE-012 · Version 1.6 · Effective 2026-12-03 · Owner: Development · For: contributors who change the website

> **Where the website lives:** the site code, its build tools and tests are in the [joint-operations-web](https://github.com/Hound-Protocol/joint-operations-web) repository. This repository (Joint-Operations) holds the mod, the documents and the project records in `data/`. Website commands below run in joint-operations-web, after `python3 tools/sync_mod.py PATH_TO_JOINT_OPERATIONS`.

How the website is built, where its content lives, and how to change it safely.

## How it works
- The site is static: HTML, CSS and plain JavaScript in `joint-operations-web/site/`, served by GitHub Pages. No server of ours, no cookies, no trackers ([privacy](../privacy.md)). The one exception is the sign-in relay, a small Cloudflare Worker in `joint-operations-web/tools/signin-relay/` that only completes GitHub sign-in ([signin.md](../signin.md)).
- Live data (releases, contracts, commits) comes from the public GitHub API in the visitor's browser and is cached for a few minutes. If GitHub cannot be reached, the site shows the bundled data.
- Every push to `main` in joint-operations-web deploys the site; document changes in this repository go live within about three hours (or run the Deploy site workflow there). Releases are published by the Release workflow when the version in `joint-operations-web/site/data/config.json` changes ([HP-SOP-003](HP-SOP-003-release.md)).

## Where things are
| What | Where |
|---|---|
| Page shell | `joint-operations-web/site/index.html` |
| Styles | `joint-operations-web/site/assets/css/main.css` |
| Scripts (edit these) | `joint-operations-web/site/src/js/*.js`, one file per section, joined in file-name order |
| Built script (never edit) | `joint-operations-web/site/assets/js/app.js`, made by `joint-operations-web/tools/build_js.py` |
| Content data | `joint-operations-web/site/data/*.json`: config, team, contracts, briefing, mods, servers, docs library, handbook index, records |
| Brand files | `joint-operations-web/site/assets/brand/`, made by `joint-operations-web/tools/brand/build_brand.py` |
| Documents | `Lexicon/`, `research/` and the README files; the site reads them as Markdown. The Library is `docs.json`, the Handbook is generated from `Lexicon/guides/` |
| Hound ID | `joint-operations-web/site/src/js/19e-hound.js` (cards, access rules, certificates) and `19i-hid.js` (Profile lookup and SSH proof); `config.json` → `signin` (owner, restricted areas, access rules). No sign-in, no server ([ADR 0021](../decisions/0021-github-is-the-login.md)) |

## Making a change
1. Edit the source files, then rebuild:
```
python3 tools/build_js.py
python3 tools/css_compat.py
python3 tools/guides_index.py
```
2. Preview locally:
```
python3 -m http.server 8000 -d site
```
Then open http://localhost:8000.
3. Run the checks that CI runs:
```
python3 tools/build_js.py --check
python3 tools/css_compat.py --check
python3 tools/guides_index.py --check
python3 tools/contracts_md.py --check
python3 tools/check_links.py
```
4. Open a pull request ([HP-SOP-002](HP-SOP-002-pull-request-review.md)). The browser smoke test runs the site in Chromium, Firefox and WebKit, on desktop and phone sizes, and `joint-operations-web/tests/screens.py` saves screenshots of key screens: open the run's **screens** artifact to see what changed.

## Common edits
- **Dev log entry:** add it at the top of [`Lexicon/devlog.md`](../devlog.md), under today's date: a `###` title, a tag line in italics, then the text.
- **New handbook document:** add `Lexicon/guides/HP-XXX-NNN-name.md` with the title and metadata lines ([HP-GDE-005](HP-GDE-005-documentation-style.md)), add its audience and one-line summary in `tools/guides_index.py`, then run the index tool.
- **New contract:** add it to `data/contracts.json`, then run `python3 tools/contracts_md.py`.
- **Team and chain of command:** `joint-operations-web/site/data/team.json` (`hierarchy`, `seats`, `departments`).
- **Brand change:** edit `joint-operations-web/tools/brand/*.py` and run `python3 tools/brand/build_brand.py`. Never edit the generated SVG files by hand.

## Rules for site code
- **Layout stability:** switching sections, zones, tabs or filters must not resize the interface. Every section uses the same frame width (`.view`, 80% of the 16:9 frame); controls keep their size when selected (change colour, not padding or font size); long text keeps its own reading width inside the frame. The smoke test fails if two sections have different widths.
- Plain JavaScript in the existing style (`var`, functions), so older browsers keep working. No build step beyond the tools above, no frameworks.
- Every new layout value that uses `min()`, `max()` or `clamp()` gets a fallback: `joint-operations-web/tools/css_compat.py` adds it for you.
- Respect **Options**: animations stop when Animations is off (`.no-motion`), and nothing flashes.
- Pages fade in when they are ready (`20b-ready.js`): render a `loading()` placeholder first, then the content; the reveal waits for the placeholder to go, fonts and images. Never show half-built content.
- Check `python3 tools/check_links.py` after moving or renaming any document; links to `#/docs/<id>` and `#/guides/<id>` must exist.
- Escape every piece of data you put into HTML with `esc()`.
- **Content Security Policy** (`index.html`): only the site's own script files run. No inline `<script>`, no `onclick=` or `onerror=` attributes (use listeners; broken pictures use `data-err`, handled in `10c-modal.js`). A new outside address the site calls (an API) must be added to `connect-src`, and a new picture host to `img-src`.
- **Accessibility:** one live line (`#srNav`) announces the new section; focus moves to its heading; windows (`hpModal`) keep focus inside and make the page behind inert.
- Keep text short, plain and in our terms: host and clients, never "friends" or character names.
