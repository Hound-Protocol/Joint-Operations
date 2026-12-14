#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only WITH LicenseRef-JO-Steamworks-MGSV-exception
# Copyright (C) 2026 Hound Protocol and contributors
"""One command for the routine release steps, so a change goes from the working tree to main (and a tier build to a
GitHub pre-release) without twenty separate steps.

  python3 tools/release.py bump --tier "Bronze 1" --workbench 0.25.1 [--loader 0.18.0]
      (--probe is the old name of --tier and still works.) The tier name decides the tag: "Bronze 1" is published as
      bronze-1, a hotfix "Bronze 1a" as bronze-1a (ADR 0028).
      Sets PROBE and the Workbench version; with --loader also JO_VERSION, LT_VERSION and LOADER_VERSION, and adds
      the current loader's hash (built first) to KNOWN_JO_LOADERS.
  python3 tools/release.py pr --branch <name> --title "<title>" [--body "<text>"] [--changelog "<line>"] [--no-merge]
      Commits everything on a new branch (author TrueMan), pushes, opens the pull request, waits for the health check
      and squash-merges it, then returns to an up-to-date main.
  python3 tools/release.py publish [--loader-only]
      Starts the Workbench workflow on main (build, attest, publish) and waits for the pre-release. With
      --loader-only it publishes loader-v<version> (the loader's two files) for UPDATE LOADER instead of a tier build.

Agent trailers: the commit message gets the lines in the JO_TRAILERS environment variable, and the pull request body
the lines in JO_PR_FOOTER (HP-POL-002: an agent's trailers are never removed). Needs git and gh, logged in.
No force pushes, nothing pushed to main directly.
"""
import argparse, hashlib, json, os, re, subprocess, sys, time

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
REPO = "Hound-Protocol/Joint-Operations"
AUTHOR = ["-c", "user.name=TrueMan", "-c", "user.email=trueman.truetown@gmail.com"]


def run(*cmd, check=True, quiet=False):
    r = subprocess.run(cmd, cwd=ROOT, capture_output=True, text=True)
    if check and r.returncode:
        sys.exit(f"FAILED: {' '.join(cmd)}\n{r.stdout}{r.stderr}")
    if not quiet and r.stdout.strip():
        pass
    return r.stdout.strip()


def gh(*args, data=None):
    cmd = ["gh", "api", *args]
    out = run(*cmd)
    return json.loads(out) if out.startswith(("{", "[")) else out


def edit(path, pattern, repl, count=1):
    p = os.path.join(ROOT, path); s = open(p).read()
    n = len(re.findall(pattern, s))
    if n < 1:
        sys.exit(f"FAILED: {path}: pattern not found: {pattern}")
    open(p, "w").write(re.sub(pattern, repl, s, count=count))


def bump(a):
    if a.loader:
        # the old loader's hash must come from the committed source, not from edits already in the working tree
        if run("git", "status", "--porcelain", "native/loader"):
            sys.exit("FAILED: native/loader has uncommitted changes: run bump --loader before editing the loader")
        run("native/loader/build.sh")
        old = hashlib.sha256(open(os.path.join(ROOT, "native/loader/out/dinput8.dll"), "rb").read()).hexdigest()
        oldv = re.search(r'#define JO_VERSION "([\d.]+)"', open(os.path.join(ROOT, "native/loader/loader.cpp")).read()).group(1)
        core = open(os.path.join(ROOT, "workbench/src/core.rs")).read()
        if old not in core:
            probe = re.search(r'pub const PROBE: &str = "([^"]+)"', core).group(1)
            edit("workbench/src/core.rs", r"(const KNOWN_JO_LOADERS: &\[&str\] = &\[\n(?:.*\n)*?)(\];)",
                 lambda m: m.group(1) + f'    "{old}", // {oldv}, {probe}\n' + m.group(2))
        edit("native/loader/loader.cpp", r'#define JO_VERSION "[\d.]+"', f'#define JO_VERSION "{a.loader}"')
        edit("native/linktest/linktest.cpp", r'#define LT_VERSION "[\d.]+"', f'#define LT_VERSION "{a.loader}"')
        edit("workbench/src/core.rs", r'pub const LOADER_VERSION: &str = "[\d.]+";', f'pub const LOADER_VERSION: &str = "{a.loader}";')
        print(f"loader {oldv} -> {a.loader} (old hash {old[:12]}… kept as known)")
    if a.tier:
        edit("workbench/src/core.rs", r'pub const PROBE: &str = "[^"]+";', f'pub const PROBE: &str = "{a.tier}";')
    edit("workbench/Cargo.toml", r'(?m)^version = "[\d.]+"', f'version = "{a.workbench}"')
    run("cargo", "update", "-p", "jo-workbench", "--manifest-path", "workbench/Cargo.toml", "--offline", check=False)
    print(f"tier {a.tier or '(unchanged)'}, Workbench {a.workbench}")


