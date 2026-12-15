// SPDX-License-Identifier: GPL-3.0-or-later
// Joint Operations launcher, native Linux build: the small part of the Win32 API the launcher core uses, written on top of
// POSIX. It is only on the include path of the Linux build; the Windows build uses the real <windows.h>.
//
// Paths: the core already understands Wine paths ("Z:\home\me\game"). On Linux a path in that form is mapped to the real
// one at the operating-system boundary: the drive letter is dropped and every backslash becomes a slash, so
// "Z:\home\me\game" is "/home/me/game". Names the core hands to Win32 calls therefore work unchanged.
#pragma once
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <cwchar>
#include <string>

#include "msvc_names.h"
#define WINAPI
#define CALLBACK
#define TRUE 1
#define FALSE 0
#ifndef MAX_PATH
#define MAX_PATH 260
#endif

using BYTE = std::uint8_t;
using WORD = std::uint16_t;
using DWORD = std::uint32_t;
using ULONG = std::uint32_t;
using UINT = std::uint32_t;
using LONG = std::int32_t;
using BOOL = std::int32_t;
using LONGLONG = std::int64_t;
using ULONGLONG = std::uint64_t;
using NTSTATUS = std::int32_t;
using HANDLE = void*;
using HINTERNET = void*;
using HKEY = void*;
using LPVOID = void*;
using LPCVOID = const void*;
using LPWSTR = wchar_t*;
using LPCWSTR = const wchar_t*;
using LPDWORD = DWORD*;
using PUCHAR = unsigned char*;
using INTERNET_PORT = std::uint16_t;
using LANGID = WORD;

#define INVALID_HANDLE_VALUE (reinterpret_cast<HANDLE>(static_cast<std::intptr_t>(-1)))
#define INVALID_FILE_ATTRIBUTES (static_cast<DWORD>(-1))
#define INFINITE 0xFFFFFFFFu

union LARGE_INTEGER {
    struct {
        DWORD LowPart;
        LONG HighPart;
    };
    LONGLONG QuadPart;
};
union ULARGE_INTEGER {
    struct {
        DWORD LowPart;
        DWORD HighPart;
    };
    ULONGLONG QuadPart;
};
struct FILETIME {
    DWORD dwLowDateTime;
    DWORD dwHighDateTime;
};
struct OVERLAPPED {
    std::uintptr_t Internal;
    std::uintptr_t InternalHigh;
    DWORD Offset;
    DWORD OffsetHigh;
    HANDLE hEvent;
};
struct BY_HANDLE_FILE_INFORMATION {
    DWORD dwFileAttributes;
    FILETIME ftCreationTime, ftLastAccessTime, ftLastWriteTime;
    DWORD dwVolumeSerialNumber, nFileSizeHigh, nFileSizeLow, nNumberOfLinks, nFileIndexHigh, nFileIndexLow;
};
struct WIN32_FILE_ATTRIBUTE_DATA {
    DWORD dwFileAttributes;
    FILETIME ftCreationTime, ftLastAccessTime, ftLastWriteTime;
    DWORD nFileSizeHigh, nFileSizeLow;
};
struct WIN32_FIND_DATAW {
    DWORD dwFileAttributes;
    FILETIME ftCreationTime, ftLastAccessTime, ftLastWriteTime;
    DWORD nFileSizeHigh, nFileSizeLow, dwReserved0, dwReserved1;
    wchar_t cFileName[MAX_PATH];
    wchar_t cAlternateFileName[14];
};
struct FILE_BASIC_INFO {
    LARGE_INTEGER CreationTime, LastAccessTime, LastWriteTime, ChangeTime;
    DWORD FileAttributes;
};
struct STARTUPINFOW {
    DWORD cb;
    LPWSTR lpReserved, lpDesktop, lpTitle;
    DWORD dwX, dwY, dwXSize, dwYSize, dwXCountChars, dwYCountChars, dwFillAttribute, dwFlags;
    WORD wShowWindow, cbReserved2;
    BYTE* lpReserved2;
    HANDLE hStdInput, hStdOutput, hStdError;
};
struct PROCESS_INFORMATION {
    HANDLE hProcess, hThread;
    DWORD dwProcessId, dwThreadId;
};
struct GUID {
    DWORD Data1;
    WORD Data2, Data3;
    BYTE Data4[8];
};

