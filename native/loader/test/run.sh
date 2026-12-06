#!/usr/bin/env bash
# Runs the host-side tests (no game, no Windows): bash native/loader/test/run.sh
set -euo pipefail
cd "$(dirname "$0")"
mkdir -p out
g++ -std=c++17 -O1 -Wall -Wextra -o out/proj_test proj_test.cpp
./out/proj_test
