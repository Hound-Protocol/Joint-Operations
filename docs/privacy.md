# Privacy

Status: Current · Updated: 2026-12-03

This site does not use cookies, analytics, trackers or advertising. It has no sign-in and collects no personal data: nothing about you is stored on our side.

## What the site stores on your device
- Your display settings from the Options page are saved in your browser's local storage. They never leave your device. Use **Options → Reset** to clear them.
- **Messages** in the top bar are kept in your browser's local storage, at most 30. **Clear all** in the messages menu deletes them.
- Data read from GitHub is cached in your browser for a few minutes to avoid repeated requests. It is cleared when you close the tab.
- **Prove it's you (optional):** once you prove your Hound ID with a signature, the site keeps your account number, username, display name, picture address and the key's fingerprint in this tab's session storage, for at most 8 hours, to show your card in the top bar. **End** or closing the tab deletes it. Your signature and key are checked in your browser and never sent anywhere; the site asks GitHub only for your account's public signing keys.
- The site checks once in a while whether a new version is live, by reading its own build number. Nothing about you is sent.

## Hound IDs
A Hound ID is a GitHub account ([ADR 0021](decisions/0021-github-is-the-login.md)). Looking someone up shows their public GitHub profile (name, username, picture) together with the project's public records: staff cards, certificates and the contracts that name them. Claiming contracts and reading restricted documents happen on GitHub, under GitHub's own privacy statement.

## Certificates of service
Certificates are public, like records: your name, GitHub account, completed contracts, grades and clearance. They are only issued on request, and you can ask for yours to be revoked.

## Third parties
- **GitHub:** the site is hosted on GitHub Pages, and your browser requests releases, contract issues and commits directly from GitHub's public API. GitHub receives your IP address and browser details for these requests, as it does for any visit to GitHub. See GitHub's privacy statement for how they handle it.
- **Fonts** are served from this site. No requests go to Google or other font services.
- **Discord:** links to Discord open Discord's own site, which has its own privacy policy. When the server widget is switched on, the home page asks Discord's public widget API how many members are online. Discord receives your IP address and browser details for that request.
- **Profile pictures** on keycards are loaded from GitHub's avatar service.

## Contact
Questions about privacy can be raised as an issue on the project's GitHub repository.
