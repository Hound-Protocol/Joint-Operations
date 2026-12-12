# Third-Party Notices

Third-party components actually used or bundled by MGSV: Joint Operations and the website, with their licenses ([HP-POL-008](Lexicon/guides/HP-POL-008-licensing-and-attribution.md)). This is a dependency notice, not a list of prior-art projects. Projects read for research but not incorporated (including Dynamite and Diamond Dogs Together) are credited in `research/prior-art/`. Contract C30 completes the dependency list.

| Component | Used for | License | Source |
|---|---|---|---|
| Barlow Semi Condensed | Website and brand typeface | SIL Open Font License 1.1 (`joint-operations-web/site/assets/fonts/OFL-*.txt`) | https://github.com/jpt/barlow |
| Share Tech Mono | Website labels and brand typeface | SIL Open Font License 1.1 (`joint-operations-web/site/assets/fonts/OFL-*.txt`) | https://fonts.google.com/specimen/Share+Tech+Mono |
| Barlow Semi Condensed (TTF), JetBrains Mono | JO_Workbench interface type, bundled in the app; the loader's key boxes and chat (JetBrains Mono, `native/loader/assets`) | SIL Open Font License 1.1 (`workbench/assets/fonts/`, `LICENSES/OFL-1.1.txt`) | https://github.com/jpt/barlow, https://github.com/JetBrains/JetBrainsMono |
| Saira Semi Condensed (Medium) | Loader HUD type (`native/loader/assets`, built into `dinput8.dll`) | SIL Open Font License 1.1, reserved font name "Saira" (`LICENSES/OFL-SairaSemiCondensed.txt`) | https://github.com/Omnibus-Type/Saira |
| stb_truetype (Sean Barrett) | Loader: draws the link window's text | MIT or public domain, at the user's choice (licence text at the end of `native/loader/third_party/stb/stb_truetype.h`; one local change, see its README) | https://github.com/nothings/stb |
| UI sounds by *juniorsoundays* (UI Sound 06, 28, 32, 40, 47, 85, 123, 132, 133, 138), *soundshelfstudio* (UI AI system notification, UI error pop), *rescopicsound* (UI window open small, UI alert pop-up small) and *freesound_community* (sonar ping, startup) | Loader HUD and F10; Workbench sounds (Windows). Trimmed and levelled, built into the programs (`native/loader/assets`) | Pixabay Content License: free use and changes in our programs; not offered as separate sound files | https://pixabay.com/users/juniorsoundays-19205462/, https://pixabay.com/sound-effects/ |
| GameNetworkingSockets headers (declarations only) | Loader and connection test (`native/linktest`): Steam networking interface layouts for the Probe 5 link test | BSD 3-Clause (`native/loader/third_party/gns/LICENSE`) | https://github.com/ValveSoftware/GameNetworkingSockets |

Build and test tools that are not shipped (Python, fontTools, Playwright, the GitHub CLI) are not listed.
