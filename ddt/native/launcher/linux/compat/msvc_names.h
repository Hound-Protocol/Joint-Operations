// SPDX-License-Identifier: GPL-3.0-or-later
// Linux build: MSVC runtime function names the launcher sources use. Force-included into every launcher source.
#pragma once
#include <cstdlib>
#include <cwchar>
#include <strings.h>

#define _strnicmp strncasecmp
#define _wcstoui64 std::wcstoull

#include <cstring>
inline constexpr std::size_t _TRUNCATE = static_cast<std::size_t>(-1);
// strncpy_s as the launcher uses it: copy at most `count` characters (all that fit when _TRUNCATE) and always end with a 0.
inline int strncpy_s(char* dest, std::size_t dest_size, const char* src, std::size_t count) {
    if (!dest || dest_size == 0) return 22;
    if (!src) { dest[0] = 0; return 22; }
    std::size_t len = ::strnlen(src, count == _TRUNCATE ? dest_size : count);
    if (len >= dest_size) {
        if (count != _TRUNCATE) { dest[0] = 0; return 34; }
        len = dest_size - 1;
    }
    std::memcpy(dest, src, len);
    dest[len] = 0;
    return 0;
}

#include <ctime>
inline int _dupenv_s(char** buffer, std::size_t* count, const char* name) {
    const char* v = std::getenv(name);
    if (!v) { *buffer = nullptr; if (count) *count = 0; return 0; }
    *buffer = ::strdup(v);
    if (count) *count = std::strlen(v) + 1;
    return *buffer ? 0 : 12;
}
inline int localtime_s(struct tm* out, const time_t* t) { return ::localtime_r(t, out) ? 0 : 22; }
