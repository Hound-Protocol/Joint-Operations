# Privacy

Status: Current · Updated: 2026-12-04

This site does not use analytics, trackers or advertising. Signing in is optional, and nothing about you is stored on our side.

## What the site stores on your device
- Your display settings from the Options page are saved in your browser's local storage. They never leave your device. Use **Options → Reset** to clear them.
- **Messages** in the top bar are kept in your browser's local storage, at most 30. **Clear all** in the messages menu deletes them.
- Data read from GitHub is cached in your browser for a few minutes to avoid repeated requests. It is cleared when you close the tab.
- **Prove it's you (optional):** once you prove your Hound ID with a signature, the site keeps your account number, username, display name, picture address and the key's fingerprint in this tab's session storage, for at most 8 hours, to show your card in the top bar. **End** or closing the tab deletes it. Your signature and key are checked in your browser and never sent anywhere; the site asks GitHub only for your account's public signing keys.
- **Sign in (optional, [ADR 0022](decisions/0022-sign-in-returns.md)):** after you sign in with GitHub, Steam or Discord, this tab's session storage keeps a signed pass for at most 12 hours. It holds the service, your account number, your username and display name (GitHub and Discord), and your picture address (GitHub). **Sign out** or closing the tab deletes it.
- The site checks once in a while whether a new version is live, by reading its own build number. Nothing about you is sent.

## Sign-in service
Signing in goes through our small sign-in service `hp-auth` on Cloudflare Workers. It sets one short-lived cookie on its own address, for at most 10 minutes during a sign-in, to stop someone else finishing your sign-in. It stores nothing and keeps no logs of accounts or addresses.
- **GitHub:** we ask for no permissions. We read your public account (number, username, name, picture) once and then withdraw the access GitHub gave us.
- **Discord:** we ask only to identify you (number, username, display name). We read it once and then withdraw the access.
- **Steam:** Steam tells us your Steam ID and nothing else. The site shows it shortened (`7656...1234`).

We never see your password, email address, friends, servers or games. Cloudflare, GitHub, Discord and Valve handle the sign-in pages under their own privacy statements.

## Hound IDs
A Hound ID is a GitHub account ([ADR 0021](decisions/0021-github-is-the-login.md)). Looking someone up shows their public GitHub profile (name, username, picture) together with the project's public records: staff cards, certificates and the contracts that name them. Claiming contracts and reading restricted documents happen on GitHub, under GitHub's own privacy statement.

## Certificates of service
Certificates are public, like records: your name, GitHub account, completed contracts, grades and clearance. They are only issued on request, and you can ask for yours to be revoked.

## Third parties
- **GitHub:** the site is hosted on GitHub Pages, and your browser requests releases, contract issues and commits directly from GitHub's public API. GitHub receives your IP address and browser details for these requests, as it does for any visit to GitHub. See GitHub's privacy statement for how they handle it.
- **Fonts** are served from this site. No requests go to Google or other font services.
- **Discord:** links to Discord open Discord's own site, which has its own privacy policy. When the server widget is switched on, the home page asks Discord's public widget API how many members are online. Discord receives your IP address and browser details for that request.
- **Profile pictures** on keycards are loaded from GitHub's avatar service.
- **Cloudflare** runs our sign-in service. It sees your IP address and browser details during a sign-in, as it does for any site it serves.

## Contact
Questions about privacy can be raised as an issue on the project's GitHub repository.
