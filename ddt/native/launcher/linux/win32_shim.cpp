// SPDX-License-Identifier: GPL-3.0-or-later
// Joint Operations launcher, native Linux build: the Win32 calls the core uses, on POSIX. See compat/windows.h.
#include <windows.h>

#include <dirent.h>
#include <fcntl.h>
#include <signal.h>
#include <sys/file.h>
#include <sys/random.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

#include <algorithm>
#include <cerrno>
#include <chrono>
#include <clocale>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cwctype>
#include <ctime>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

namespace {

thread_local DWORD g_last_error = 0;
struct EventObj;
bool EventSet(const EventObj* e);

DWORD FromErrno(int e) {
    switch (e) {
        case ENOENT: return ERROR_FILE_NOT_FOUND;
        case ENOTDIR: return ERROR_PATH_NOT_FOUND;
        case EACCES: case EPERM: case EROFS: return ERROR_ACCESS_DENIED;
        case EEXIST: return ERROR_FILE_EXISTS;
        case EBUSY: case ETXTBSY: return ERROR_SHARING_VIOLATION;
        default: return 31;   // ERROR_GEN_FAILURE
    }
}
bool Fail(int e) {
    g_last_error = FromErrno(e);
    return false;
}

// UTF-8 <-> wchar_t (32 bit on Linux, one code point per element).
std::string Narrow(const wchar_t* s, std::size_t n) {
    std::string out;
    for (std::size_t i = 0; i < n; ++i) {
        std::uint32_t c = static_cast<std::uint32_t>(s[i]);
        if (c >= 0xD800 && c <= 0xDFFF) c = 0xFFFD;
        if (c < 0x80) out += static_cast<char>(c);
        else if (c < 0x800) { out += static_cast<char>(0xC0 | (c >> 6)); out += static_cast<char>(0x80 | (c & 0x3F)); }
        else if (c < 0x10000) { out += static_cast<char>(0xE0 | (c >> 12)); out += static_cast<char>(0x80 | ((c >> 6) & 0x3F)); out += static_cast<char>(0x80 | (c & 0x3F)); }
        else { out += static_cast<char>(0xF0 | (c >> 18)); out += static_cast<char>(0x80 | ((c >> 12) & 0x3F)); out += static_cast<char>(0x80 | ((c >> 6) & 0x3F)); out += static_cast<char>(0x80 | (c & 0x3F)); }
    }
    return out;
}
std::string Narrow(const wchar_t* s) { return s ? Narrow(s, std::wcslen(s)) : std::string(); }
std::wstring Widen(const char* s, std::size_t n) {
    std::wstring out;
    for (std::size_t i = 0; i < n;) {
        const unsigned char b = static_cast<unsigned char>(s[i]);
        std::uint32_t c = 0xFFFD;
        std::size_t len = 1;
        if (b < 0x80) c = b;
        else if ((b >> 5) == 6 && i + 1 < n) { c = ((b & 0x1Fu) << 6) | (s[i + 1] & 0x3F); len = 2; }
        else if ((b >> 4) == 14 && i + 2 < n) { c = ((b & 0x0Fu) << 12) | ((s[i + 1] & 0x3Fu) << 6) | (s[i + 2] & 0x3F); len = 3; }
        else if ((b >> 3) == 30 && i + 3 < n) { c = ((b & 0x07u) << 18) | ((s[i + 1] & 0x3Fu) << 12) | ((s[i + 2] & 0x3Fu) << 6) | (s[i + 3] & 0x3F); len = 4; }
        out += static_cast<wchar_t>(c);
        i += len;
    }
    return out;
}

// "Z:\home\me" -> "/home/me"; "C:\x" -> "/x"; relative names keep their shape; backslashes become slashes.
std::string ToUnix(const wchar_t* path) {
    if (!path) return {};
    std::string s = Narrow(path);
    if (s.empty()) return s;
    if (s.compare(0, 4, "\\\\?\\") == 0) s.erase(0, 4);
    if (s.size() >= 2 && std::isalpha(static_cast<unsigned char>(s[0])) && s[1] == ':') s.erase(0, 2);
    for (char& c : s)
        if (c == '\\') c = '/';
    if (s.empty()) s = "/";
    return s;
}
std::wstring ToWin(const std::string& unix_path) {
    std::wstring w = Widen(unix_path.data(), unix_path.size());
    for (wchar_t& c : w)
        if (c == L'/') c = L'\\';
    if (!w.empty() && w[0] == L'\\') w.insert(0, L"Z:");
    return w;
}

FILETIME ToFileTime(const struct timespec& t) {
    const ULONGLONG v = (static_cast<ULONGLONG>(t.tv_sec) + 11644473600ull) * 10000000ull + static_cast<ULONGLONG>(t.tv_nsec) / 100;
    return FILETIME{static_cast<DWORD>(v & 0xFFFFFFFFu), static_cast<DWORD>(v >> 32)};
}

DWORD AttributesOf(const std::string& p, struct stat* out) {
    struct stat st {};
    if (lstat(p.c_str(), &st) != 0) {
        g_last_error = FromErrno(errno);
        return INVALID_FILE_ATTRIBUTES;
    }
    DWORD a = 0;
    if (S_ISLNK(st.st_mode)) {
        a |= FILE_ATTRIBUTE_REPARSE_POINT;
        struct stat target {};
        if (stat(p.c_str(), &target) == 0) {
            st = target;
            if (S_ISDIR(target.st_mode)) a |= FILE_ATTRIBUTE_DIRECTORY;
        }
    } else if (S_ISDIR(st.st_mode)) {
        a |= FILE_ATTRIBUTE_DIRECTORY;
    }
    if ((st.st_mode & S_IWUSR) == 0) a |= FILE_ATTRIBUTE_READONLY;
    if (a == 0) a = FILE_ATTRIBUTE_NORMAL;
    if (out) *out = st;
    return a;
}

// Handles.
enum class Kind { file, find, mutex, event, process, http_session, http_connect, http_request };
struct Obj {
    explicit Obj(Kind k) : kind(k) {}
    virtual ~Obj() = default;
    Kind kind;
};
struct FileObj : Obj {
    FileObj() : Obj(Kind::file) {}
    ~FileObj() override { if (fd >= 0) ::close(fd); }
    int fd = -1;
};
struct FindObj : Obj {
    FindObj() : Obj(Kind::find) {}
    std::vector<WIN32_FIND_DATAW> items;
    std::size_t next = 0;
};
struct MutexObj : Obj {
    MutexObj() : Obj(Kind::mutex) {}
    ~MutexObj() override { if (fd >= 0) ::close(fd); }
    int fd = -1;
};
struct EventObj : Obj {   // a named event is two files: <base>.ev exists while it lives, <base>.sig exists while it is set
    EventObj() : Obj(Kind::event) {}
    std::string base;
};
struct ProcessObj : Obj {
    ProcessObj() : Obj(Kind::process) {}
    pid_t pid = 0;
    bool child = false;
    bool reaped = false;   // waitpid has collected the child: its exit code is kept here
    DWORD exit_code = 259;   // STILL_ACTIVE until then
};
// Collects a finished child (without waiting) and keeps its exit code. True once the child has ended.
bool ReapChild(ProcessObj* p) {
    if (p->reaped) return true;
    int status = 0;
    const pid_t r = ::waitpid(p->pid, &status, WNOHANG);
    if (r == 0) return false;
    p->reaped = true;
    p->exit_code = (r == p->pid && WIFEXITED(status)) ? static_cast<DWORD>(WEXITSTATUS(status)) : 1;
    return true;
}
struct HttpSession : Obj { HttpSession() : Obj(Kind::http_session) {} };
struct HttpConnect : Obj {
    HttpConnect() : Obj(Kind::http_connect) {}
    std::string host;
    unsigned port = 443;
};
struct HttpRequest : Obj {
    HttpRequest() : Obj(Kind::http_request) {}
    ~HttpRequest() override {
        if (fd >= 0) ::close(fd);
        if (!body.empty()) ::unlink(body.c_str());
    }
    std::string host, path, body;
    unsigned port = 443;
    bool secure = true;
    int fd = -1;
    long status = 0;
    long long length = -1;
    std::string location;
};

Obj* AsObj(HANDLE h) {
    if (!h || h == INVALID_HANDLE_VALUE) return nullptr;
    return static_cast<Obj*>(h);
}
FileObj* AsFile(HANDLE h) {
    Obj* o = AsObj(h);
    return o && o->kind == Kind::file ? static_cast<FileObj*>(o) : nullptr;
}

struct Init {
    Init() {
        if (!std::setlocale(LC_CTYPE, "C.UTF-8")) std::setlocale(LC_CTYPE, "en_US.UTF-8");
    }
} g_init;

// SHA-256 and MD5 (streaming).
struct Sha256 {
    std::uint32_t h[8] = {0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a, 0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19};
    unsigned char buf[64] = {};
    std::uint64_t total = 0;
    std::size_t fill = 0;
    static std::uint32_t R(std::uint32_t x, int n) { return (x >> n) | (x << (32 - n)); }
    void Block(const unsigned char* p) {
        static const std::uint32_t K[64] = {
            0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5, 0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5, 0xd807aa98, 0x12835b01, 0x243185be,
            0x550c7dc3, 0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174, 0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc, 0x2de92c6f, 0x4a7484aa,
            0x5cb0a9dc, 0x76f988da, 0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7, 0xc6e00bf3, 0xd5a79147, 0x06ca6351, 0x14292967, 0x27b70a85,
            0x2e1b2138, 0x4d2c6dfc, 0x53380d13, 0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85, 0xa2bfe8a1, 0xa81a664b, 0xc24b8b70, 0xc76c51a3,
            0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070, 0x19a4c116, 0x1e376c08, 0x2748774c, 0x34b0bcb5, 0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f,
            0x682e6ff3, 0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208, 0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2};
        std::uint32_t w[64];
        for (int i = 0; i < 16; ++i)
            w[i] = (std::uint32_t{p[i * 4]} << 24) | (std::uint32_t{p[i * 4 + 1]} << 16) | (std::uint32_t{p[i * 4 + 2]} << 8) | p[i * 4 + 3];
        for (int i = 16; i < 64; ++i) {
            const std::uint32_t s0 = R(w[i - 15], 7) ^ R(w[i - 15], 18) ^ (w[i - 15] >> 3);
            const std::uint32_t s1 = R(w[i - 2], 17) ^ R(w[i - 2], 19) ^ (w[i - 2] >> 10);
            w[i] = w[i - 16] + s0 + w[i - 7] + s1;
        }
        std::uint32_t a = h[0], b = h[1], c = h[2], d = h[3], e = h[4], f = h[5], g = h[6], hh = h[7];
        for (int i = 0; i < 64; ++i) {
            const std::uint32_t t1 = hh + (R(e, 6) ^ R(e, 11) ^ R(e, 25)) + ((e & f) ^ (~e & g)) + K[i] + w[i];
            const std::uint32_t t2 = (R(a, 2) ^ R(a, 13) ^ R(a, 22)) + ((a & b) ^ (a & c) ^ (b & c));
            hh = g; g = f; f = e; e = d + t1; d = c; c = b; b = a; a = t1 + t2;
        }
        h[0] += a; h[1] += b; h[2] += c; h[3] += d; h[4] += e; h[5] += f; h[6] += g; h[7] += hh;
    }
    void Update(const unsigned char* p, std::size_t n) {
        total += n;
        while (n) {
            const std::size_t take = std::min<std::size_t>(64 - fill, n);
            std::memcpy(buf + fill, p, take);
            fill += take; p += take; n -= take;
            if (fill == 64) { Block(buf); fill = 0; }
        }
    }
    void Finish(unsigned char* out) {
        const std::uint64_t bits = total * 8;
        unsigned char pad = 0x80;
        Update(&pad, 1);
        pad = 0;
        while (fill != 56) Update(&pad, 1);
        unsigned char len[8];
        for (int i = 0; i < 8; ++i) len[i] = static_cast<unsigned char>(bits >> (56 - 8 * i));
        Update(len, 8);
        for (int i = 0; i < 8; ++i) {
            out[i * 4] = static_cast<unsigned char>(h[i] >> 24); out[i * 4 + 1] = static_cast<unsigned char>(h[i] >> 16);
            out[i * 4 + 2] = static_cast<unsigned char>(h[i] >> 8); out[i * 4 + 3] = static_cast<unsigned char>(h[i]);
        }
    }
};
struct Md5 {
    std::uint32_t a = 0x67452301, b = 0xefcdab89, c = 0x98badcfe, d = 0x10325476;
    unsigned char buf[64] = {};
    std::uint64_t total = 0;
    std::size_t fill = 0;
    static std::uint32_t L(std::uint32_t x, int n) { return (x << n) | (x >> (32 - n)); }
    void Block(const unsigned char* p) {
        static const std::uint32_t K[64] = {
            0xd76aa478, 0xe8c7b756, 0x242070db, 0xc1bdceee, 0xf57c0faf, 0x4787c62a, 0xa8304613, 0xfd469501, 0x698098d8, 0x8b44f7af, 0xffff5bb1,
            0x895cd7be, 0x6b901122, 0xfd987193, 0xa679438e, 0x49b40821, 0xf61e2562, 0xc040b340, 0x265e5a51, 0xe9b6c7aa, 0xd62f105d, 0x02441453,
            0xd8a1e681, 0xe7d3fbc8, 0x21e1cde6, 0xc33707d6, 0xf4d50d87, 0x455a14ed, 0xa9e3e905, 0xfcefa3f8, 0x676f02d9, 0x8d2a4c8a, 0xfffa3942,
            0x8771f681, 0x6d9d6122, 0xfde5380c, 0xa4beea44, 0x4bdecfa9, 0xf6bb4b60, 0xbebfbc70, 0x289b7ec6, 0xeaa127fa, 0xd4ef3085, 0x04881d05,
            0xd9d4d039, 0xe6db99e5, 0x1fa27cf8, 0xc4ac5665, 0xf4292244, 0x432aff97, 0xab9423a7, 0xfc93a039, 0x655b59c3, 0x8f0ccc92, 0xffeff47d,
            0x85845dd1, 0x6fa87e4f, 0xfe2ce6e0, 0xa3014314, 0x4e0811a1, 0xf7537e82, 0xbd3af235, 0x2ad7d2bb, 0xeb86d391};
        static const int S[64] = {7, 12, 17, 22, 7, 12, 17, 22, 7, 12, 17, 22, 7, 12, 17, 22, 5, 9, 14, 20, 5, 9, 14, 20, 5, 9, 14, 20, 5, 9, 14, 20,
                                  4, 11, 16, 23, 4, 11, 16, 23, 4, 11, 16, 23, 4, 11, 16, 23, 6, 10, 15, 21, 6, 10, 15, 21, 6, 10, 15, 21, 6, 10, 15, 21};
        std::uint32_t m[16];
        for (int i = 0; i < 16; ++i)
            m[i] = std::uint32_t{p[i * 4]} | (std::uint32_t{p[i * 4 + 1]} << 8) | (std::uint32_t{p[i * 4 + 2]} << 16) | (std::uint32_t{p[i * 4 + 3]} << 24);
        std::uint32_t A = a, B = b, C = c, D = d;
        for (int i = 0; i < 64; ++i) {
            std::uint32_t f;
            int g;
            if (i < 16) { f = (B & C) | (~B & D); g = i; }
            else if (i < 32) { f = (D & B) | (~D & C); g = (5 * i + 1) % 16; }
            else if (i < 48) { f = B ^ C ^ D; g = (3 * i + 5) % 16; }
            else { f = C ^ (B | ~D); g = (7 * i) % 16; }
            f += A + K[i] + m[g];
            A = D; D = C; C = B; B += L(f, S[i]);
        }
        a += A; b += B; c += C; d += D;
    }
    void Update(const unsigned char* p, std::size_t n) {
        total += n;
        while (n) {
            const std::size_t take = std::min<std::size_t>(64 - fill, n);
            std::memcpy(buf + fill, p, take);
            fill += take; p += take; n -= take;
            if (fill == 64) { Block(buf); fill = 0; }
        }
    }
    void Finish(unsigned char* out) {
        const std::uint64_t bits = total * 8;
        unsigned char pad = 0x80;
        Update(&pad, 1);
        pad = 0;
        while (fill != 56) Update(&pad, 1);
        unsigned char len[8];
        for (int i = 0; i < 8; ++i) len[i] = static_cast<unsigned char>(bits >> (8 * i));
        Update(len, 8);
        const std::uint32_t v[4] = {a, b, c, d};
        for (int i = 0; i < 4; ++i)
            for (int j = 0; j < 4; ++j) out[i * 4 + j] = static_cast<unsigned char>(v[i] >> (8 * j));
    }
};
struct HashAlg { bool md5; };
struct HashObj {
    bool md5 = false;
    Sha256 sha;
    Md5 m;
};

bool WildMatch(const char* pat, const char* s) {
    if (!*pat) return !*s;
    if (*pat == '*') return WildMatch(pat + 1, s) || (*s && WildMatch(pat, s + 1));
    if (*s && (*pat == '?' || *pat == *s)) return WildMatch(pat + 1, s + 1);
    return false;
}

std::string TempFile(const char* tag) {
    const char* dir = std::getenv("TMPDIR");
    std::string t = std::string(dir && *dir ? dir : "/tmp") + "/ddt-" + tag + "-XXXXXX";
    const int fd = mkstemp(t.data());
    if (fd < 0) return {};
    ::close(fd);
    return t;
}

}  // namespace