// File access, sharing, creation and attribute constants.
constexpr DWORD GENERIC_READ = 0x80000000u, GENERIC_WRITE = 0x40000000u, SYNCHRONIZE = 0x00100000u;
constexpr DWORD FILE_READ_ATTRIBUTES = 0x80, FILE_APPEND_DATA = 0x4;
constexpr DWORD FILE_SHARE_READ = 1, FILE_SHARE_WRITE = 2, FILE_SHARE_DELETE = 4;
constexpr DWORD CREATE_NEW = 1, CREATE_ALWAYS = 2, OPEN_EXISTING = 3, OPEN_ALWAYS = 4;
constexpr DWORD FILE_ATTRIBUTE_READONLY = 0x1, FILE_ATTRIBUTE_DIRECTORY = 0x10, FILE_ATTRIBUTE_NORMAL = 0x80,
                FILE_ATTRIBUTE_REPARSE_POINT = 0x400;
constexpr DWORD FILE_FLAG_BACKUP_SEMANTICS = 0x02000000, FILE_FLAG_SEQUENTIAL_SCAN = 0x08000000,
                FILE_FLAG_RANDOM_ACCESS = 0x10000000;
constexpr DWORD FILE_BEGIN = 0, FILE_CURRENT = 1, FILE_END = 2;
constexpr DWORD MOVEFILE_REPLACE_EXISTING = 1, MOVEFILE_COPY_ALLOWED = 2, MOVEFILE_DELAY_UNTIL_REBOOT = 4,
                MOVEFILE_WRITE_THROUGH = 8;
constexpr int FileBasicInfo = 0;
constexpr int GetFileExInfoStandard = 0, FindExInfoStandard = 0, FindExInfoBasic = 1, FindExSearchNameMatch = 0;
constexpr DWORD FIND_FIRST_EX_LARGE_FETCH = 2;

// Errors.
constexpr DWORD ERROR_FILE_NOT_FOUND = 2, ERROR_PATH_NOT_FOUND = 3, ERROR_ACCESS_DENIED = 5, ERROR_SHARING_VIOLATION = 32,
                ERROR_LOCK_VIOLATION = 33, ERROR_FILE_EXISTS = 80, ERROR_INSUFFICIENT_BUFFER = 122,
                ERROR_ALREADY_EXISTS = 183;
constexpr DWORD WAIT_OBJECT_0 = 0, WAIT_ABANDONED = 0x80, WAIT_TIMEOUT = 0x102, WAIT_FAILED = 0xFFFFFFFFu;
constexpr DWORD PROCESS_TERMINATE = 1, EVENT_MODIFY_STATE = 2;
constexpr DWORD CP_UTF8 = 65001;
constexpr DWORD CSTR_LESS_THAN = 1, CSTR_EQUAL = 2, CSTR_GREATER_THAN = 3;
constexpr DWORD LCMAP_UPPERCASE = 0x200;
constexpr DWORD FORMAT_MESSAGE_ALLOCATE_BUFFER = 0x100, FORMAT_MESSAGE_IGNORE_INSERTS = 0x200, FORMAT_MESSAGE_FROM_SYSTEM = 0x1000;
#define LOCALE_NAME_INVARIANT L""
#define LANG_ENGLISH 0x09
#define SUBLANG_DEFAULT 0x01
#define MAKELANGID(p, s) (static_cast<WORD>((static_cast<WORD>(s) << 10) | static_cast<WORD>(p)))

