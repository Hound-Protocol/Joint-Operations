// SPDX-License-Identifier: GPL-3.0-only WITH LicenseRef-JO-Steamworks-MGSV-exception
// Copyright (C) 2026 Hound Protocol and contributors
// A small stand-in for the parts of windows.h that jo_probe71.h and jo_rhythm.h use, so the host test can run on Linux where Wine is
// not available. ReadProcessMemory reads /proc/self/mem (an unreadable page fails instead of crashing, like on Windows), and
// VirtualQuery is built from /proc/self/maps. Only for test/p71_test.cpp.
#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cwchar>
#include <ctime>
#include <string>
#include <vector>
#include <pthread.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/mman.h>
#define WINAPI
#define CDECL
typedef uint32_t DWORD; typedef int32_t LONG; typedef int64_t LONG64; typedef uint64_t ULONGLONG; typedef uint8_t BYTE; typedef uint16_t WORD; typedef int BOOL; typedef unsigned UINT; typedef size_t SIZE_T;
typedef void *HANDLE, *LPVOID, *HMODULE, *HWND; typedef const void *LPCVOID; typedef const wchar_t *LPCWSTR; typedef DWORD (*LPTHREAD_START_ROUTINE)(LPVOID);
struct LARGE_INTEGER { long long QuadPart; };
#define MAX_PATH 260
#define TRUE 1
#define FALSE 0
enum { MEM_COMMIT = 0x1000, MEM_RESERVE = 0x2000, MEM_FREE = 0x10000, MEM_PRIVATE = 0x20000, MEM_MAPPED = 0x40000, MEM_IMAGE = 0x1000000 };
enum { PAGE_NOACCESS = 1, PAGE_READONLY = 2, PAGE_READWRITE = 4, PAGE_WRITECOPY = 8, PAGE_EXECUTE = 0x10, PAGE_EXECUTE_READ = 0x20, PAGE_EXECUTE_READWRITE = 0x40, PAGE_EXECUTE_WRITECOPY = 0x80, PAGE_GUARD = 0x100, PAGE_NOCACHE = 0x200, PAGE_WRITECOMBINE = 0x400 };
enum { THREAD_PRIORITY_BELOW_NORMAL = -1, THREAD_PRIORITY_ABOVE_NORMAL = 1 };
enum { IMAGE_SCN_MEM_EXECUTE = 0x20000000, IMAGE_SCN_MEM_READ = 0x40000000, IMAGE_SCN_MEM_WRITE = 0x80000000u };
enum { VK_CONTROL = 0x11, VK_MENU = 0x12 };
struct MEMORY_BASIC_INFORMATION { void *BaseAddress; void *AllocationBase; DWORD AllocationProtect; SIZE_T RegionSize; DWORD State, Protect, Type; };
struct IMAGE_SECTION_HEADER { char Name[8]; union { DWORD PhysicalAddress, VirtualSize; } Misc; DWORD VirtualAddress, SizeOfRawData, Characteristics; };
struct IMAGE_FILE_HEADER { WORD NumberOfSections; };
struct IMAGE_OPTIONAL_HEADER64 { DWORD SizeOfImage; };
struct IMAGE_NT_HEADERS64 { IMAGE_FILE_HEADER FileHeader; IMAGE_OPTIONAL_HEADER64 OptionalHeader; IMAGE_SECTION_HEADER Sections[8]; };
#define IMAGE_FIRST_SECTION(nt) ((nt)->Sections)

