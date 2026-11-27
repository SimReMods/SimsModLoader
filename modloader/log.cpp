// log.cpp - mod.log next to the exe (or in Saved Games\Electronic Arts\The Sims 25 when that folder is not writable).
// Opened once (append), every line flushed: the process may die at any point.
#include <windows.h>
#include <shlobj.h>
#include <stdio.h>
#include <string.h>
#include <stdarg.h>
#include "log.h"

static HANDLE s_hLog = INVALID_HANDLE_VALUE;
static CRITICAL_SECTION s_cs;
static DWORD s_t0;

static bool s_bWin9x;          // Windows 95 / 98 / Me: no FILE_SHARE_DELETE, no FILE_APPEND_DATA

static HANDLE OpenLog(const char *pszDir, char *path, unsigned len)
{
    _snprintf_s(path, len, _TRUNCATE, "%s\\mod.log", pszDir);
    if (s_bWin9x)
        return CreateFileA(path, GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, 0, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, 0);
    return CreateFileA(path, FILE_APPEND_DATA, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, 0, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, 0);
}

// <Saved Games>\Electronic Arts\The Sims 25, created when missing. SHGetKnownFolderPath (Vista and later) is looked up at
// run time, so the loader still loads where it does not exist.
bool Log_SavedGamesDir(char *dir, unsigned len)
{
    typedef HRESULT(WINAPI * PFN_Known)(REFKNOWNFOLDERID, DWORD, HANDLE, PWSTR *);
    typedef void(WINAPI * PFN_Free)(LPVOID);
    static const GUID kSavedGames = { 0x4c5c32ff, 0xbb9d, 0x43b0, { 0xb5, 0xb4, 0x2d, 0x72, 0xe5, 0x4e, 0xaa, 0xa4 } };
    HMODULE hShell = LoadLibraryA("shell32.dll"), hOle = LoadLibraryA("ole32.dll");
    PFN_Known pKnown = hShell ? (PFN_Known)GetProcAddress(hShell, "SHGetKnownFolderPath") : 0;
    PFN_Free pFree = hOle ? (PFN_Free)GetProcAddress(hOle, "CoTaskMemFree") : 0;
    PWSTR pszSaved = 0;
    bool bOk = false;
    if (pKnown && pFree && SUCCEEDED(pKnown(kSavedGames, KF_FLAG_CREATE, 0, &pszSaved)))
    {
        _snprintf_s(dir, len, _TRUNCATE, "%ls\\Electronic Arts", pszSaved);
        CreateDirectoryA(dir, 0);
        _snprintf_s(dir, len, _TRUNCATE, "%ls\\Electronic Arts\\The Sims 25", pszSaved);
        CreateDirectoryA(dir, 0);
        bOk = true;
    }
    if (pszSaved)
        pFree(pszSaved);
    return bOk;
}

void Log_Init(const char *pszDir)
{
    s_bWin9x = (GetVersion() & 0x80000000u) != 0;
    InitializeCriticalSection(&s_cs);
    s_t0 = GetTickCount();
    char path[MAX_PATH];
    s_hLog = OpenLog(pszDir, path, sizeof path);
    if (s_hLog != INVALID_HANDLE_VALUE)
        return;
    // The game folder is read-only for the game when it lives in Program Files (EA app install, not run as admin):
    // fall back to the game's save folder, then to %TEMP%.
    DWORD err = GetLastError();
    char dir[MAX_PATH];
    if (Log_SavedGamesDir(dir, sizeof dir))
        s_hLog = OpenLog(dir, path, sizeof path);
    if (s_hLog == INVALID_HANDLE_VALUE && GetTempPathA(sizeof dir, dir))
    {
        size_t n = strlen(dir);
        if (n && dir[n - 1] == '\\') dir[n - 1] = 0;
        s_hLog = OpenLog(dir, path, sizeof path);
    }
    if (s_hLog != INVALID_HANDLE_VALUE)
        Log("(game folder %s is not writable, error %lu: logging to %s)", pszDir, err, path);
}

static void LogVa(const char *fmt, va_list ap)
{
    if (s_hLog == INVALID_HANDLE_VALUE)
        return;
    char buf[1024];
    int n = _snprintf_s(buf, sizeof buf, _TRUNCATE, "[%7.3f tid %5lu] ", (GetTickCount() - s_t0) / 1000.0, GetCurrentThreadId());
    int m = _vsnprintf_s(buf + n, sizeof buf - n, _TRUNCATE, fmt, ap);
    if (m < 0) m = (int)sizeof buf - n - 1;
    n += m;
    if (n < (int)sizeof buf - 2) { buf[n++] = '\r'; buf[n++] = '\n'; }
    DWORD written;
    EnterCriticalSection(&s_cs);
    if (s_bWin9x)
        SetFilePointer(s_hLog, 0, 0, FILE_END);
    WriteFile(s_hLog, buf, n, &written, 0);
    FlushFileBuffers(s_hLog);
    LeaveCriticalSection(&s_cs);
}

void Log(const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    LogVa(fmt, ap);
    va_end(ap);
}

void LogV(const char *fmt, ...)
{
#if SIMSMOD_DEV
    va_list ap;
    va_start(ap, fmt);
    LogVa(fmt, ap);
    va_end(ap);
#else
    (void)fmt;
#endif
}