// ---- Files ----------------------------------------------------------------------------------------------------------
HANDLE CreateFileW(LPCWSTR path, DWORD access, DWORD, void*, DWORD disposition, DWORD, HANDLE) {
    const std::string p = ToUnix(path);
    int flags = O_CLOEXEC;
    const bool w = (access & GENERIC_WRITE) != 0, r = (access & GENERIC_READ) != 0, app = (access & FILE_APPEND_DATA) != 0;
    if (w && r) flags |= O_RDWR;
    else if (w || app) flags |= O_WRONLY;
    else flags |= O_RDONLY;
    if (app && !w) flags |= O_APPEND;
    switch (disposition) {
        case CREATE_NEW: flags |= O_CREAT | O_EXCL; break;
        case CREATE_ALWAYS: flags |= O_CREAT | O_TRUNC; break;
        case OPEN_ALWAYS: flags |= O_CREAT; break;
        default: break;
    }
    const int fd = ::open(p.c_str(), flags, 0666);
    if (fd < 0) {
        Fail(errno);
        return INVALID_HANDLE_VALUE;
    }
    auto* f = new FileObj();
    f->fd = fd;
    return f;
}
BOOL ReadFile(HANDLE h, LPVOID buf, DWORD n, LPDWORD done, OVERLAPPED* at) {
    FileObj* f = AsFile(h);
    if (!f) { g_last_error = 6; return FALSE; }
    const ssize_t got = at ? ::pread(f->fd, buf, n, static_cast<off_t>((static_cast<std::uint64_t>(at->OffsetHigh) << 32) | at->Offset))
                           : ::read(f->fd, buf, n);
    if (got < 0) { Fail(errno); if (done) *done = 0; return FALSE; }
    if (done) *done = static_cast<DWORD>(got);
    return TRUE;
}
BOOL WriteFile(HANDLE h, LPCVOID buf, DWORD n, LPDWORD done, OVERLAPPED* at) {
    FileObj* f = AsFile(h);
    if (!f) { g_last_error = 6; return FALSE; }
    const ssize_t put = at ? ::pwrite(f->fd, buf, n, static_cast<off_t>((static_cast<std::uint64_t>(at->OffsetHigh) << 32) | at->Offset))
                           : ::write(f->fd, buf, n);
    if (put < 0) { Fail(errno); if (done) *done = 0; return FALSE; }
    if (done) *done = static_cast<DWORD>(put);
    return TRUE;
}
BOOL FlushFileBuffers(HANDLE h) {
    FileObj* f = AsFile(h);
    return f && ::fsync(f->fd) == 0 ? TRUE : (f ? Fail(errno) : false);
}
BOOL CloseHandle(HANDLE h) {
    Obj* o = AsObj(h);
    if (!o) { g_last_error = 6; return FALSE; }
    delete o;
    return TRUE;
}
BOOL GetFileSizeEx(HANDLE h, LARGE_INTEGER* size) {
    FileObj* f = AsFile(h);
    struct stat st {};
    if (!f || fstat(f->fd, &st) != 0) return f ? Fail(errno) : false;
    size->QuadPart = st.st_size;
    return TRUE;
}
BOOL SetFilePointerEx(HANDLE h, LARGE_INTEGER d, LARGE_INTEGER* now, DWORD method) {
    FileObj* f = AsFile(h);
    if (!f) return FALSE;
    const off_t r = ::lseek(f->fd, static_cast<off_t>(d.QuadPart), method == FILE_BEGIN ? SEEK_SET : method == FILE_CURRENT ? SEEK_CUR : SEEK_END);
    if (r < 0) return Fail(errno);
    if (now) now->QuadPart = r;
    return TRUE;
}
BOOL SetEndOfFile(HANDLE h) {
    FileObj* f = AsFile(h);
    if (!f) return FALSE;
    const off_t at = ::lseek(f->fd, 0, SEEK_CUR);
    return ::ftruncate(f->fd, at) == 0 ? TRUE : Fail(errno);
}
BOOL GetFileInformationByHandle(HANDLE h, BY_HANDLE_FILE_INFORMATION* info) {
    FileObj* f = AsFile(h);
    struct stat st {};
    if (!f || fstat(f->fd, &st) != 0) return f ? Fail(errno) : false;
    *info = BY_HANDLE_FILE_INFORMATION{};
    info->dwFileAttributes = S_ISDIR(st.st_mode) ? FILE_ATTRIBUTE_DIRECTORY : FILE_ATTRIBUTE_NORMAL;
    info->ftLastWriteTime = ToFileTime(st.st_mtim);
    info->ftCreationTime = ToFileTime(st.st_ctim);
    info->ftLastAccessTime = ToFileTime(st.st_atim);
    info->dwVolumeSerialNumber = static_cast<DWORD>(st.st_dev ^ (static_cast<std::uint64_t>(st.st_dev) >> 32));
    info->nFileSizeLow = static_cast<DWORD>(static_cast<std::uint64_t>(st.st_size) & 0xFFFFFFFFu);
    info->nFileSizeHigh = static_cast<DWORD>(static_cast<std::uint64_t>(st.st_size) >> 32);
    info->nNumberOfLinks = static_cast<DWORD>(st.st_nlink);
    info->nFileIndexLow = static_cast<DWORD>(static_cast<std::uint64_t>(st.st_ino) & 0xFFFFFFFFu);
    info->nFileIndexHigh = static_cast<DWORD>(static_cast<std::uint64_t>(st.st_ino) >> 32);
    return TRUE;
}
BOOL SetFileInformationByHandle(HANDLE, int, void*, DWORD) { return TRUE; }   // basic info (times / attributes): not needed on Linux
BOOL GetFileInformationByHandleEx(HANDLE h, int, void* info, DWORD) {   // only FileBasicInfo is used
    FileObj* f = AsFile(h);
    struct stat st {};
    if (!f || fstat(f->fd, &st) != 0) return f ? Fail(errno) : false;
    auto q = [](const struct timespec& t) {
        LARGE_INTEGER v;
        v.QuadPart = static_cast<LONGLONG>((static_cast<ULONGLONG>(t.tv_sec) + 11644473600ull) * 10000000ull + static_cast<ULONGLONG>(t.tv_nsec) / 100);
        return v;
    };
    auto* b = static_cast<FILE_BASIC_INFO*>(info);
    b->CreationTime = q(st.st_ctim);
    b->LastAccessTime = q(st.st_atim);
    b->LastWriteTime = q(st.st_mtim);
    b->ChangeTime = q(st.st_ctim);
    b->FileAttributes = S_ISDIR(st.st_mode) ? FILE_ATTRIBUTE_DIRECTORY : FILE_ATTRIBUTE_NORMAL;
    return TRUE;
}   // basic info (times / attributes): not needed on Linux
DWORD GetFileAttributesW(LPCWSTR path) { return AttributesOf(ToUnix(path), nullptr); }
BOOL GetFileAttributesExW(LPCWSTR path, int, void* data) {
    struct stat st {};
    const DWORD a = AttributesOf(ToUnix(path), &st);
    if (a == INVALID_FILE_ATTRIBUTES) return FALSE;
    auto* d = static_cast<WIN32_FILE_ATTRIBUTE_DATA*>(data);
    d->dwFileAttributes = a;
    d->ftCreationTime = ToFileTime(st.st_ctim);
    d->ftLastAccessTime = ToFileTime(st.st_atim);
    d->ftLastWriteTime = ToFileTime(st.st_mtim);
    d->nFileSizeLow = static_cast<DWORD>(static_cast<std::uint64_t>(st.st_size) & 0xFFFFFFFFu);
    d->nFileSizeHigh = static_cast<DWORD>(static_cast<std::uint64_t>(st.st_size) >> 32);
    return TRUE;
}
BOOL SetFileAttributesW(LPCWSTR path, DWORD attributes) {
    const std::string p = ToUnix(path);
    struct stat st {};
    if (stat(p.c_str(), &st) != 0) return Fail(errno);
    mode_t m = st.st_mode;
    if (attributes & FILE_ATTRIBUTE_READONLY) m &= ~static_cast<mode_t>(S_IWUSR | S_IWGRP | S_IWOTH);
    else m |= S_IWUSR;
    return ::chmod(p.c_str(), m) == 0 ? TRUE : Fail(errno);
}
BOOL CreateDirectoryW(LPCWSTR path, void*) { return ::mkdir(ToUnix(path).c_str(), 0777) == 0 ? TRUE : Fail(errno); }
BOOL RemoveDirectoryW(LPCWSTR path) { return ::rmdir(ToUnix(path).c_str()) == 0 ? TRUE : Fail(errno); }
BOOL DeleteFileW(LPCWSTR path) {
    const std::string p = ToUnix(path);
    struct stat st {};
    if (lstat(p.c_str(), &st) == 0 && S_ISDIR(st.st_mode)) { g_last_error = ERROR_ACCESS_DENIED; return FALSE; }
    return ::unlink(p.c_str()) == 0 ? TRUE : Fail(errno);
}
BOOL MoveFileExW(LPCWSTR from, LPCWSTR to, DWORD flags) {
    if (flags & MOVEFILE_DELAY_UNTIL_REBOOT) { g_last_error = 50; return FALSE; }
    const std::string a = ToUnix(from), b = ToUnix(to);
    if (!(flags & MOVEFILE_REPLACE_EXISTING) && ::access(b.c_str(), F_OK) == 0) { g_last_error = ERROR_ALREADY_EXISTS; return FALSE; }
    if (::rename(a.c_str(), b.c_str()) == 0) return TRUE;
    if (errno == EXDEV && (flags & MOVEFILE_COPY_ALLOWED)) {
        if (CopyFileW(from, to, FALSE)) { ::unlink(a.c_str()); return TRUE; }
        return FALSE;
    }
    return Fail(errno);
}
BOOL CopyFileW(LPCWSTR from, LPCWSTR to, BOOL fail_if_exists) {
    const std::string a = ToUnix(from), b = ToUnix(to);
    const int in = ::open(a.c_str(), O_RDONLY | O_CLOEXEC);
    if (in < 0) return Fail(errno);
    struct stat st {};
    fstat(in, &st);
    const int out = ::open(b.c_str(), O_WRONLY | O_CREAT | O_CLOEXEC | (fail_if_exists ? O_EXCL : O_TRUNC), st.st_mode & 0777);
    if (out < 0) { const int e = errno; ::close(in); return Fail(e); }
    char buf[1 << 16];
    bool ok = true;
    for (;;) {
        const ssize_t n = ::read(in, buf, sizeof buf);
        if (n < 0) { ok = Fail(errno); break; }
        if (n == 0) break;
        ssize_t off = 0;
        while (off < n) {
            const ssize_t put = ::write(out, buf + off, static_cast<std::size_t>(n - off));
            if (put < 0) { ok = Fail(errno); break; }
            off += put;
        }
        if (!ok) break;
    }
    ::close(in);
    ::close(out);
    return ok ? TRUE : FALSE;
}
DWORD GetFullPathNameW(LPCWSTR path, DWORD size, LPWSTR out, LPWSTR* file_part) {
    std::wstring w = path ? path : L"";
    const bool absolute = (w.size() >= 2 && w[1] == L':') || (!w.empty() && (w[0] == L'\\' || w[0] == L'/'));
    if (!absolute) {
        char cwd[4096];
        std::wstring base = getcwd(cwd, sizeof cwd) ? ToWin(cwd) : std::wstring(L"Z:\\");
        w = base + L"\\" + w;
    }
    for (wchar_t& c : w)
        if (c == L'/') c = L'\\';
    std::wstring drive = L"Z:";
    if (w.size() >= 2 && w[1] == L':') { drive = w.substr(0, 2); w.erase(0, 2); }
    std::vector<std::wstring> parts;
    std::size_t i = 0;
    while (i <= w.size()) {
        std::size_t j = w.find(L'\\', i);
        if (j == std::wstring::npos) j = w.size();
        const std::wstring seg = w.substr(i, j - i);
        if (seg == L"..") { if (!parts.empty()) parts.pop_back(); }
        else if (!seg.empty() && seg != L".") parts.push_back(seg);
        i = j + 1;
    }
    std::wstring r = drive;
    if (parts.empty()) r += L"\\";
    for (const std::wstring& p : parts) r += L"\\" + p;
    if (size < r.size() + 1) return static_cast<DWORD>(r.size() + 1);
    std::wmemcpy(out, r.c_str(), r.size() + 1);
    if (file_part) {
        const std::size_t slash = r.rfind(L'\\');
        *file_part = out + (slash == std::wstring::npos ? 0 : slash + 1);
    }
    return static_cast<DWORD>(r.size());
}
HANDLE FindFirstFileW(LPCWSTR pattern, WIN32_FIND_DATAW* data) {
    const std::string pat = ToUnix(pattern);
    const std::size_t slash = pat.rfind('/');
    const std::string dir = slash == std::string::npos ? "." : (slash == 0 ? "/" : pat.substr(0, slash));
    const std::string mask = slash == std::string::npos ? pat : pat.substr(slash + 1);
    DIR* d = ::opendir(dir.c_str());
    if (!d) { Fail(errno); return INVALID_HANDLE_VALUE; }
    auto* f = new FindObj();
    while (dirent* e = ::readdir(d)) {
        if (!(mask == "*.*" || mask == "*" || WildMatch(mask.c_str(), e->d_name))) continue;
        WIN32_FIND_DATAW fd{};
        const std::string full = (dir == "/" ? "" : dir) + "/" + e->d_name;
        struct stat st {};
        const DWORD a = AttributesOf(full, &st);
        fd.dwFileAttributes = a == INVALID_FILE_ATTRIBUTES ? FILE_ATTRIBUTE_NORMAL : a;
        if (a != INVALID_FILE_ATTRIBUTES) {
            fd.ftLastWriteTime = ToFileTime(st.st_mtim);
            fd.ftCreationTime = ToFileTime(st.st_ctim);
            fd.ftLastAccessTime = ToFileTime(st.st_atim);
            fd.nFileSizeLow = static_cast<DWORD>(static_cast<std::uint64_t>(st.st_size) & 0xFFFFFFFFu);
            fd.nFileSizeHigh = static_cast<DWORD>(static_cast<std::uint64_t>(st.st_size) >> 32);
        }
        const std::wstring name = Widen(e->d_name, std::strlen(e->d_name));
        std::wcsncpy(fd.cFileName, name.c_str(), MAX_PATH - 1);
        f->items.push_back(fd);
    }
    ::closedir(d);
    if (f->items.empty()) { delete f; g_last_error = ERROR_FILE_NOT_FOUND; return INVALID_HANDLE_VALUE; }
    *data = f->items[0];
    f->next = 1;
    return f;
}
HANDLE FindFirstFileExW(LPCWSTR pattern, int, void* data, int, void*, DWORD) {
    return FindFirstFileW(pattern, static_cast<WIN32_FIND_DATAW*>(data));
}
BOOL FindNextFileW(HANDLE h, WIN32_FIND_DATAW* data) {
    Obj* o = AsObj(h);
    if (!o || o->kind != Kind::find) return FALSE;
    auto* f = static_cast<FindObj*>(o);
    if (f->next >= f->items.size()) { g_last_error = 18; return FALSE; }   // ERROR_NO_MORE_FILES
    *data = f->items[f->next++];
    return TRUE;
}
BOOL FindClose(HANDLE h) { return CloseHandle(h); }

