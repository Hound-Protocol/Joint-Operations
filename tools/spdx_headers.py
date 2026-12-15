#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only WITH LicenseRef-JO-Steamworks-MGSV-exception
# Copyright (C) 2026 Hound Protocol and contributors
"""Put the licence header on our own source files, or check that it is there.

  python3 tools/spdx_headers.py           add the header where it is missing
  python3 tools/spdx_headers.py --check   list files without it, exit 1 if any

Third-party code (native/loader/third_party, and the whole ddt/ folder, ADR 0041) is never touched: it keeps its own notices.
"""
import subprocess, sys, os

SPDX = "SPDX-License-Identifier: GPL-3.0-only WITH LicenseRef-JO-Steamworks-MGSV-exception"
COPY = "Copyright (C) 2026 Hound Protocol and contributors"
SLASH = (".cpp", ".h", ".hpp", ".c", ".rs", ".js", ".mjs")
HASH = (".py", ".sh", ".yml", ".yaml")
SKIP = ("third_party/", "LICENSES/", "node_modules/", "ddt/")


def files():
    out = subprocess.run(["git", "ls-files"], capture_output=True, text=True, check=True).stdout.split("\n")
    return [f for f in out if f.endswith(SLASH + HASH) and not any(s in f for s in SKIP)]


def has_header(text):
    return "SPDX-License-Identifier" in "\n".join(text.split("\n")[:6])


def add(path):
    raw = open(path, "rb").read().decode("utf-8")
    if has_header(raw):
        return False
    nl = "\r\n" if "\r\n" in raw else "\n"
    c = "//" if path.endswith(SLASH) else "#"
    head = [f"{c} {SPDX}", f"{c} {COPY}"]
    lines = raw.split(nl)
    at = 1 if lines and lines[0].startswith("#!") else 0
    lines[at:at] = head
    open(path, "wb").write(nl.join(lines).encode("utf-8"))
    return True


def main():
    os.chdir(subprocess.run(["git", "rev-parse", "--show-toplevel"], capture_output=True, text=True, check=True).stdout.strip())
    check = "--check" in sys.argv
    todo = []
    for f in files():
        if check:
            if not has_header(open(f, encoding="utf-8").read()):
                todo.append(f)
        elif add(f):
            todo.append(f)
    if check:
        for f in todo:
            print("missing licence header:", f)
        print("Licence headers present." if not todo else f"{len(todo)} file(s) without a licence header.")
        sys.exit(1 if todo else 0)
    print(f"Header added to {len(todo)} file(s).")


main()
