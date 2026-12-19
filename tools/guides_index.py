#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only WITH LicenseRef-JO-Steamworks-MGSV-exception
# Copyright (C) 2026 Hound Protocol and contributors
"""Build the handbook index (data/guides.json) from Lexicon/guides/*.md.

Each handbook document starts with a title line and one metadata line:
  # Title
  Code: HP-POL-001 · Version 1.0 · Effective 2026-10-22 · Owner: Administration · For: everyone

The tool also lists every handbook document in the docs library
(data/docs.json, group "Handbook"), so links between documents resolve.

Usage:
  python3 tools/guides_index.py          # write the index
  python3 tools/guides_index.py --check  # fail if the index is out of date
"""
import json, pathlib, re, sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
SRC = ROOT / "Lexicon/guides"
OUT = ROOT / "data/guides.json"
DOCS = ROOT / "data/docs.json"
TYPES = {"POL": "Policy", "SOP": "Procedure", "GDE": "Guide"}
AUDIENCE = {  # who the website lists each document for
    "HP-GDE-001": "Players", "HP-GDE-002": "Players", "HP-GDE-007": "Players", "HP-GDE-008": "Everyone", "HP-GDE-009": "Contributors", "HP-GDE-010": "Contributors", "HP-GDE-011": "Everyone", "HP-GDE-012": "Contributors", "HP-GDE-013": "Contributors", "HP-POL-008": "Everyone", "HP-POL-009": "Everyone", "HP-SOP-011": "Administration", "HP-SOP-012": "Administration", "HP-SOP-010": "Administration",
    "HP-GDE-003": "Contributors", "HP-GDE-005": "Contributors", "HP-POL-001": "Contributors", "HP-POL-002": "Contributors",
    "HP-POL-003": "Contributors", "HP-SOP-001": "Contributors", "HP-SOP-002": "Contributors",
    "HP-GDE-004": "Quality", "HP-GDE-020": "Quality", "HP-POL-006": "Quality", "HP-SOP-003": "Quality", "HP-SOP-005": "Quality",
    "HP-GDE-014": "Everyone", "HP-GDE-015": "Everyone", "HP-GDE-016": "Players", "HP-GDE-017": "Contributors", "HP-GDE-019": "Contributors", "HP-GDE-018": "Contributors",
    "HP-GDE-006": "Administration", "HP-POL-007": "Everyone", "HP-POL-004": "Administration", "HP-POL-005": "Administration", "HP-SOP-004": "Administration",
    "HP-SOP-006": "Administration", "HP-SOP-007": "Administration", "HP-SOP-008": "Administration", "HP-SOP-009": "Administration",
}
SUMMARY = {  # one line for the Guides page
    "HP-GDE-001": "What you need, how to install, host and join, and how to stay safe.",
    "HP-GDE-002": "The one launch option Linux needs, Proton versions, Bazzite notes and known issues.",
    "HP-GDE-003": "From zero to your first merged contract: setup, checks, branches and pull requests.",
    "HP-GDE-004": "Test rigs, kinds of tests, bug reports and reviewing contracts.",
    "HP-GDE-005": "How we write: plain English, sources, structure and handbook codes.",
    "HP-GDE-006": "Settings, regular duties, decisions and incidents for Administration.",
    "HP-POL-001": "The rules every contributor accepts: sign-off, ownership, what never to do, leaving.",
    "HP-POL-002": "AI-assisted code and tools are welcome. Generative AI art, music and voices are not.",
    "HP-POL-003": "No game files, no copied mod code, research in our own words.",
    "HP-POL-004": "Two-factor authentication, secrets, least access and safe releases.",
    "HP-POL-005": "Community standards, the enforcement ladder, logging and appeals.",
    "HP-POL-006": "Definition of done, release gates and bug severity.",
    "HP-POL-007": "Who decides what: social, technical and organizational authority, open communication and appeals.",
    "HP-GDE-007": "Host/guest session flow, current co-op areas, synchronization boundaries and connection troubleshooting.",
    "HP-GDE-008": "Joining the Discord step by step, the channels, how roles and grades are given, and the rules in short.",
    "HP-GDE-009": "Grades E to S++ per field, signed contributor records, and checking a Hound ID.",
    "HP-GDE-010": "Two-factor, passkeys, signed commits and Discord security, step by step.",
    "HP-GDE-011": "Using the two brands, their colors and files, third-party graphics and posting rules.",
    "HP-GDE-012": "How the website is built, where content lives, and how to change it safely.",
    "HP-GDE-013": "How to write clean-room research notes: header, structure, evidence and sources.",
    "HP-POL-008": "Our licenses, credit for people and AI agents, third-party material and forks.",
    "HP-GDE-014": "GitHub accounts, issues and pull requests, with clear steps for claiming only live published contracts.",
    "HP-GDE-015": "Using the current website, Documentation Library and Handbook, planned contracts and the non-production Session Browser.",
    "HP-GDE-016": "Where to report a problem, what to include, and what happens next.",
    "HP-GDE-017": "Not sure you can help? Five questions to find where you fit, what is open now, and your first step.",
    "HP-GDE-019": "The contribution guidelines: getting ready, taking a contract, the rules, and what you get.",
    "HP-GDE-020": "Current Silver beta test flow, two-PC acceptance, reporting and performance/network checks.",
    "HP-GDE-018": "Using Claude, ChatGPT or Gemini well: a working loop, checking the output, and submitting AI-assisted work.",
    "HP-SOP-010": "Publishing approved contract plans as GitHub issues, activation checks and rollback.",
    "HP-POL-009": "Infractions for careless work and duty breaches, three suspend, clearing by good work, appeals. No time limits.",
    "HP-SOP-011": "Handling broken main, issuing infractions fairly, recording clean work and deciding appeals.",
    "HP-SOP-012": "Banning an account (LV0) across GitHub, Discord and Steam, new-account checks, and lifting a ban.",
    "HP-SOP-001": "A contract from draft to signed record: publish, claim, deliver, review, record.",
    "HP-SOP-002": "Opening, checking, reviewing and merging pull requests.",
    "HP-SOP-003": "Version numbers, changelog, tags and GitHub releases.",
    "HP-SOP-004": "Signing contributor records and updating grade roles.",
    "HP-SOP-005": "Reproducing, grading and routing bug reports.",
    "HP-SOP-006": "Revoke first: what to do when a secret leaks or something goes wrong.",
    "HP-SOP-007": "Giving and removing access, the same day, every time.",
    "HP-SOP-008": "Running the Discord server from its blueprint, safely.",
    "HP-SOP-009": "Weekly encrypted backups on the owner's computer and Google Drive, and how to restore.",
}
META = re.compile(r"^Code: (HP-(POL|SOP|GDE)-\d{3}) · Version ([\d.]+) · Effective (\d{4}-\d{2}-\d{2}) · Owner: ([^·]+?) · (?:For|Applies to|Used by): (.+)$")


