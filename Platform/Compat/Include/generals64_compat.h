#pragma once
// Generals64 Android/Linux: Win32 surface not covered by GeneralsX CompatLib.
// Everything here is either a faithful POSIX implementation or a documented
// no-op for Windows-only facilities (consoles, pipes, version resources, IME).
#ifndef _WIN32
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <wctype.h>
#include <stdint.h>
#include <unistd.h>
#include <pthread.h>

#ifndef _countof
#define _countof(a) (sizeof(a) / sizeof((a)[0]))
#endif

// --- strings -----------------------------------------------------------------
#ifndef wsprintf
#define wsprintf sprintf
#define wsprintfA sprintf
#endif
#ifndef _totlower
#define _totlower tolower
#define _totupper toupper
#endif
static inline void _splitpath(const char* path, char* drive, char* dir, char* fname, char* ext)
{
	if (drive) drive[0] = 0;
	const char* slash = nullptr;
	for (const char* p = path; *p; ++p) if (*p == '/' || *p == '\\') slash = p;
	const char* base = slash ? slash + 1 : path;
	if (dir) { size_t n = slash ? (size_t)(base - path) : 0; memcpy(dir, path, n); dir[n] = 0; }
	const char* dot = strrchr(base, '.');
	if (fname) { size_t n = dot ? (size_t)(dot - base) : strlen(base); memcpy(fname, base, n); fname[n] = 0; }
	if (ext) strcpy(ext, dot ? dot : "");
}

// --- debug output ------------------------------------------------------------
#ifdef __ANDROID__
#include <android/log.h>
#define OutputDebugStringA(s) __android_log_write(ANDROID_LOG_DEBUG, "Generals64", (s))
#define OutputDebugStringW(s) ((void)(s))
#else
#define OutputDebugStringA(s) fputs((s), stderr)
#define OutputDebugStringW(s) ((void)(s))
#endif
static inline BOOL AllocConsole(void) { return FALSE; }
static inline BOOL FreeConsole(void) { return TRUE; }

// --- process / module --------------------------------------------------------
static inline HANDLE GetCurrentProcess(void) { return (HANDLE)(intptr_t)-1; }
static inline DWORD GetCurrentProcessId(void) { return (DWORD)getpid(); }
static inline HMODULE GetModuleHandleA(const char*) { return (HMODULE)(intptr_t)1; }
#ifndef GetModuleHandle
#define GetModuleHandle GetModuleHandleA
#endif
static inline DWORD GetModuleFileNameW(HMODULE, wchar_t* buf, DWORD size)
{
	char tmp[1024]; ssize_t n = readlink("/proc/self/exe", tmp, sizeof(tmp) - 1);
	if (n < 0) n = 0; tmp[n] = 0;
	size_t i = 0; for (; i + 1 < size && tmp[i]; ++i) buf[i] = (wchar_t)(unsigned char)tmp[i];
	if (size) buf[i] = 0; return (DWORD)i;
}
// Command line: filled in by the platform entry point (SDL_main).
extern char g_generals64CommandLine[4096];
static inline char* GetCommandLineA(void) { return g_generals64CommandLine; }
#ifndef GetCommandLine
#define GetCommandLine GetCommandLineA
#endif

// --- threads -----------------------------------------------------------------
static inline uintptr_t _beginthread(void (*fn)(void*), unsigned, void* arg)
{
	pthread_t t;
	if (pthread_create(&t, nullptr, (void* (*)(void*))fn, arg) != 0) return (uintptr_t)-1;
	pthread_detach(t);
	return (uintptr_t)t;
}
static inline void _endthread(void) { pthread_exit(nullptr); }

// --- handles / resources (no Win32 resources or global memory on Android) ----
typedef void* HRSRC;
typedef void* HIMC;
#ifndef HGLOBAL
typedef void* HGLOBAL;
#endif
static inline HRSRC FindResource(HMODULE, const char*, const char*) { return nullptr; }
static inline HGLOBAL LoadResource(HMODULE, HRSRC) { return nullptr; }
static inline void* LockResource(HGLOBAL) { return nullptr; }
static inline DWORD SizeofResource(HMODULE, HRSRC) { return 0; }
#define FindResourceA FindResource