extern "C++" {
// Files.
HANDLE CreateFileW(LPCWSTR path, DWORD access, DWORD share, void* security, DWORD disposition, DWORD flags, HANDLE templ);
BOOL ReadFile(HANDLE h, LPVOID buf, DWORD n, LPDWORD done, OVERLAPPED* at);
BOOL WriteFile(HANDLE h, LPCVOID buf, DWORD n, LPDWORD done, OVERLAPPED* at);
BOOL FlushFileBuffers(HANDLE h);
BOOL CloseHandle(HANDLE h);
BOOL GetFileSizeEx(HANDLE h, LARGE_INTEGER* size);
BOOL SetFilePointerEx(HANDLE h, LARGE_INTEGER distance, LARGE_INTEGER* now, DWORD method);
BOOL SetEndOfFile(HANDLE h);
BOOL GetFileInformationByHandle(HANDLE h, BY_HANDLE_FILE_INFORMATION* info);
BOOL SetFileInformationByHandle(HANDLE h, int cls, void* info, DWORD size);
DWORD GetFileAttributesW(LPCWSTR path);
BOOL GetFileAttributesExW(LPCWSTR path, int level, void* data);
BOOL SetFileAttributesW(LPCWSTR path, DWORD attributes);
BOOL CreateDirectoryW(LPCWSTR path, void* security);
BOOL RemoveDirectoryW(LPCWSTR path);
BOOL DeleteFileW(LPCWSTR path);
BOOL MoveFileExW(LPCWSTR from, LPCWSTR to, DWORD flags);
BOOL CopyFileW(LPCWSTR from, LPCWSTR to, BOOL fail_if_exists);
DWORD GetFullPathNameW(LPCWSTR path, DWORD size, LPWSTR out, LPWSTR* file_part);
HANDLE FindFirstFileW(LPCWSTR pattern, WIN32_FIND_DATAW* data);
HANDLE FindFirstFileExW(LPCWSTR pattern, int info_level, void* data, int search_op, void* filter, DWORD flags);
BOOL FindNextFileW(HANDLE h, WIN32_FIND_DATAW* data);
BOOL FindClose(HANDLE h);

// Errors, text, clock, process, mutex.
DWORD GetLastError();
void SetLastError(DWORD e);
DWORD FormatMessageW(DWORD flags, LPCVOID source, DWORD id, DWORD lang, LPWSTR buf, DWORD size, void* args);
HANDLE LocalFree(HANDLE h);
int MultiByteToWideChar(UINT cp, DWORD flags, const char* src, int n, wchar_t* dst, int dst_n);
int WideCharToMultiByte(UINT cp, DWORD flags, const wchar_t* src, int n, char* dst, int dst_n, const char* def, BOOL* used_def);
int CompareStringOrdinal(LPCWSTR a, int na, LPCWSTR b, int nb, BOOL ignore_case);
int LCMapStringEx(LPCWSTR locale, DWORD flags, LPCWSTR src, int n, LPWSTR dst, int dst_n, void* version, void* reserved, LPVOID param);
void Sleep(DWORD ms);
ULONGLONG GetTickCount64();
BOOL QueryPerformanceCounter(LARGE_INTEGER* v);
BOOL QueryPerformanceFrequency(LARGE_INTEGER* v);
void GetSystemTimeAsFileTime(FILETIME* ft);
DWORD GetCurrentProcessId();
DWORD GetModuleFileNameW(HANDLE module, LPWSTR out, DWORD size);
UINT GetWindowsDirectoryW(LPWSTR out, UINT size);
HANDLE CreateMutexW(void* security, BOOL initial_owner, LPCWSTR name);
BOOL ReleaseMutex(HANDLE h);
DWORD WaitForSingleObject(HANDLE h, DWORD ms);
HANDLE OpenEventW(DWORD access, BOOL inherit, LPCWSTR name);
BOOL SetEvent(HANDLE h);
HANDLE CreateEventW(void* security, BOOL manual_reset, BOOL initial, LPCWSTR name);
BOOL ResetEvent(HANDLE h);
DWORD WaitForMultipleObjects(DWORD count, const HANDLE* handles, BOOL wait_all, DWORD ms);
BOOL GetExitCodeProcess(HANDLE h, LPDWORD code);
[[noreturn]] void ExitProcess(UINT code);
BOOL GetFileInformationByHandleEx(HANDLE h, int cls, void* info, DWORD size);
HANDLE OpenProcess(DWORD access, BOOL inherit, DWORD pid);
BOOL TerminateProcess(HANDLE h, UINT code);
BOOL CreateProcessW(LPCWSTR app, LPWSTR cmd, void* pa, void* ta, BOOL inherit, DWORD flags, void* env, LPCWSTR dir,
                    STARTUPINFOW* si, PROCESS_INFORMATION* pi);
}  // extern "C++"
constexpr DWORD CREATE_NEW_PROCESS_GROUP = 0x200, CREATE_NO_WINDOW = 0x08000000, CREATE_BREAKAWAY_FROM_JOB = 0x01000000,
                DETACHED_PROCESS = 8, STARTF_USESHOWWINDOW = 1;
constexpr WORD SW_HIDE = 0;

// FILETIME helpers used by the core.
inline ULONGLONG FileTimeToU64(const FILETIME& f) { return (static_cast<ULONGLONG>(f.dwHighDateTime) << 32) | f.dwLowDateTime; }

