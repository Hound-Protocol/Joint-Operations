#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-only WITH LicenseRef-JO-Steamworks-MGSV-exception
# Copyright (C) 2026 Hound Protocol and contributors
# Run on the LEAD'S OWN PC. Builds the manifest for a loader release, signs it with your private key file, uploads both
# files to the rolling release "manifest". The key file is read by jo-sign only; nothing here prints it.
#   tools/publish_manifest.sh loader-v0.20.0 ~/.jo-signing-key
set -euo pipefail
TAG="${1:?usage: publish_manifest.sh <loader-vX.Y.Z> <private-key-file>}"; KEY="${2:?private key file}"
cd "$(dirname "$0")/.."
[ -f "$KEY" ] || { echo "FAIL: key file not found: $KEY"; exit 1; }
T=$(mktemp -d); trap 'rm -rf "$T"' EXIT
echo "1/5 build jo-sign";      (cd workbench && cargo build --release --bin jo-sign) >/dev/null
echo "2/5 make manifest";      python3 tools/make_manifest.py --tag "$TAG" --out "$T/manifest.json"
echo "3/5 sign";               workbench/target/release/jo-sign sign "$KEY" "$T/manifest.json"
echo "4/5 check the signature is 128 hex characters"; [ "$(tr -d '\n' < "$T/manifest.json.sig" | wc -c)" = 128 ] && echo OK
echo "5/5 upload to release 'manifest'"
gh release view manifest --repo Hound-Protocol/Joint-Operations >/dev/null 2>&1 || gh release create manifest --repo Hound-Protocol/Joint-Operations --prerelease --title "Update manifest" --notes "Signed update manifest read by the JO-Launcher. Replaced for each loader release."
gh release upload manifest "$T/manifest.json" "$T/manifest.json.sig" --clobber --repo Hound-Protocol/Joint-Operations
echo "DONE: the launcher will now see loader ${TAG#loader-v}"
