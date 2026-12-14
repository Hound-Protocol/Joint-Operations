#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-only WITH LicenseRef-JO-Steamworks-MGSV-exception
# Copyright (C) 2026 Hound Protocol and contributors
# Runs the host-side tests (no game, no Windows): bash native/loader/test/run.sh
set -euo pipefail
cd "$(dirname "$0")"
mkdir -p out
g++ -std=c++17 -O1 -Wall -Wextra -o out/proj_test proj_test.cpp
./out/proj_test
g++ -std=c++17 -O1 -w -o out/p71_test p71_test.cpp -I shim -lpthread 2>/dev/null || g++ -std=c++17 -O1 -w -o out/p71_test p71_test.cpp -I shim -lpthread
g++ -std=c++17 -O1 -w -o out/hud_layout_test hud_layout_test.cpp
./out/hud_layout_test | tail -n +1 | grep -E 'FAIL|all ok|FAILED'
./out/p71_test | grep -E "FAIL|PASSED"
g++ -std=c++17 -O1 -Wall -Wextra -o out/packline_test packline_test.cpp
./out/packline_test
g++ -std=c++17 -O1 -Wall -Wextra -o out/route_test route_test.cpp
./out/route_test
g++ -std=c++17 -O1 -Wall -Wextra -o out/hudbronze_test hudbronze_test.cpp
./out/hudbronze_test | grep -E "FAIL|all ok|FAILED"
g++ -std=c++17 -O1 -Wall -Wextra -o out/mgrprobe_test mgrprobe_test.cpp
./out/mgrprobe_test
g++ -std=c++17 -O1 -Wall -Wextra -o out/mgrwatch_test mgrwatch_test.cpp
./out/mgrwatch_test
g++ -std=c++17 -O1 -Wall -Wextra -o out/hook_test hook_test.cpp
./out/hook_test
g++ -std=c++17 -O1 -Wall -Wextra -o out/receipt_test receipt_test.cpp
./out/receipt_test
g++ -std=c++17 -O1 -Wall -Wextra -o out/steps_test steps_test.cpp
./out/steps_test
g++ -std=c++17 -O1 -Wall -Wextra -o out/sha256_test sha256_test.cpp
./out/sha256_test
g++ -std=c++17 -O1 -Wall -Wextra -o out/impair_test impair_test.cpp
./out/impair_test
