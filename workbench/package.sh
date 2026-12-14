#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-only WITH LicenseRef-JO-Steamworks-MGSV-exception
# Copyright (C) 2026 Hound Protocol and contributors
# Builds the loader, tests the Workbench, builds it for Windows and Linux, and packs the tester zips into dist/.
# Needs: g++-mingw-w64-x86-64, Rust with the x86_64-pc-windows-gnu target, zip; optional: pip install ziglang cargo-zigbuild.
set -euo pipefail
cd "$(dirname "$0")"
../native/loader/build.sh >/dev/null
../native/linktest/build.sh >/dev/null
../native/xinput/build.sh >/dev/null
V=Probe-$(grep -m1 'pub const PROBE' src/core.rs | cut -d'"' -f2)
export CARGO_TARGET_X86_64_PC_WINDOWS_GNU_LINKER=x86_64-w64-mingw32-gcc
cargo test --release --quiet
# Linux: built against glibc 2.31 with cargo-zigbuild when available, so it runs on older SteamOS and distros
if command -v cargo-zigbuild >/dev/null; then cargo zigbuild --release --quiet --target x86_64-unknown-linux-gnu.2.31; LBIN=target/x86_64-unknown-linux-gnu/release/jo-workbench
else cargo build --release --quiet; LBIN=target/release/jo-workbench; fi
cargo build --release --quiet --target x86_64-pc-windows-gnu
rm -rf dist && mkdir -p dist/win dist/linux
cp target/x86_64-pc-windows-gnu/release/jo-workbench.exe dist/win/JO_Workbench.exe
cp "$LBIN" dist/linux/jo-workbench
sed 's/$/\r/' TESTERS.txt > dist/win/TESTERS.txt
cp TESTERS.txt dist/linux/TESTERS.txt
# Single files since Probe 5-1A: JO_Workbench.exe (icon built in) and jo-workbench for Linux, which offers to put
# itself in the app menu with its icon on first start. The old zips are no longer made.
cp dist/win/JO_Workbench.exe dist/JO_Workbench.exe
cp dist/linux/jo-workbench dist/jo-workbench
# the loader's two files on their own, for loader-only updates (UPDATE LOADER in the Workbench)
cp ../native/loader/out/dinput8.dll ../native/xinput/out/xinput1_3.dll dist/
(cd dist && sha256sum JO_Workbench.exe jo-workbench win/JO_Workbench.exe linux/jo-workbench dinput8.dll xinput1_3.dll > SHA256SUMS.txt && cat SHA256SUMS.txt)
