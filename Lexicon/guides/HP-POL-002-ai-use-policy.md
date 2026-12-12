# AI Use Policy: Code and Mod Content
Code: HP-POL-002 · Version 1.2 · Effective 2026-12-12 · Owner: Administration · Applies to: all contributions

## 1. Position
Hound Protocol welcomes AI-assisted work. Claude, an AI agent, works on the project as a contractor's tool. Hand-written and AI-assisted contributions are reviewed the same way and earn the same records and ranks. The one hard limit is art: **generative AI images, artwork, music and voices are not accepted** (section 5). **What counts is that the work is correct, original, licensed and checked.**

How to work well with AI tools in practice, from prompts to checking and submitting: [HP-GDE-018 Working with AI Assistants](HP-GDE-018-working-with-ai-assistants.md).

## 1a. AI-assisted, not vibecoded
We use AI tools a lot, and we say so. We are **AI-assisted**. We are not **vibecoded**. The difference is in who decides and what counts as proof.

| | Vibecoded | AI-assisted (what we do) |
|---|---|---|
| Who decides | The tool's output is accepted because it looks right. | A person sets the goal, reads the result and decides. The lead gives the go for each step that changes the game. |
| What counts as proof | "It seems to work." | Evidence with a label: CONFIRMED, OBSERVED, INFERRED or UNKNOWN. A guess is never written as a fact. |
| Before it runs | Run it and see. | Host tests first. Hooks check the exact game build and bytes before they touch anything. |
| When it goes wrong | Patch until it stops failing. | A way back is ready first: a backup, an off switch, a log line for each call. |
| What is not tested | Left unsaid. | Said plainly. Work that has not run live is marked as not run, in the plan, the notes and the announcements. |
| Who is responsible | "The AI wrote it." | The named person, as section 2 says. |

The rules that make this real:
1. **Plan, check, go, then build.** New features are described first. Nothing changes the game until the lead says go for that step ([CLAUDE.md](../../CLAUDE.md)).
2. **Every claim has a source and a label.** Research states what was read, where, and how sure we are. Later findings may correct earlier ones. We keep both and say so.
3. **Tests before trust.** Logic is tested on the host. A host test shows our code is right, not that the game agrees. Only a live run shows that, and until then the claim stays INFERRED or UNKNOWN.
4. **Small, reversible steps.** Each game-touching step has an off switch (default off), an exact-match check, a log, and a restore path.
5. **Hard rules do not bend for speed.** No game files, no clean-room breaks, no Konami services, no secrets through an agent. Unusual technical routes are allowed ([ADR 0034](../decisions/0034-engine-hooks-allowed.md)); the hard rules around them are not.
6. **Honest status.** The project says what works today and what is only planned. A feature that has never run live is not announced as working.

Strange or hacky code is fine if it is understood, tested, labeled and reversible. Code that nobody can explain is not, whoever or whatever wrote it.

## 2. You are responsible
- You are the author of what you submit, whatever tools you used. You must understand it well enough to explain and fix it.
- Run it, test it, and check it against the contract's acceptance criteria before you open a pull request.
- "The AI wrote it" is never an answer in review.

## 3. Disclosure
- Tick **AI-assisted** in the pull request template when AI tools wrote or substantially changed code, text or content in the pull request.
- Name the tool in one line (for example "Claude, for the parser and tests"). You do not need to share prompts.
- Disclosure never lowers your credit. It helps reviewers know where to look.

## 4. Code
| Allowed | Not allowed |
|---|---|
| Generating, refactoring and explaining code | Asking an AI to reproduce code from another mod, a leaked source or a decompiled game binary |
| Writing tests, tools and documentation | Submitting code you have not run |
| Translating our own notes into code | Code that touches Konami's servers, FOBs or anti-cheat |
| Summarizing public documentation in our own words | Pasting game files, extracted scripts or secrets into an AI tool |

- AI output must pass the same checks as any code: CI, review by Quality, and tests where the contract asks for them.
- Do not include large generated files (lockfiles aside) without a reason in the pull request.

## 5. Graphics, art and mod content
**The line:** AI may operate tools. AI may not generate art.

| Allowed | Not allowed |
|---|---|
| AI working **through tools and connectors**: laying out a design in Canva, drawing vector graphics in code (SVG), editing, resizing, cropping, arranging layouts, exporting files | **Generative AI images and artwork** of any kind: pictures, illustrations, textures, concept art, icons or logos made by an image model |
| AI helping with text, code, diagrams, charts and data visualizations | **Generative AI music, sound effects or voices**, including voice clones of real people or the game's cast |
| Using fonts, photos and assets made by people, with a license that allows it | Upscaling or "restyling" someone else's art with AI |

- Hound Protocol does not accept generative AI art. Art comes from people, and we respect the artists whose work these models are built on.
- Everything visual must be original or properly licensed. It must never imitate Konami's assets, logos or characters.
- When AI operated a tool (for example "Claude laid this out in Canva" or "Claude drew this SVG"), say so in the pull request, as with code.
- The project lead may refuse any content that would harm the project's standing, even if it breaks no rule.

## 6. Data and privacy
- Never paste into an AI tool: tokens, keys, passwords, private messages, players' personal data, or unreleased security reports.
- Game files and extracted assets stay on your machine. Describe them in your own words instead.

## 7. Documentation and research
- Research notes must cite real sources. Check every claim an AI gives you against the source, and mark confidence (confirmed, likely, unknown).
- AI summaries of other projects must not copy their text or code.

## 8. Breaches
Unreviewed or copied AI output is treated like any other copied or broken work under [HP-POL-001](HP-POL-001-contributor-policy.md) and [HP-POL-003](HP-POL-003-clean-room-and-ip.md).

## Attribution: who did it, and with what
- Work done with an AI agent is **credited to you, with the agent named**: for example "Forge77, with Claude". You are responsible for it, as with any tool.
- Keep the agent's commit trailers (for example `Co-Authored-By: Claude <noreply@anthropic.com>`) and name the agent in the pull request template. Removing trailers on purpose breaks this policy.
- Agents are detected automatically from those trailers (`tools/agents.py`). Merged pull requests get an `agent: <name>` label and a credit comment, and signed contributor records list the agent, which the website shows as "with Claude" ([ADR 0015](https://github.com/Hound-Protocol/hound-protocol-web/blob/main/Lexicon/decisions/0015-ai-agents-and-attribution.md)).
- Agents are never graded and hold no authority. Your grade counts your work, whatever tools you used.