// ---- Errors, text, clock ----------------------------------------------------------------------------------------------
DWORD GetLastError() { return g_last_error; }
void SetLastError(DWORD e) { g_last_error = e; }
DWORD FormatMessageW(DWORD flags, LPCVOID, DWORD id, DWORD, LPWSTR buf, DWORD size, void*) {
    int e = EIO;
    switch (id) {
        case ERROR_FILE_NOT_FOUND: e = ENOENT; break;
        case ERROR_PATH_NOT_FOUND: e = ENOTDIR; break;
        case ERROR_ACCESS_DENIED: e = EACCES; break;
        case ERROR_FILE_EXISTS: case ERROR_ALREADY_EXISTS: e = EEXIST; break;
        case ERROR_SHARING_VIOLATION: case ERROR_LOCK_VIOLATION: e = EBUSY; break;
        default: break;
    }
    const std::wstring text = Widen(std::strerror(e), std::strlen(std::strerror(e)));
    if (flags & FORMAT_MESSAGE_ALLOCATE_BUFFER) {
        auto* mem = static_cast<wchar_t*>(std::malloc((text.size() + 1) * sizeof(wchar_t)));
        if (!mem) return 0;
        std::wmemcpy(mem, text.c_str(), text.size() + 1);
        *reinterpret_cast<LPWSTR*>(buf) = mem;
        return static_cast<DWORD>(text.size());
    }
    if (!buf || size == 0) return 0;
    const std::size_t n = std::min<std::size_t>(text.size(), size - 1);
    std::wmemcpy(buf, text.c_str(), n);
    buf[n] = 0;
    return static_cast<DWORD>(n);
}
HANDLE LocalFree(HANDLE h) {
    std::free(h);
    return nullptr;
}
int MultiByteToWideChar(UINT, DWORD, const char* src, int n, wchar_t* dst, int dst_n) {
    const std::size_t len = n < 0 ? std::strlen(src) + 1 : static_cast<std::size_t>(n);
    const std::wstring w = Widen(src, len);
    if (dst_n == 0) return static_cast<int>(w.size());
    if (static_cast<std::size_t>(dst_n) < w.size()) { g_last_error = ERROR_INSUFFICIENT_BUFFER; return 0; }
    std::wmemcpy(dst, w.c_str(), w.size());
    return static_cast<int>(w.size());
}
int WideCharToMultiByte(UINT, DWORD, const wchar_t* src, int n, char* dst, int dst_n, const char*, BOOL* used_def) {
    if (used_def) *used_def = FALSE;
    const std::size_t len = n < 0 ? std::wcslen(src) + 1 : static_cast<std::size_t>(n);
    const std::string s = Narrow(src, len);
    if (dst_n == 0) return static_cast<int>(s.size());
    if (static_cast<std::size_t>(dst_n) < s.size()) { g_last_error = ERROR_INSUFFICIENT_BUFFER; return 0; }
    std::memcpy(dst, s.data(), s.size());
    return static_cast<int>(s.size());
}
int CompareStringOrdinal(LPCWSTR a, int na, LPCWSTR b, int nb, BOOL ignore_case) {
    const std::size_t la = na < 0 ? std::wcslen(a) : static_cast<std::size_t>(na);
    const std::size_t lb = nb < 0 ? std::wcslen(b) : static_cast<std::size_t>(nb);
    for (std::size_t i = 0; i < std::min(la, lb); ++i) {
        wint_t x = static_cast<wint_t>(a[i]), y = static_cast<wint_t>(b[i]);
        if (ignore_case) { x = std::towupper(x); y = std::towupper(y); }
        if (x != y) return x < y ? static_cast<int>(CSTR_LESS_THAN) : static_cast<int>(CSTR_GREATER_THAN);
    }
    return la == lb ? static_cast<int>(CSTR_EQUAL) : la < lb ? static_cast<int>(CSTR_LESS_THAN) : static_cast<int>(CSTR_GREATER_THAN);
}
int LCMapStringEx(LPCWSTR, DWORD, LPCWSTR src, int n, LPWSTR dst, int dst_n, void*, void*, LPVOID) {
    const std::size_t len = n < 0 ? std::wcslen(src) + 1 : static_cast<std::size_t>(n);
    if (dst_n == 0) return static_cast<int>(len);
    if (static_cast<std::size_t>(dst_n) < len) return 0;
    for (std::size_t i = 0; i < len; ++i) dst[i] = static_cast<wchar_t>(std::towupper(static_cast<wint_t>(src[i])));
    return static_cast<int>(len);
}
void Sleep(DWORD ms) { std::this_thread::sleep_for(std::chrono::milliseconds(ms)); }
ULONGLONG GetTickCount64() {
    struct timespec t {};
    clock_gettime(CLOCK_MONOTONIC, &t);
    return static_cast<ULONGLONG>(t.tv_sec) * 1000ull + static_cast<ULONGLONG>(t.tv_nsec) / 1000000ull;
}
BOOL QueryPerformanceCounter(LARGE_INTEGER* v) {
    struct timespec t {};
    clock_gettime(CLOCK_MONOTONIC, &t);
    v->QuadPart = static_cast<LONGLONG>(t.tv_sec) * 1000000000ll + t.tv_nsec;
    return TRUE;
}
BOOL QueryPerformanceFrequency(LARGE_INTEGER* v) {
    v->QuadPart = 1000000000ll;
    return TRUE;
}
void GetSystemTimeAsFileTime(FILETIME* ft) {
    struct timespec t {};
    clock_gettime(CLOCK_REALTIME, &t);
    *ft = ToFileTime(t);
}
DWORD GetCurrentProcessId() { return static_cast<DWORD>(getpid()); }
UINT GetWindowsDirectoryW(LPWSTR out, UINT size) {   // there is none; a folder that holds no fonts the launcher wants
    static const wchar_t kDir[] = L"Z:\\usr\\share";
    const UINT n = static_cast<UINT>(std::wcslen(kDir));
    if (size <= n) return n + 1;
    std::wmemcpy(out, kDir, n + 1);
    return n;
}
DWORD GetModuleFileNameW(HANDLE, LPWSTR out, DWORD size) {   // the running program, as a "Z:\..." path
    char buf[4096];
    const ssize_t n = ::readlink("/proc/self/exe", buf, sizeof buf - 1);
    if (n <= 0) return 0;
    const std::wstring w = ToWin(std::string(buf, static_cast<std::size_t>(n)));
    if (size <= w.size()) { g_last_error = ERROR_INSUFFICIENT_BUFFER; return size; }
    std::wmemcpy(out, w.c_str(), w.size() + 1);
    return static_cast<DWORD>(w.size());
}