// BCrypt: SHA-256, MD5 and random bytes.
using BCRYPT_ALG_HANDLE = void*;
using BCRYPT_HASH_HANDLE = void*;
#define BCRYPT_SHA256_ALGORITHM L"SHA256"
#define BCRYPT_MD5_ALGORITHM L"MD5"
#define BCRYPT_SUCCESS(s) (static_cast<NTSTATUS>(s) >= 0)
constexpr ULONG BCRYPT_USE_SYSTEM_PREFERRED_RNG = 2;
extern "C++" {
NTSTATUS BCryptOpenAlgorithmProvider(BCRYPT_ALG_HANDLE* alg, LPCWSTR id, LPCWSTR impl, ULONG flags);
NTSTATUS BCryptCloseAlgorithmProvider(BCRYPT_ALG_HANDLE alg, ULONG flags);
NTSTATUS BCryptCreateHash(BCRYPT_ALG_HANDLE alg, BCRYPT_HASH_HANDLE* h, PUCHAR object, ULONG object_n, PUCHAR secret, ULONG secret_n, ULONG flags);
NTSTATUS BCryptHashData(BCRYPT_HASH_HANDLE h, PUCHAR data, ULONG n, ULONG flags);
NTSTATUS BCryptFinishHash(BCRYPT_HASH_HANDLE h, PUCHAR out, ULONG n, ULONG flags);
NTSTATUS BCryptDestroyHash(BCRYPT_HASH_HANDLE h);
NTSTATUS BCryptGenRandom(BCRYPT_ALG_HANDLE alg, PUCHAR buf, ULONG n, ULONG flags);
}

// WinHttp: a GET over the system's curl program (see win32_shim.cpp).
constexpr INTERNET_PORT INTERNET_DEFAULT_HTTPS_PORT = 443;
constexpr int INTERNET_SCHEME_HTTP = 1, INTERNET_SCHEME_HTTPS = 2;
constexpr DWORD WINHTTP_ACCESS_TYPE_DEFAULT_PROXY = 0, WINHTTP_FLAG_SECURE = 0x00800000, WINHTTP_OPTION_REDIRECT_POLICY = 88,
                WINHTTP_OPTION_REDIRECT_POLICY_ALWAYS = 2, WINHTTP_QUERY_STATUS_CODE = 19, WINHTTP_QUERY_LOCATION = 33,
                WINHTTP_QUERY_CONTENT_LENGTH = 5, WINHTTP_QUERY_FLAG_NUMBER = 0x20000000;
#define WINHTTP_NO_PROXY_NAME nullptr
#define WINHTTP_NO_PROXY_BYPASS nullptr
#define WINHTTP_NO_REFERER nullptr
#define WINHTTP_DEFAULT_ACCEPT_TYPES nullptr
#define WINHTTP_NO_REQUEST_DATA nullptr
#define WINHTTP_NO_HEADER_INDEX nullptr
#define WINHTTP_HEADER_NAME_BY_INDEX nullptr
struct URL_COMPONENTS {
    DWORD dwStructSize;
    LPWSTR lpszScheme;
    DWORD dwSchemeLength;
    int nScheme;
    LPWSTR lpszHostName;
    DWORD dwHostNameLength;
    INTERNET_PORT nPort;
    LPWSTR lpszUserName;
    DWORD dwUserNameLength;
    LPWSTR lpszPassword;
    DWORD dwPasswordLength;
    LPWSTR lpszUrlPath;
    DWORD dwUrlPathLength;
    LPWSTR lpszExtraInfo;
    DWORD dwExtraInfoLength;
};
extern "C++" {
BOOL WinHttpCrackUrl(LPCWSTR url, DWORD n, DWORD flags, URL_COMPONENTS* c);
HINTERNET WinHttpOpen(LPCWSTR agent, DWORD access, LPCWSTR proxy, LPCWSTR bypass, DWORD flags);
BOOL WinHttpSetTimeouts(HINTERNET h, int resolve, int connect, int send, int receive);
HINTERNET WinHttpConnect(HINTERNET session, LPCWSTR host, INTERNET_PORT port, DWORD reserved);
HINTERNET WinHttpOpenRequest(HINTERNET connect, LPCWSTR verb, LPCWSTR path, LPCWSTR version, LPCWSTR referer, LPCWSTR* accept, DWORD flags);
BOOL WinHttpSetOption(HINTERNET h, DWORD option, LPVOID buf, DWORD n);
BOOL WinHttpSendRequest(HINTERNET req, LPCWSTR headers, DWORD headers_n, LPVOID optional, DWORD optional_n, DWORD total_n, std::uintptr_t context);
BOOL WinHttpReceiveResponse(HINTERNET req, LPVOID reserved);
BOOL WinHttpQueryHeaders(HINTERNET req, DWORD level, LPCWSTR name, LPVOID buf, LPDWORD buf_n, LPDWORD index);
BOOL WinHttpReadData(HINTERNET req, LPVOID buf, DWORD n, LPDWORD done);
BOOL WinHttpCloseHandle(HINTERNET h);
}
