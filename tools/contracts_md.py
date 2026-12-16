#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only WITH LicenseRef-JO-Steamworks-MGSV-exception
# Copyright (C) 2026 Hound Protocol and contributors
"""Generate Lexicon/contracts.md from data/contracts.json.

Usage:
  python3 tools/contracts_md.py          # write Lexicon/contracts.md
  python3 tools/contracts_md.py --check  # fail if Lexicon/contracts.md is out of date
"""
import json, pathlib, sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
SRC = ROOT / "data/contracts.json"
OUT = ROOT / "Lexicon/contracts.md"
DIFF = {"easy": ("🟢 Easy", ""), "medium": ("🟡 Medium", ""), "hard": ("🔴 Hard", "")}


def ref_link(ref, docs):
    if ref.startswith("phase1:"):
        return f"[{ref.split(':', 1)[1]}](phase1-research-plan.md)"
    path = docs.get(ref)
    if not path:
        return ref
    if path.startswith("https://"):
        return f"[{ref}]({path})"
    rel = ("../" + path) if not path.startswith("Lexicon/") else path[len("Lexicon/"):]
    return f"[{ref}]({rel})"


# Organization documents that moved to the Hound Protocol website repository
HP = "https://github.com/Hound-Protocol/hound-protocol-web/blob/main/Lexicon/"
HP_DOCS = {"brand": HP + "brand.md", "team": HP + "team.md", "departments": HP + "departments.md", "governance": HP + "governance.md"}


def render():
    data = json.loads(SRC.read_text(encoding="utf-8"))
    docs = {d["id"]: d["path"] for d in json.loads((ROOT / "data/docs.json").read_text(encoding="utf-8"))["docs"]}
    docs.update(HP_DOCS)
    out = ["# Contract specs", "",
           "Generated from `data/contracts.json` by `tools/contracts_md.py`. Edit the JSON, then run the tool.", "",
           "Every contract has a goal, a deliverable and acceptance criteria. The Quality Department checks each criterion before merging. "
           "Difficulty (Easy, Medium, Hard) tells you how demanding a contract is. It is information only: anyone can take any contract. Core contracts are designated for critical-path work and reserved for the Development Department. "
           "Each completed contract earns points toward the contractor's grade in its field (E to S++). "
           "See [Contributing](../CONTRIBUTING.md) and [departments](https://github.com/Hound-Protocol/hound-protocol-web/blob/main/Lexicon/departments.md).", "",
           "Joint Operations has a playable Silver 1 (BETA) release. This file remains the planned contract catalogue; a listed item is not automatically live or claimable. "
           "A contract is claimable only after the project lead publishes it as an open GitHub issue and activates the live issue board ([HP-SOP-010](guides/HP-SOP-010-publishing-contracts.md)). Foundation entries (IDs starting with F) record earlier project setup work and should not be treated as open tasks unless a current matching issue is published and open. "
           "The active delivery priorities are in [Current status & Priority 1](current-status.md).", "",
           "| ID | Contract | Module | Difficulty | Depends on | Status | People |", "|---|---|---|---|---|---|---|"]
    cs = data["contracts"]
    for c in cs:
        who = ", ".join(c.get("by") or []) if c.get("status") == "done" else ", ".join(c.get("working") or [])
        if who and c.get("agents"):
            who += " (with " + ", ".join(c["agents"]) + ")"
        out.append(f"| {c['id']} | {c['title']} | {c['module']} | {DIFF[c['difficulty']][0]}{' · Core' if c.get('core') else ''} | {', '.join(c.get('depends') or []) or '—'} | {c.get('status', 'planned')} | {who or '—'} |")
    for c in cs:
        out += ["", f"## {c['id']}", f"**{c['title']}**  ", f"Module: {c['module']} · Difficulty: {DIFF[c['difficulty']][0]}{' (Core: Development Department)' if c.get('core') else ''} · Skills: {c.get('skills', '')}"
                + (f" · Depends on: {', '.join(c['depends'])}" if c.get("depends") else ""), ""]
        if c.get("goal"):
            out += [f"**Goal.** {c['goal']}", ""]
        if c.get("deliverable"):
            out += [f"**Deliverable.** `{c['deliverable']}`" if "/" in c["deliverable"] and " " not in c["deliverable"] else f"**Deliverable.** {c['deliverable']}", ""]
        if c.get("acceptance"):
            out += ["**Acceptance criteria**"] + [f"- {a}" for a in c["acceptance"]]
        if c.get("refs"):
            out += ["", "Background: " + ", ".join(ref_link(r, docs) for r in c["refs"])]
    return "\n".join(out) + "\n"


if __name__ == "__main__":
    text = render()
    if "--check" in sys.argv:
        if not OUT.exists():
            sys.exit("Lexicon/contracts.md is missing. Run: python3 tools/contracts_md.py")
        actual = OUT.read_text(encoding="utf-8")
        if actual != text:
            expected_lines, actual_lines = text.splitlines(), actual.splitlines()
            for i in range(max(len(expected_lines), len(actual_lines))):
                expected = expected_lines[i] if i < len(expected_lines) else "<end of file>"
                found = actual_lines[i] if i < len(actual_lines) else "<end of file>"
                if expected != found:
                    sys.exit(
                        f"Lexicon/contracts.md is out of date at line {i + 1}.\\n"
                        f"Expected: {expected!r}\\nActual:   {found!r}\\n"
                        "Run: python3 tools/contracts_md.py"
                    )
            sys.exit("Lexicon/contracts.md is out of date. Run: python3 tools/contracts_md.py")
        print("Lexicon/contracts.md is up to date.")
    else:
        OUT.write_text(text, encoding="utf-8")
        print(f"Wrote {OUT.relative_to(ROOT)}")
