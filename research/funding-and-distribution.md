# Distribution and code signing

Author: TrueMan, with Claude (AI agent) · Date: 2026-10-21, trimmed 2026-12-14 · Status: desk research. Not legal or tax advice.

The project takes no donations ([ADR 0039](../Lexicon/decisions/0039-no-donations.md)), so the earlier notes on fiscal hosts and sponsorship were removed. The file keeps its name so links still work.

## Distribution
- Unsigned DLLs that hook a game are often flagged by antivirus software. **Code signing** reduces that.
- The **SignPath Foundation** offers free code signing certificates to open-source projects. Requirements include a fully automated build, and the signed binary must be built directly from the repository's source.
- Release builds should come from **GitHub Actions only**, never from someone's PC, so every published binary can be traced to reviewed code.
- Publish SHA-256 checksums with every release.
- Nexus Mods is the main MGSV mod site. A release there is worth considering after the first playable release, with the same files as GitHub.

## Sources
- [SignPath for open source](https://about.signpath.io/product/open-source)