// ---- Mutex, process -------------------------------------------------------------------------------------------------
HANDLE CreateMutexW(void*, BOOL initial_owner, LPCWSTR name) {
    std::string path;
    if (name && *name) {
        const std::string n = Narrow(name);
        Sha256 s;
        s.Update(reinterpret_cast<const unsigned char*>(n.data()), n.size());
        unsigned char d[32];
        s.Finish(d);
        char hex[17];
        for (int i = 0; i < 8; ++i) std::snprintf(hex + i * 2, 3, "%02x", d[i]);
        const char* run = std::getenv("XDG_RUNTIME_DIR");
        path = std::string(run && *run ? run : "/tmp") + "/ddt-lock-" + hex;
    }
    auto* m = new MutexObj();
    m->fd = path.empty() ? ::open("/dev/null", O_RDWR | O_CLOEXEC) : ::open(path.c_str(), O_RDWR | O_CREAT | O_CLOEXEC, 0666);
    if (m->fd < 0) { Fail(errno); delete m; return nullptr; }
    g_last_error = 0;
    // Owner at creation: take the lock now. A mutex somebody else holds is "already there" (ERROR_ALREADY_EXISTS), as in Win32.
    if (initial_owner && ::flock(m->fd, LOCK_EX | LOCK_NB) != 0) g_last_error = ERROR_ALREADY_EXISTS;
    return m;
}
BOOL ReleaseMutex(HANDLE h) {
    Obj* o = AsObj(h);
    if (!o || o->kind != Kind::mutex) return FALSE;
    return ::flock(static_cast<MutexObj*>(o)->fd, LOCK_UN) == 0 ? TRUE : FALSE;
}
DWORD WaitForSingleObject(HANDLE h, DWORD ms) {
    Obj* o = AsObj(h);
    if (!o) return WAIT_FAILED;
    const ULONGLONG start = GetTickCount64();
    if (o->kind == Kind::mutex) {
        const int fd = static_cast<MutexObj*>(o)->fd;
        for (;;) {
            if (::flock(fd, LOCK_EX | LOCK_NB) == 0) return WAIT_OBJECT_0;
            if (ms != INFINITE && GetTickCount64() - start >= ms) return WAIT_TIMEOUT;
            Sleep(10);
        }
    }
    if (o->kind == Kind::event) {
        auto* e = static_cast<EventObj*>(o);
        for (;;) {
            if (EventSet(e)) { ::unlink((e->base + ".sig").c_str()); return WAIT_OBJECT_0; }   // auto-reset
            if (ms != INFINITE && GetTickCount64() - start >= ms) return WAIT_TIMEOUT;
            Sleep(10);
        }
    }
    if (o->kind == Kind::process) {
        auto* p = static_cast<ProcessObj*>(o);
        for (;;) {
            if (p->child) {
                if (ReapChild(p)) return WAIT_OBJECT_0;
            } else if (::kill(p->pid, 0) != 0) {
                return WAIT_OBJECT_0;
            } else {
                char path[64];
                std::snprintf(path, sizeof path, "/proc/%d/stat", static_cast<int>(p->pid));
                if (FILE* f = std::fopen(path, "r")) {
                    char line[512] = {};
                    const bool got = std::fgets(line, sizeof line, f) != nullptr;
                    std::fclose(f);
                    const char* close = got ? std::strrchr(line, ')') : nullptr;
                    if (close && close[1] == ' ' && close[2] == 'Z') return WAIT_OBJECT_0;   // a zombie has exited
                }
            }
            if (ms != INFINITE && GetTickCount64() - start >= ms) return WAIT_TIMEOUT;
            Sleep(20);
        }
    }
    return WAIT_FAILED;
}
namespace {
std::string EventBase(LPCWSTR name) {
    const std::string n = Narrow(name);
    Sha256 s;
    s.Update(reinterpret_cast<const unsigned char*>(n.data()), n.size());
    unsigned char d[32];
    s.Finish(d);
    char hex[17];
    for (int i = 0; i < 8; ++i) std::snprintf(hex + i * 2, 3, "%02x", d[i]);
    const char* run = std::getenv("XDG_RUNTIME_DIR");
    return std::string(run && *run ? run : "/tmp") + "/ddt-event-" + hex;
}
}  // namespace
namespace {
bool EventSet(const EventObj* e) { return ::access((e->base + ".sig").c_str(), F_OK) == 0; }
}  // namespace
HANDLE CreateEventW(void*, BOOL, BOOL initial, LPCWSTR name) {
    auto* e = new EventObj();
    e->base = EventBase(name && *name ? name : L"unnamed");
    const int fd = ::open((e->base + ".ev").c_str(), O_WRONLY | O_CREAT | O_CLOEXEC, 0666);
    if (fd < 0) { Fail(errno); delete e; return nullptr; }
    ::close(fd);
    ::unlink((e->base + ".sig").c_str());
    if (initial) SetEvent(e);
    return e;
}
HANDLE OpenEventW(DWORD, BOOL, LPCWSTR name) {
    const std::string base = EventBase(name);
    if (::access((base + ".ev").c_str(), F_OK) != 0) { g_last_error = ERROR_FILE_NOT_FOUND; return nullptr; }
    auto* e = new EventObj();
    e->base = base;
    return e;
}
BOOL SetEvent(HANDLE h) {
    Obj* o = AsObj(h);
    if (!o || o->kind != Kind::event) return FALSE;
    const int fd = ::open((static_cast<EventObj*>(o)->base + ".sig").c_str(), O_WRONLY | O_CREAT | O_CLOEXEC, 0666);
    if (fd < 0) return Fail(errno);
    ::close(fd);
    return TRUE;
}
BOOL ResetEvent(HANDLE h) {
    Obj* o = AsObj(h);
    if (!o || o->kind != Kind::event) return FALSE;
    ::unlink((static_cast<EventObj*>(o)->base + ".sig").c_str());
    return TRUE;
}
DWORD WaitForMultipleObjects(DWORD count, const HANDLE* handles, BOOL, DWORD ms) {
    const ULONGLONG start = GetTickCount64();
    for (;;) {
        for (DWORD i = 0; i < count; ++i)
            if (WaitForSingleObject(handles[i], 0) == WAIT_OBJECT_0) return WAIT_OBJECT_0 + i;
        if (ms != INFINITE && GetTickCount64() - start >= ms) return WAIT_TIMEOUT;
        Sleep(20);
    }
}
BOOL GetExitCodeProcess(HANDLE h, LPDWORD code) {
    Obj* o = AsObj(h);
    if (!o || o->kind != Kind::process) return FALSE;
    auto* p = static_cast<ProcessObj*>(o);
    if (p->child && ReapChild(p)) {
        *code = p->exit_code;
        return TRUE;
    }
    *code = 259;   // STILL_ACTIVE
    return TRUE;
}
void ExitProcess(UINT code) { ::_exit(static_cast<int>(code)); }
HANDLE OpenProcess(DWORD, BOOL, DWORD pid) {
    if (::kill(static_cast<pid_t>(pid), 0) != 0 && errno != EPERM) { Fail(errno); return nullptr; }
    auto* p = new ProcessObj();
    p->pid = static_cast<pid_t>(pid);
    return p;
}
BOOL TerminateProcess(HANDLE h, UINT) {
    Obj* o = AsObj(h);
    if (!o || o->kind != Kind::process) return FALSE;
    return ::kill(static_cast<ProcessObj*>(o)->pid, SIGTERM) == 0 ? TRUE : Fail(errno);
}
BOOL CreateProcessW(LPCWSTR app, LPWSTR cmd, void*, void*, BOOL, DWORD flags, void*, LPCWSTR dir, STARTUPINFOW*, PROCESS_INFORMATION* pi) {
    std::vector<std::string> args;
    if (cmd && *cmd) {   // split like the Windows command line: spaces separate, double quotes group
        const std::string line = Narrow(cmd);
        std::string cur;
        bool quoted = false, any = false;
        for (char c : line) {
            if (c == '"') { quoted = !quoted; any = true; }
            else if (c == ' ' && !quoted) { if (any || !cur.empty()) args.push_back(cur); cur.clear(); any = false; }
            else cur += c;
        }
        if (any || !cur.empty()) args.push_back(cur);
    }
    std::string program = app && *app ? ToUnix(app) : (args.empty() ? std::string() : args[0]);
    if (program.empty()) { g_last_error = ERROR_FILE_NOT_FOUND; return FALSE; }
    if (args.empty()) args.push_back(program);
    std::vector<char*> argv;
    for (std::string& a : args) argv.push_back(a.data());
    argv.push_back(nullptr);
    const std::string cwd = dir && *dir ? ToUnix(dir) : std::string();
    const bool has_slash = program.find('/') != std::string::npos;
    if (has_slash) {
        // A file that an update or the install copied in has no execute bit (a zip entry becomes a plain file): the program
        // the launcher itself starts gets it. A missing or unusable program fails here, like CreateProcess does.
        struct stat st {};
        if (::stat(program.c_str(), &st) != 0) return Fail(errno);
        if (S_ISREG(st.st_mode) && !(st.st_mode & S_IXUSR)) ::chmod(program.c_str(), st.st_mode | S_IXUSR | S_IXGRP | S_IXOTH);
        if (::access(program.c_str(), X_OK) != 0) return Fail(errno);
    }
    const pid_t pid = ::fork();
    if (pid < 0) return Fail(errno);
    if (pid == 0) {
        if (flags & (DETACHED_PROCESS | CREATE_NEW_PROCESS_GROUP)) ::setsid();
        if (!cwd.empty() && ::chdir(cwd.c_str()) != 0) _exit(127);
        if (has_slash) ::execv(program.c_str(), argv.data());
        else ::execvp(program.c_str(), argv.data());
        _exit(127);
    }
    auto* p = new ProcessObj();
    p->pid = pid;
    p->child = true;
    if (pi) {
        *pi = PROCESS_INFORMATION{};
        pi->hProcess = p;
        pi->dwProcessId = static_cast<DWORD>(pid);
    }
    return TRUE;
}