static inline ULONGLONG GetTickCount64() { timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return (ULONGLONG)t.tv_sec * 1000 + t.tv_nsec / 1000000; }
static inline void Sleep(DWORD ms) { usleep(ms * 1000); }
static inline int QueryPerformanceCounter(LARGE_INTEGER *q) { timespec t; clock_gettime(CLOCK_MONOTONIC, &t); q->QuadPart = (long long)t.tv_sec * 1000000000LL + t.tv_nsec; return 1; }
static inline int QueryPerformanceFrequency(LARGE_INTEGER *q) { q->QuadPart = 1000000000LL; return 1; }
static inline void timeBeginPeriod(UINT) {} static inline void timeEndPeriod(UINT) {}
struct ShimThread { pthread_t t; LPTHREAD_START_ROUTINE fn; LPVOID arg; };
static void *shimMain(void *p) { ShimThread *s = (ShimThread *)p; s->fn(s->arg); return nullptr; }
static inline HANDLE CreateThread(void *, SIZE_T, LPTHREAD_START_ROUTINE fn, LPVOID arg, DWORD, DWORD *) { ShimThread *s = new ShimThread{ {}, fn, arg }; pthread_create(&s->t, nullptr, shimMain, s); return s; }
static inline DWORD WaitForSingleObject(HANDLE h, DWORD ms) { ShimThread *s = (ShimThread *)h; if (!s) return 0; if (ms == 0) return 0x102; (void)ms; pthread_join(s->t, nullptr); s->fn = nullptr; return 0; }
static inline int CloseHandle(HANDLE h) { (void)h; return 1; }
static inline HANDLE GetCurrentThread() { return nullptr; } static inline int SetThreadPriority(HANDLE, int) { return 1; }
static inline HANDLE GetCurrentProcess() { return (HANDLE)-1; }
static inline short GetAsyncKeyState(int) { return 0; }
static inline UINT GetPrivateProfileIntW(const wchar_t *, const wchar_t *, int def, const wchar_t *) { return (UINT)def; }
static inline LONG InterlockedExchange(volatile LONG *p, LONG v) { return __atomic_exchange_n(p, v, __ATOMIC_SEQ_CST); }
static inline LONG64 InterlockedExchange64(volatile LONG64 *p, LONG64 v) { return __atomic_exchange_n(p, v, __ATOMIC_SEQ_CST); }
static inline LONG InterlockedIncrement(volatile LONG *p) { return __atomic_add_fetch(p, 1, __ATOMIC_SEQ_CST); }
static inline LONG64 InterlockedAdd64(volatile LONG64 *p, LONG64 v) { return __atomic_add_fetch(p, v, __ATOMIC_SEQ_CST); }
static inline LONG InterlockedAdd(volatile LONG *p, LONG v) { return __atomic_add_fetch(p, v, __ATOMIC_SEQ_CST); }
static inline LONG InterlockedCompareExchange(volatile LONG *p, LONG x, LONG c) { __atomic_compare_exchange_n(p, &c, x, false, __ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST); return c; }
static inline int ReadProcessMemory(HANDLE, LPCVOID a, LPVOID out, SIZE_T n, SIZE_T *got) {
    static int fd = open("/proc/self/mem", O_RDONLY); ssize_t r = pread(fd, out, n, (off_t)(uintptr_t)a); if (got) *got = r < 0 ? 0 : (SIZE_T)r; return r == (ssize_t)n;
}
// one mapping from /proc/self/maps per call; a gap between mappings is a free region
static inline SIZE_T VirtualQuery(LPCVOID addr, MEMORY_BASIC_INFORMATION *mi, SIZE_T) {
    uintptr_t a = (uintptr_t)addr; FILE *f = fopen("/proc/self/maps", "r"); if (!f) return 0; char line[600]; uintptr_t nextStart = ~(uintptr_t)0, s, e; char perm[8], path[300];
    memset(mi, 0, sizeof *mi);
    while (fgets(line, sizeof line, f)) {
        path[0] = 0; unsigned long long so, ee; if (sscanf(line, "%llx-%llx %7s %*s %*s %*s %299s", &so, &ee, perm, path) < 3) continue; s = (uintptr_t)so; e = (uintptr_t)ee;
        if (a >= s && a < e) { fclose(f); mi->BaseAddress = (void *)s; mi->AllocationBase = (void *)s; mi->RegionSize = e - s; mi->State = MEM_COMMIT; bool r = perm[0] == 'r', w = perm[1] == 'w', x = perm[2] == 'x';
            mi->Protect = !r && !w && !x ? PAGE_NOACCESS : x ? (w ? PAGE_EXECUTE_READWRITE : PAGE_EXECUTE_READ) : w ? PAGE_READWRITE : PAGE_READONLY; mi->Type = path[0] == '/' ? MEM_IMAGE : (perm[3] == 's' ? MEM_MAPPED : MEM_PRIVATE); return sizeof *mi; }
        if (s > a && s < nextStart) nextStart = s;
    }
    fclose(f); if (nextStart == ~(uintptr_t)0) return 0;   // nothing above: the end
    mi->BaseAddress = (void *)a; mi->RegionSize = nextStart - a; mi->State = MEM_FREE; mi->Protect = PAGE_NOACCESS; mi->Type = 0; return sizeof *mi;
}
static inline void *VirtualAlloc(void *, SIZE_T n, DWORD, DWORD) { void *p = mmap(nullptr, n, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0); return p == MAP_FAILED ? nullptr : p; }