def wait_checks(sha, need="checks", limit=900):
    t = time.time()
    while time.time() - t < limit:
        runs = gh(f"repos/{REPO}/commits/{sha}/check-runs").get("check_runs", [])
        mine = [r for r in runs if r["name"] == need]
        if mine and mine[0]["status"] == "completed":
            return mine[0]["conclusion"]
        time.sleep(15)
    return "timed out"


def pr(a):
    if run("git", "rev-parse", "--abbrev-ref", "HEAD") != "main":
        sys.exit("FAILED: start from main")
    if a.changelog:
        edit("CHANGELOG.md", r"## Unreleased\n", "## Unreleased\n" + a.changelog.rstrip() + "\n")
    run("git", "checkout", "-q", "-b", a.branch)
    run("git", "add", "-A")
    msg = a.title + ("\n\n" + os.environ["JO_TRAILERS"].strip() if os.environ.get("JO_TRAILERS") else "")
    run("git", *AUTHOR, "commit", "-q", "-m", msg)
    run("git", "push", "-q", "-u", "origin", a.branch)
    body = (a.body or a.title) + ("\n\n" + os.environ["JO_PR_FOOTER"].strip() if os.environ.get("JO_PR_FOOTER") else "")
    n = gh(f"repos/{REPO}/pulls", "-f", f"title={a.title}", "-f", f"head={a.branch}", "-f", "base=main", "-f", f"body={body}")["number"]
    print(f"PR #{n} opened")
    if a.no_merge:
        return
    c = wait_checks(run("git", "rev-parse", "HEAD"))
    if c != "success":
        sys.exit(f"FAILED: health check {c}; PR #{n} left open")
    print(gh("-X", "PUT", f"repos/{REPO}/pulls/{n}/merge", "-f", "merge_method=squash")["message"])
    run("git", "checkout", "-q", "main"); run("git", "pull", "-q"); run("git", "branch", "-D", "-q", a.branch)
    print("main:", run("git", "log", "--oneline", "-1"))


def publish(a):
    before = gh(f"repos/{REPO}/actions/workflows/workbench.yml/runs?per_page=1")["workflow_runs"]
    extra = ["-F", "inputs[loader_only]=true"] if a.loader_only else []
    gh("-X", "POST", f"repos/{REPO}/actions/workflows/workbench.yml/dispatches", "-f", "ref=main", *extra)
    rid = None
    for _ in range(30):
        time.sleep(5)
        r = gh(f"repos/{REPO}/actions/workflows/workbench.yml/runs?per_page=1")["workflow_runs"]
        if r and (not before or r[0]["id"] != before[0]["id"]):
            rid = r[0]["id"]; break
    if not rid:
        sys.exit("FAILED: the workflow run did not start")
    print(f"run {rid} started")
    for _ in range(90):
        r = gh(f"repos/{REPO}/actions/runs/{rid}")
        if r["status"] == "completed":
            break
        time.sleep(10)
    print(f"run {r['status']} {r.get('conclusion')}")
    if r.get("conclusion") != "success":
        sys.exit(1)
    rel = gh(f"repos/{REPO}/releases?per_page=1")[0]
    print(f"published {rel['tag_name']}: {', '.join(x['name'] for x in rel['assets'])}")


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sp = ap.add_subparsers(dest="cmd", required=True)
    b = sp.add_parser("bump"); b.add_argument("--tier", "--probe", dest="tier"); b.add_argument("--workbench", required=True); b.add_argument("--loader")
    p = sp.add_parser("pr"); p.add_argument("--branch", required=True); p.add_argument("--title", required=True)
    p.add_argument("--body"); p.add_argument("--changelog"); p.add_argument("--no-merge", action="store_true")
    pu = sp.add_parser("publish"); pu.add_argument("--loader-only", action="store_true", help="publish loader-v<version> for UPDATE LOADER")
    a = ap.parse_args()
    {"bump": bump, "pr": pr, "publish": publish}[a.cmd](a)


if __name__ == "__main__":
    main()