// ---- BCrypt ---------------------------------------------------------------------------------------------------------
NTSTATUS BCryptOpenAlgorithmProvider(BCRYPT_ALG_HANDLE* alg, LPCWSTR id, LPCWSTR, ULONG) {
    *alg = new HashAlg{id && std::wcscmp(id, BCRYPT_MD5_ALGORITHM) == 0};
    return 0;
}
NTSTATUS BCryptCloseAlgorithmProvider(BCRYPT_ALG_HANDLE alg, ULONG) {
    delete static_cast<HashAlg*>(alg);
    return 0;
}
NTSTATUS BCryptCreateHash(BCRYPT_ALG_HANDLE alg, BCRYPT_HASH_HANDLE* h, PUCHAR, ULONG, PUCHAR, ULONG, ULONG) {
    auto* o = new HashObj();
    o->md5 = static_cast<HashAlg*>(alg)->md5;
    *h = o;
    return 0;
}
NTSTATUS BCryptHashData(BCRYPT_HASH_HANDLE h, PUCHAR data, ULONG n, ULONG) {
    auto* o = static_cast<HashObj*>(h);
    if (o->md5) o->m.Update(data, n);
    else o->sha.Update(data, n);
    return 0;
}
NTSTATUS BCryptFinishHash(BCRYPT_HASH_HANDLE h, PUCHAR out, ULONG, ULONG) {
    auto* o = static_cast<HashObj*>(h);
    if (o->md5) o->m.Finish(out);
    else o->sha.Finish(out);
    return 0;
}
NTSTATUS BCryptDestroyHash(BCRYPT_HASH_HANDLE h) {
    delete static_cast<HashObj*>(h);
    return 0;
}
NTSTATUS BCryptGenRandom(BCRYPT_ALG_HANDLE, PUCHAR buf, ULONG n, ULONG) {
    ULONG got = 0;
    while (got < n) {
        const ssize_t r = ::getrandom(buf + got, n - got, 0);
        if (r <= 0) return -1;
        got += static_cast<ULONG>(r);
    }
    return 0;
}

