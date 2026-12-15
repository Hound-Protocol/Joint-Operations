// SPDX-License-Identifier: GPL-3.0-or-later
// Checks of the Linux compatibility layer under native/launcher/linux (Win32 calls on POSIX). Linux build only.
#include <windows.h>

#include <cstdio>
#include <cstdlib>
#include <string>
#include <unistd.h>

#include "core_util.hpp"

namespace {
int g_checks = 0, g_failures = 0;
void Check(bool ok, const char* what) {
    ++g_checks;
    if (!ok) {
        ++g_failures;
        std::printf("FAIL: %s\n", what);
    }
}
std::wstring Widen(const std::string& s) { return std::wstring(s.begin(), s.end()); }
}  // namespace

int main() {
    using namespace ddt::core;
    char tmpl[] = "/tmp/jo-shim-test-XXXXXX";
    if (!mkdtemp(tmpl)) return 2;
    const std::wstring dir = L"Z:" + Widen(tmpl);   // the launcher's own path form: a Windows path on drive Z:
    const std::wstring file = dir + L"\\a.txt";
    const std::wstring moved = dir + L"\\b.txt";

    // Files: create, write, read back, hash, rename, delete.
    HANDLE h = CreateFileW(file.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    Check(h != INVALID_HANDLE_VALUE, "create file under Z:\\tmp\\...");
    DWORD done = 0;
    Check(h != INVALID_HANDLE_VALUE && WriteFile(h, "abc", 3, &done, nullptr) && done == 3, "write 3 bytes");
    if (h != INVALID_HANDLE_VALUE) CloseHandle(h);
    Check(PathExists(file), "path exists after write");
    std::string hex;
    std::uint64_t size = 0;
    Check(Sha256FileHex(file, hex, &size) && size == 3 &&
              hex == "BA7816BF8F01CFEA414140DE5DAE2223B00361A396177A9CB410FF61F20015AD", "SHA-256 of \"abc\"");
    Check(MoveFileExW(file.c_str(), moved.c_str(), MOVEFILE_REPLACE_EXISTING), "rename a.txt to b.txt");
    Check(!PathExists(file) && PathExists(moved), "rename result");
    Check(DeleteFileChecked(moved) && !PathExists(moved), "delete file");
    Check(CreateFileW((dir + L"\\missing").c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr) == INVALID_HANDLE_VALUE &&
              GetLastError() == ERROR_FILE_NOT_FOUND, "opening a missing file reports ERROR_FILE_NOT_FOUND");

    // A named mutex: the second claim of the same name is refused while the first is held.
    HANDLE m1 = CreateMutexW(nullptr, TRUE, L"Local\\jo-shim-test-mutex");
    Check(m1 != nullptr && GetLastError() != ERROR_ALREADY_EXISTS, "first claim of the mutex");
    HANDLE m2 = CreateMutexW(nullptr, TRUE, L"Local\\jo-shim-test-mutex");
    Check(m2 == nullptr || GetLastError() == ERROR_ALREADY_EXISTS, "second claim of the same mutex is refused");
    if (m2) CloseHandle(m2);
    if (m1) CloseHandle(m1);

    // A named event: set it, wait for it.
    HANDLE ev = CreateEventW(nullptr, FALSE, FALSE, L"Local\\jo-shim-test-event");
    Check(ev != nullptr, "create event");
    Check(WaitForSingleObject(ev, 50) == WAIT_TIMEOUT, "unset event times out");
    HANDLE ev2 = OpenEventW(EVENT_MODIFY_STATE, FALSE, L"Local\\jo-shim-test-event");
    Check(ev2 != nullptr && SetEvent(ev2), "open the event by name and set it");
    Check(WaitForSingleObject(ev, 1000) == WAIT_OBJECT_0, "set event wakes the waiter");
    if (ev2) CloseHandle(ev2);
    if (ev) CloseHandle(ev);

    // A child process: start, wait, exit code.
    STARTUPINFOW si{};
    si.cb = sizeof si;
    PROCESS_INFORMATION pi{};
    std::wstring cmd = L"\"/bin/sh\" -c \"exit 7\"";
    Check(CreateProcessW(L"/bin/sh", cmd.data(), nullptr, nullptr, FALSE, 0, nullptr, nullptr, &si, &pi), "start /bin/sh");
    Check(WaitForSingleObject(pi.hProcess, 5000) == WAIT_OBJECT_0, "child ends");
    DWORD code = 0;
    Check(GetExitCodeProcess(pi.hProcess, &code) && code == 7, "child exit code 7");
    CloseHandle(pi.hProcess);
    if (pi.hThread) CloseHandle(pi.hThread);

    std::string rm = std::string("rm -rf ") + tmpl;
    if (std::system(rm.c_str()) != 0) std::printf("note: could not remove %s\n", tmpl);
    std::printf("%d checks, %d failures\n", g_checks, g_failures);
    return g_failures ? 1 : 0;
}