typedef struct tagVS_FIXEDFILEINFO {
	DWORD dwSignature, dwStrucVersion, dwFileVersionMS, dwFileVersionLS, dwProductVersionMS, dwProductVersionLS,
	      dwFileFlagsMask, dwFileFlags, dwFileOS, dwFileType, dwFileSubtype, dwFileDateMS, dwFileDateLS;
} VS_FIXEDFILEINFO;
static inline DWORD GetFileVersionInfoSize(const char*, DWORD*) { return 0; }
static inline BOOL GetFileVersionInfo(const char*, DWORD, DWORD, void*) { return FALSE; }
static inline BOOL VerQueryValue(const void*, const char*, void**, unsigned int*) { return FALSE; }

// --- file / pipe constants -----------------------------------------------------
#ifndef GENERIC_READ
#define GENERIC_READ  0x80000000
#define GENERIC_WRITE 0x40000000
#endif
#ifndef PIPE_READMODE_MESSAGE
#define PIPE_ACCESS_DUPLEX 0x3
#define PIPE_TYPE_MESSAGE 0x4
#define PIPE_READMODE_MESSAGE 0x2
#define PIPE_WAIT 0x0
#endif

// --- locale --------------------------------------------------------------------
#ifndef LOCALE_USER_DEFAULT
#define LOCALE_USER_DEFAULT 0x0400
#define LOCALE_SYSTEM_DEFAULT 0x0800
#define DATE_SHORTDATE 0x1
#define DATE_LONGDATE 0x2
#define TIME_NOSECONDS 0x2
#endif

// --- GDI ------------------------------------------------------------------------
#ifndef DIB_RGB_COLORS
#define DIB_RGB_COLORS 0
#endif

// --- system metrics: callers should prefer SDL display queries -----------------
#ifndef SM_CXSCREEN
#define SM_CXSCREEN 0
#define SM_CYSCREEN 1
#endif

// --- sockets -------------------------------------------------------------------
#ifndef WSAHOST_NOT_FOUND
#define WSAHOST_NOT_FOUND 11001
#define WSATRY_AGAIN      11002
#define WSANO_RECOVERY    11003
#define WSANO_DATA        11004
#endif

#endif // !_WIN32

// MSVC "secure" CRT variants used by Generals64 code paths.
#ifndef sscanf_s
#define sscanf_s sscanf
#endif
#ifndef swscanf_s
#define swscanf_s swscanf
#endif
#ifndef _WIN32
#include <time.h>
#include <stdio.h>
#include <stdlib.h>
#include <errno.h>
static inline int gmtime_s(struct tm *out, const time_t *t) { return gmtime_r(t, out) ? 0 : EINVAL; }
static inline int fopen_s(FILE **f, const char *path, const char *mode) { *f = fopen(path, mode); return *f ? 0 : errno; }
static inline int _putenv_s(const char *name, const char *value) { return setenv(name, value, 1); }
#endif

#ifndef _WIN32
// ---- Generals64 Android: additional Win32 surface -------------------------
#include "Utility/string_compat.h"   // _strlwr/_strupr/strlwr

// Byte swapping (MSVC intrinsics).
#ifndef _byteswap_ulong
#define _byteswap_ushort(x) __builtin_bswap16((unsigned short)(x))
#define _byteswap_ulong(x) __builtin_bswap32((unsigned int)(x))
#define _byteswap_uint64(x) __builtin_bswap64((unsigned long long)(x))
#endif

// <termios.h> on Bionic defines baud-rate macros (B0, B50, ...) that collide
// with ordinary identifiers in the engine (e.g. "Vector3 B0" in obbox.cpp).
#ifdef B0
#undef B0
#endif

// Code pages: the engine only uses ACP/UTF-8; both map to UTF-8 here.
#ifndef CP_ACP
#define CP_ACP 0
#endif
#ifndef CP_UTF8
#define CP_UTF8 65001
#endif
#ifdef MultiByteToWideChar
#undef MultiByteToWideChar
#endif
#ifdef WideCharToMultiByte
#undef WideCharToMultiByte
#endif
int MultiByteToWideChar(unsigned int codePage, unsigned int flags, const char *src, int srcLen, wchar_t *dst, int dstLen);
int WideCharToMultiByte(unsigned int codePage, unsigned int flags, const wchar_t *src, int srcLen, char *dst, int dstLen, const char *defaultChar, int *usedDefault);

