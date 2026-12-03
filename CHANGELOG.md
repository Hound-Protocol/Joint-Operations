# Changelog

All notable changes to the MGSV: Joint Operations mod. The mod starts at **0.1**, the first playable build ([HP-SOP-003](docs/guides/HP-SOP-003-release.md)).

The website has its own changelog in [joint-operations-web](https://github.com/Hound-Protocol/joint-operations-web/blob/main/CHANGELOG.md), covering Site 1.0.0 onward and the earlier 0.0.x site versions.

## Unreleased
- **Old sign-in deleted:** the Cloudflare relay, its storage and the GitHub App *Hound ID Sign-in* were deleted on 2026-12-03. Bans now rest on GitHub's organization block (HP-SOP-012, ADR 0019); the maintainer, GitHub basics and tester guides drop the relay.
- **Neutral research wording:** the prior-art study is now `research/prior-art/two-player-mod.md`, and the research notes describe that project without naming it in the text. The facts stay, credited to their public sources, which are still linked as the clean-room record (HP-POL-003).
- **GitHub is the login** ([ADR 0021](docs/decisions/0021-github-is-the-login.md)): the website's sign-in, guest passes and the Cloudflare relay are retired. A Hound ID is a GitHub account; contracts are claimed with `/claim` on their issue, and restricted documents are read on GitHub. Sign-in setup became [Hound ID and GitHub access](docs/signin.md), with the steps to delete the old relay and app; the handbooks, privacy page and risk register follow.
- **Website moved:** the site code, its build tools and tests now live in [joint-operations-web](https://github.com/Hound-Protocol/joint-operations-web). This repository holds the mod, the documents and the project records, which moved from `site/data/` to `data/`. The old address forwards to the new one.