// ---- WinHttp over curl ------------------------------------------------------------------------------------------------
// The whole GET runs inside WinHttpSendRequest (curl follows redirects); the response is then read from a temp file.
BOOL WinHttpCrackUrl(LPCWSTR url, DWORD n, DWORD, URL_COMPONENTS* c) {
    std::wstring u(url, n ? n : std::wcslen(url));
    const std::size_t scheme_end = u.find(L"://");
    if (scheme_end == std::wstring::npos) return FALSE;
    const std::wstring scheme = u.substr(0, scheme_end);
    c->nScheme = scheme == L"https" ? INTERNET_SCHEME_HTTPS : INTERNET_SCHEME_HTTP;
    if (scheme != L"https" && scheme != L"http") return FALSE;
    const std::size_t host_at = scheme_end + 3;
    std::size_t path_at = u.find(L'/', host_at);
    if (path_at == std::wstring::npos) path_at = u.size();
    std::size_t host_end = path_at;
    c->nPort = c->nScheme == INTERNET_SCHEME_HTTPS ? 443 : 80;
    const std::size_t colon = u.find(L':', host_at);
    if (colon != std::wstring::npos && colon < path_at) {
        host_end = colon;
        c->nPort = static_cast<INTERNET_PORT>(std::wcstoul(u.c_str() + colon + 1, nullptr, 10));
    }
    auto* base = const_cast<wchar_t*>(url);
    c->lpszScheme = base;
    c->dwSchemeLength = static_cast<DWORD>(scheme_end);
    c->lpszHostName = base + host_at;
    c->dwHostNameLength = static_cast<DWORD>(host_end - host_at);
    std::size_t extra_at = u.find_first_of(L"?#", path_at);
    if (extra_at == std::wstring::npos) extra_at = u.size();
    c->lpszUrlPath = base + path_at;
    c->dwUrlPathLength = static_cast<DWORD>(extra_at - path_at);
    c->lpszExtraInfo = base + extra_at;
    c->dwExtraInfoLength = static_cast<DWORD>(u.size() - extra_at);
    return TRUE;
}
HINTERNET WinHttpOpen(LPCWSTR, DWORD, LPCWSTR, LPCWSTR, DWORD) { return new HttpSession(); }
BOOL WinHttpSetTimeouts(HINTERNET, int, int, int, int) { return TRUE; }
HINTERNET WinHttpConnect(HINTERNET, LPCWSTR host, INTERNET_PORT port, DWORD) {
    auto* c = new HttpConnect();
    c->host = Narrow(host);
    c->port = port;
    return c;
}
HINTERNET WinHttpOpenRequest(HINTERNET connect, LPCWSTR, LPCWSTR path, LPCWSTR, LPCWSTR, LPCWSTR*, DWORD flags) {
    Obj* o = AsObj(connect);
    if (!o || o->kind != Kind::http_connect) return nullptr;
    auto* c = static_cast<HttpConnect*>(o);
    auto* r = new HttpRequest();
    r->host = c->host;
    r->port = c->port;
    r->path = Narrow(path);
    r->secure = (flags & WINHTTP_FLAG_SECURE) != 0;
    return r;
}
BOOL WinHttpSetOption(HINTERNET, DWORD, LPVOID, DWORD) { return TRUE; }
BOOL WinHttpSendRequest(HINTERNET req, LPCWSTR headers, DWORD headers_n, LPVOID, DWORD, DWORD, std::uintptr_t) {
    Obj* o = AsObj(req);
    if (!o || o->kind != Kind::http_request) return FALSE;
    auto* r = static_cast<HttpRequest*>(o);
    const std::string head_file = TempFile("hdr"), body_file = TempFile("body");
    if (head_file.empty() || body_file.empty()) { g_last_error = 12007; return FALSE; }
    r->body = body_file;
    std::vector<std::string> args = {"curl", "-sS", "-L", "--max-redirs", "5", "--connect-timeout", "10", "--speed-limit", "1000",
                                     "--speed-time", "30", "-D", head_file, "-o", body_file};
    if (headers && headers_n) {   // "Name: value\r\nName: value\r\n"
        const std::string h = Narrow(headers, headers_n);
        std::size_t i = 0;
        while (i < h.size()) {
            std::size_t j = h.find("\r\n", i);
            if (j == std::string::npos) j = h.size();
            if (j > i) { args.push_back("-H"); args.push_back(h.substr(i, j - i)); }
            i = j + 2;
        }
    }
    const bool default_port = (r->secure && r->port == 443) || (!r->secure && r->port == 80);
    args.push_back(std::string(r->secure ? "https://" : "http://") + r->host + (default_port ? "" : ":" + std::to_string(r->port)) + r->path);
    std::vector<char*> argv;
    for (std::string& a : args) argv.push_back(a.data());
    argv.push_back(nullptr);
    const pid_t pid = ::fork();
    if (pid < 0) { ::unlink(head_file.c_str()); g_last_error = 12007; return FALSE; }
    if (pid == 0) {
        const int null = ::open("/dev/null", O_RDWR);
        if (null >= 0) { ::dup2(null, 0); ::dup2(null, 1); }
        ::execvp("curl", argv.data());
        _exit(127);
    }
    int status = 0;
    ::waitpid(pid, &status, 0);
    // The last header block (after any redirects) holds the final status.
    std::string block;
    if (FILE* f = std::fopen(head_file.c_str(), "r")) {
        char line[4096];
        while (std::fgets(line, sizeof line, f)) {
            if (std::strncmp(line, "HTTP/", 5) == 0) block.clear();
            block += line;
        }
        std::fclose(f);
    }
    ::unlink(head_file.c_str());
    if (!WIFEXITED(status) || WEXITSTATUS(status) != 0 || block.size() < 12) { g_last_error = 12029; return FALSE; }   // cannot connect
    r->status = std::strtol(block.c_str() + block.find(' ') + 1, nullptr, 10);
    std::size_t i = 0;
    while (i < block.size()) {
        std::size_t j = block.find('\n', i);
        if (j == std::string::npos) j = block.size();
        std::string line = block.substr(i, j - i);
        while (!line.empty() && (line.back() == '\r' || line.back() == '\n')) line.pop_back();
        std::string lower = line;
        std::transform(lower.begin(), lower.end(), lower.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
        if (lower.rfind("content-length:", 0) == 0) r->length = std::strtoll(line.c_str() + 15, nullptr, 10);
        if (lower.rfind("location:", 0) == 0) {
            r->location = line.substr(9);
            while (!r->location.empty() && r->location.front() == ' ') r->location.erase(0, 1);
        }
        i = j + 1;
    }
    r->fd = ::open(body_file.c_str(), O_RDONLY | O_CLOEXEC);
    return r->fd >= 0 ? TRUE : FALSE;
}
BOOL WinHttpReceiveResponse(HINTERNET, LPVOID) { return TRUE; }
BOOL WinHttpQueryHeaders(HINTERNET req, DWORD level, LPCWSTR, LPVOID buf, LPDWORD buf_n, LPDWORD) {
    Obj* o = AsObj(req);
    if (!o || o->kind != Kind::http_request) return FALSE;
    auto* r = static_cast<HttpRequest*>(o);
    const bool number = (level & WINHTTP_QUERY_FLAG_NUMBER) != 0;
    const DWORD what = level & ~WINHTTP_QUERY_FLAG_NUMBER;
    if (number) {
        const long long v = what == WINHTTP_QUERY_STATUS_CODE ? r->status : r->length;
        if (what == WINHTTP_QUERY_CONTENT_LENGTH && v < 0) { g_last_error = 12150; return FALSE; }   // header not found
        if (!buf || !buf_n || *buf_n < sizeof(DWORD)) { g_last_error = ERROR_INSUFFICIENT_BUFFER; return FALSE; }
        *static_cast<DWORD*>(buf) = static_cast<DWORD>(v);
        *buf_n = sizeof(DWORD);
        return TRUE;
    }
    if (what == WINHTTP_QUERY_LOCATION) {
        if (r->location.empty()) { g_last_error = 12150; return FALSE; }
        const std::wstring w = Widen(r->location.data(), r->location.size());
        const DWORD need = static_cast<DWORD>((w.size() + 1) * sizeof(wchar_t));
        if (!buf || !buf_n || *buf_n < need) { if (buf_n) *buf_n = need; g_last_error = ERROR_INSUFFICIENT_BUFFER; return FALSE; }
        std::wmemcpy(static_cast<wchar_t*>(buf), w.c_str(), w.size() + 1);
        *buf_n = need - static_cast<DWORD>(sizeof(wchar_t));
        return TRUE;
    }
    g_last_error = 12150;
    return FALSE;
}
BOOL WinHttpReadData(HINTERNET req, LPVOID buf, DWORD n, LPDWORD done) {
    Obj* o = AsObj(req);
    if (!o || o->kind != Kind::http_request) return FALSE;
    auto* r = static_cast<HttpRequest*>(o);
    if (r->fd < 0) { if (done) *done = 0; return TRUE; }
    const ssize_t got = ::read(r->fd, buf, n);
    if (got < 0) { Fail(errno); return FALSE; }
    if (done) *done = static_cast<DWORD>(got);
    return TRUE;
}
BOOL WinHttpCloseHandle(HINTERNET h) { return CloseHandle(h); }