// Keyboard state / message loop / shell folders (implemented on top of SDL
// in Platform/Compat/Runtime/G64Runtime.cpp).
short GetAsyncKeyState(int vKey);
void PostQuitMessage(int exitCode);
#ifndef CSIDL_PERSONAL
#define CSIDL_PERSONAL 0x0005
#define CSIDL_APPDATA 0x001a
#define CSIDL_LOCAL_APPDATA 0x001c
#endif
int SHGetSpecialFolderPathA(void *hwnd, char *path, int csidl, int create);
#ifndef SHGetSpecialFolderPath
#define SHGetSpecialFolderPath SHGetSpecialFolderPathA
#endif

// Miles stub header types.
#ifndef _G64_WAVEOUT_DEFINED
#define _G64_WAVEOUT_DEFINED
typedef void *HWAVEOUT;
typedef HWAVEOUT *LPHWAVEOUT;
typedef struct waveformat_tag { unsigned short wFormatTag, nChannels; unsigned int nSamplesPerSec, nAvgBytesPerSec; unsigned short nBlockAlign; } WAVEFORMAT, *LPWAVEFORMAT;
#endif
#endif // !_WIN32
#if !defined(_WIN32) && !defined(__rdtsc)
#define __rdtsc() _rdtsc()
#endif

#ifndef _WIN32
#include <wchar.h>
// Locale-aware date/time formatting used by the save/load screen.
// Short date: YYYY-MM-DD; time: HH:MM (24h).
#ifndef TIME_NOSECONDS
#define TIME_NOMINUTESORSECONDS 0x1
#define TIME_NOSECONDS 0x2
#define TIME_NOTIMEMARKER 0x4
#define TIME_FORCE24HOURFORMAT 0x8
#endif
static inline int GetDateFormatW(unsigned long, unsigned long, const SYSTEMTIME *d, const wchar_t *, wchar_t *out, int cch)
{
	if (!d || !out || cch <= 0) return 0;
	int n = swprintf(out, (size_t)cch, L"%04u-%02u-%02u", (unsigned)d->wYear, (unsigned)d->wMonth, (unsigned)d->wDay);
	return n < 0 ? 0 : n + 1;
}
static inline int GetTimeFormatW(unsigned long, unsigned long flags, const SYSTEMTIME *t, const wchar_t *, wchar_t *out, int cch)
{
	if (!t || !out || cch <= 0) return 0;
	int n = (flags & TIME_NOSECONDS)
		? swprintf(out, (size_t)cch, L"%02u:%02u", (unsigned)t->wHour, (unsigned)t->wMinute)
		: swprintf(out, (size_t)cch, L"%02u:%02u:%02u", (unsigned)t->wHour, (unsigned)t->wMinute, (unsigned)t->wSecond);
	return n < 0 ? 0 : n + 1;
}
static inline int GetTimeFormat(unsigned long, unsigned long flags, const SYSTEMTIME *t, const char *, char *out, int cch)
{
	if (!t || !out || cch <= 0) return 0;
	int n = (flags & TIME_NOSECONDS)
		? snprintf(out, (size_t)cch, "%02u:%02u", (unsigned)t->wHour, (unsigned)t->wMinute)
		: snprintf(out, (size_t)cch, "%02u:%02u:%02u", (unsigned)t->wHour, (unsigned)t->wMinute, (unsigned)t->wSecond);
	return n < 0 ? 0 : n + 1;
}

// Screen metrics (implemented with SDL in G64Runtime.cpp).
#ifndef SM_CXSCREEN
#define SM_CXSCREEN 0
#define SM_CYSCREEN 1
#endif
int GetSystemMetrics(int index);

// SHGetFolderPathA -> same location as SHGetSpecialFolderPathA.
static inline long SHGetFolderPathA(void *hwnd, int csidl, void *, unsigned long, char *path)
{
	return SHGetSpecialFolderPathA(hwnd, path, csidl, 1) ? 0 : -1;
}
#endif
#ifndef _WIN32
#ifndef DeleteFileA
#define DeleteFileA DeleteFile
#endif
#ifndef CreateDirectoryA
#define CreateDirectoryA CreateDirectory
#endif
#endif