def build():
    guides, errors = [], []
    for path in sorted(SRC.glob("HP-*.md")):
        lines = path.read_text(encoding="utf-8").splitlines()
        title = lines[0][2:].strip() if lines and lines[0].startswith("# ") else ""
        m = META.match(lines[1].strip()) if len(lines) > 1 else None
        if not title or not m:
            errors.append(f"{path.name}: needs '# Title' then the metadata line (see HP-GDE-005)")
            continue
        code = m.group(1)
        if not path.name.startswith(code + "-"):
            errors.append(f"{path.name}: file name must start with its code {code}")
        summary = SUMMARY.get(code, "")
        guides.append({"id": code.lower(), "code": code, "title": title, "type": TYPES[m.group(2)],
                       "audience": AUDIENCE.get(code, "Contributors"), "version": m.group(3), "effective": m.group(4),
                       "owner": m.group(5).strip(), "for": m.group(6).strip(), "summary": summary,
                       "path": path.relative_to(ROOT).as_posix()})
    return guides, errors


def docs_with(guides):
    d = json.loads(DOCS.read_text(encoding="utf-8"))
    rest = [x for x in d["docs"] if x.get("group") != "Handbook"]
    hb = [{"id": g["id"], "title": f"{g['code']} {g['title']}", "group": "Handbook", "path": g["path"]} for g in guides]
    d["docs"] = rest + hb
    return json.dumps(d, indent=2, ensure_ascii=False) + "\n"


def main():
    guides, errors = build()
    for e in errors:
        print("ERROR", e)
    if errors:
        sys.exit(1)
    index = json.dumps({"note": "Generated by tools/guides_index.py from Lexicon/guides/. Do not edit by hand.", "guides": guides},
                       indent=2, ensure_ascii=False) + "\n"
    docs = docs_with(guides)
    if "--check" in sys.argv:
        if not OUT.exists() or OUT.read_text(encoding="utf-8") != index or DOCS.read_text(encoding="utf-8") != docs:
            sys.exit("The handbook index is out of date. Run: python3 tools/guides_index.py")
        print(f"Handbook index up to date ({len(guides)} documents).")
        return
    OUT.write_text(index, encoding="utf-8")
    DOCS.write_text(docs, encoding="utf-8")
    print(f"Wrote {OUT.relative_to(ROOT)} and the docs library ({len(guides)} documents).")


if __name__ == "__main__":
    main()
