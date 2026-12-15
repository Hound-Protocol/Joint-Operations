#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Makes the Linux player package from the Windows one: the same loader and licences, jo-launcher in place of
DiamondDogsTogether.exe, and a package.json that lists it (the launcher checks every file against that list).

  python3 tools/make_linux_package.py --windows-zip JointOperations-silver-1f-windows.zip \
      --launcher build/jo-launcher --out JointOperations-silver-1f-linux.zip

The Windows zip is read, never changed. The result holds exactly: jo-launcher (mode 0755), dinput8.dll, mgs-coop/* and
mgs-coop/README-LINUX.txt. No game file is read or added."""
import argparse
import hashlib
import json
import sys
import zipfile

WINDOWS_LAUNCHER = "DiamondDogsTogether.exe"
LINUX_LAUNCHER = "jo-launcher"
README = "mgs-coop/README-LINUX.txt"
README_TEXT = """Joint Operations on Linux (native launcher)

1. Extract this zip anywhere, for example your Downloads folder.
2. Open a terminal in that folder and run:  ./jo-launcher
   (If it says "permission denied", run  chmod +x jo-launcher  once.)
3. The launcher finds Steam and the game folder by itself. If it cannot, use "Choose folder" and pick the folder that
   holds mgsvtpp.exe (usually ~/.local/share/Steam/steamapps/common/MGS_TPP).
4. Press Install, then Play. Metal Gear Solid V runs through Steam and Proton as always.

The launcher needs SDL2 (package libsdl2 or SDL2; most desktops have it) and curl.
Updates: the launcher's Update button downloads the Linux package of the newest release.
To remove everything: delete jo-launcher and the mgs-coop folder in the game folder.
"""


def sha256(data):
    return hashlib.sha256(data).hexdigest().upper()


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--windows-zip", required=True)
    ap.add_argument("--launcher", required=True, help="the built jo-launcher")
    ap.add_argument("--out", required=True)
    a = ap.parse_args()

    with open(a.launcher, "rb") as f:
        launcher = f.read()
    entries = {}
    with zipfile.ZipFile(a.windows_zip) as z:
        for info in z.infolist():
            if info.is_dir():
                continue
            entries[info.filename] = z.read(info)
    for needed in (WINDOWS_LAUNCHER, "dinput8.dll", "mgs-coop/package.json"):
        if needed not in entries:
            sys.exit("The Windows zip has no " + needed)
    manifest = json.loads(entries["mgs-coop/package.json"].decode("utf-8"))
    del entries[WINDOWS_LAUNCHER]
    entries[LINUX_LAUNCHER] = launcher
    entries[README] = README_TEXT.encode("utf-8")

    rows = [r for r in manifest["files"] if r["target"] != WINDOWS_LAUNCHER and r["target"] != README]
    rows.append({"target": LINUX_LAUNCHER, "source": LINUX_LAUNCHER, "sha256": sha256(launcher)})
    rows.append({"target": README, "source": README, "sha256": sha256(entries[README])})
    manifest["files"] = rows
    manifest.setdefault("build", {})["launcher_sha256"] = sha256(launcher)
    manifest["platform"] = "linux"
    entries["mgs-coop/package.json"] = (json.dumps(manifest, indent=2) + "\n").encode("utf-8")

    with zipfile.ZipFile(a.out, "w", zipfile.ZIP_DEFLATED) as z:
        for name in sorted(entries):
            info = zipfile.ZipInfo(name, date_time=(2026, 1, 1, 0, 0, 0))
            info.compress_type = zipfile.ZIP_DEFLATED
            info.external_attr = (0o755 if name == LINUX_LAUNCHER else 0o644) << 16
            z.writestr(info, entries[name])
    print("wrote %s: %d files" % (a.out, len(entries)))


if __name__ == "__main__":
    main()
