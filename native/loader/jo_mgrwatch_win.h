// SPDX-License-Identifier: GPL-3.0-only WITH LicenseRef-JO-Steamworks-MGSV-exception
// Copyright (C) 2026 Hound Protocol and contributors
// Placeholder (ADR 0038): the manager watch is developed in the private lab until the milestone ships.
// The trap function answers "not ours" so the shared exception handler in jo_watch.h behaves as before.
#pragma once

static LONG mwTrap(EXCEPTION_POINTERS *) { return EXCEPTION_CONTINUE_SEARCH; }
static void mgrWatchStart(const wchar_t *ini) {
    if (GetPrivateProfileIntW(L"bronze", L"manager_watch", 0, ini)) logf("manager watch: not in this build");
}
