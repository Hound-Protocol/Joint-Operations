#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only WITH LicenseRef-JO-Steamworks-MGSV-exception
# Copyright (C) 2026 Hound Protocol and contributors
"""Builds the update manifest (ADR 0037) for a published loader release. Does NOT sign it: signing happens on the lead's PC.

  python3 tools/make_manifest.py --tag loader-v0.20.0 [--sums SHA256SUMS.txt] [--out manifest.json] [--channel stable]

Without --sums it downloads SHA256SUMS.txt from the release with the gh CLI. The manifest lists dinput8.dll and xinput1_3.dll
with their SHA-256 and their release download URLs. min_launcher is the launcher version in workbench/Cargo.toml.
"""
import argparse, json, re, subprocess, sys
from pathlib import Path

BASE = "https://github.com/Hound-Protocol/Joint-Operations/releases/download/"
FILES = ("dinput8.dll", "xinput1_3.dll")
ROOT = Path(__file__).resolve().parent.parent


def parse_sums(text):
    out = {}
    for line in text.splitlines():
        m = re.match(r"^([0-9a-fA-F]{64})\s+\*?(?:.*/)?([A-Za-z0-9._-]+)\s*$", line)
        if m:
            out[m.group(2)] = m.group(1).lower()
    return out


def build(tag, sums_text, channel="stable", min_launcher="0.1.0"):
    m = re.fullmatch(r"loader-v(\d+\.\d+\.\d+)", tag)
    if not m:
        raise SystemExit("tag must look like loader-v0.20.0")
    sums = parse_sums(sums_text)
    files = []
    for name in FILES:
        if name not in sums:
            raise SystemExit(f"SHA256SUMS.txt does not list {name}")
        files.append({"name": name, "sha256": sums[name], "url": f"{BASE}{tag}/{name}"})
    return {"v": 1, "channel": channel, "loader": m.group(1), "min_launcher": min_launcher, "files": files}


def launcher_version():
    t = (ROOT / "workbench" / "Cargo.toml").read_text()
    m = re.search(r'^version\s*=\s*"([^"]+)"', t, re.M)
    return m.group(1) if m else "0.1.0"


def self_test():
    h1, h2 = "a" * 64, "b" * 64
    d = build("loader-v1.2.3", f"{h1}  dinput8.dll\n{h2} *dist/xinput1_3.dll\n", "stable", "0.29.0")
    assert d["loader"] == "1.2.3" and d["files"][1]["sha256"] == h2 and d["files"][0]["url"].startswith(BASE + "loader-v1.2.3/")
    for bad in ("loader-1.2", "probe-7", "loader-v1.2"):
        try:
            build(bad, "")
        except SystemExit:
            continue
        raise AssertionError(bad)
    try:
        build("loader-v1.2.3", f"{h1}  dinput8.dll\n")
    except SystemExit:
        print("make_manifest self-test: ok")
        return
    raise AssertionError("missing file accepted")


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--tag")
    ap.add_argument("--sums")
    ap.add_argument("--out", default="manifest.json")
    ap.add_argument("--channel", default="stable")
    ap.add_argument("--self-test", action="store_true")
    a = ap.parse_args()
    if a.self_test:
        return self_test()
    if not a.tag:
        ap.error("--tag is required")
    if a.sums:
        text = Path(a.sums).read_text()
    else:
        text = subprocess.run(["gh", "release", "download", a.tag, "-p", "SHA256SUMS.txt", "-O", "-", "--repo", "Hound-Protocol/Joint-Operations"], check=True, capture_output=True, text=True).stdout
    d = build(a.tag, text, a.channel, launcher_version())
    # fixed key order and layout: the signature covers these exact bytes
    Path(a.out).write_text(json.dumps(d, indent=2) + "\n")
    print(f"Wrote {a.out} for loader {d['loader']} (min launcher {d['min_launcher']})")


if __name__ == "__main__":
    main()
