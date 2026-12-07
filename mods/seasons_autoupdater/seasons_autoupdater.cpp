// seasons_autoupdater.cpp - mods\seasons_autoupdater.dll: tells the player when a newer Seasons release is out.
//
// At start a background thread asks the GitHub API for the newest release of SimReMods/Seasons, compares its
// tag_name with the installed version (written by the Seasons installers) and, if the release is newer, shows its
// name in a Yes / No box that offers to open the release page in the browser. The game waits for the answer up to 1 s
// and shows the box before it goes on loading (a Windows message box cannot show over the fullscreen game once it is
// up). A slower answer lets the game load: the box is shown when it comes (it may stay behind a fullscreen game) and the
// update is noted in there_is_an_update.txt, so the next start shows the box at once, before loading, without asking
// GitHub (the file: version tag, name, page; it is deleted when shown, or when that version is no longer newer). Kept in
// the game folder (Complete Collection) or in Documents (Legacy Collection: the game folder is not writable).
// Two tracks, by the installed version:
//   a release ("1.0.0")              the latest full release only (/releases/latest skips pre-releases)
//   a pre-release ("...prerelease...", any case)   the highest version among the newest 10 releases, pre-releases and
//                                    full releases alike (/releases?per_page=10; drafts are not listed to anyone)
// Only when <game>\autoupdater.txt exists (any content): the Seasons installer creates it if the player opts in.
//
// Only the Windows API does the HTTPS (no TLS library in the DLL). api.github.com needs TLS 1.2 with AES-GCM, so the
// check needs Windows 7 or newer; on older Windows it is skipped (logged):
//   Windows 8.1 / 10 / 11   WinINet
//   Windows 7 SP1           WinINet with IE11 (TLS 1.2 on by default); else WinHTTP with TLS 1.2 asked for (needs
//                           KB3140245)
// Any failure (offline, no installed version, rate limit, ...) only writes a line to mod.log; the game is never held up.
// Built with rt98 like the other Complete Collection DLLs, so it still loads (and does nothing) on Windows 98 / XP.
//
// Installed version: <game>\SeasonsSetup\version.txt (first line, the Windows 10 / 11 installer), else
// <game>\SeasonsSetup\STATE9X.TXT ("version <v>", the Windows 98 / XP / 7 installer).
#include <windows.h>
#include <wininet.h>
#include <shellapi.h>
#include "simsmod.h"

extern "C" __declspec(dllexport) const unsigned SimsMod_Games =
    SIMSMOD_GAME_LEGACY | SIMSMOD_GAME_LEGACY_EA | SIMSMOD_GAME_COMPLETE;

static const SimsLoaderApi *s_api;

static const char kAgent[] = "seasons-autoupdater";
static const char kHost[] = "https://api.github.com";
static const wchar_t kHostW[] = L"api.github.com";
static const char kLatestPath[] = "/repos/SimReMods/Seasons/releases/latest";       // one object: the latest full release
static const char kListPath[] = "/repos/SimReMods/Seasons/releases?per_page=10";    // an array, newest first
static const char kLatestPage[] = "https://github.com/SimReMods/Seasons/releases/latest";
static const char kPagePrefix[] = "https://github.com/SimReMods/Seasons/releases/";  // a release's html_url must start so

// GETs kHost + pszPath with WinINet into buf (0-terminated). Returns the HTTP status, 0 on a network error (*pErr).
static int GetWinInet(const char *pszPath, char *buf, unsigned cap, DWORD *pErr)
{
    int status = 0;
    *pErr = 0;
    HINTERNET hNet = InternetOpenA(kAgent, INTERNET_OPEN_TYPE_PRECONFIG, 0, 0, 0);
    if (!hNet) { *pErr = GetLastError(); return 0; }
    DWORD ms = 5000;
    InternetSetOptionA(hNet, INTERNET_OPTION_CONNECT_TIMEOUT, &ms, sizeof ms);
    InternetSetOptionA(hNet, INTERNET_OPTION_RECEIVE_TIMEOUT, &ms, sizeof ms);
    InternetSetOptionA(hNet, INTERNET_OPTION_SEND_TIMEOUT, &ms, sizeof ms);
    char szUrl[256];
    wsprintfA(szUrl, "%s%s", kHost, pszPath);
    HINTERNET hUrl = InternetOpenUrlA(hNet, szUrl, "Accept: application/vnd.github+json\r\n", (DWORD)-1,
                                      INTERNET_FLAG_SECURE | INTERNET_FLAG_RELOAD | INTERNET_FLAG_NO_CACHE_WRITE |
                                      INTERNET_FLAG_NO_COOKIES | INTERNET_FLAG_NO_UI, 0);
    if (hUrl)
    {
        DWORD code = 0, len = sizeof code;
        HttpQueryInfoA(hUrl, HTTP_QUERY_STATUS_CODE | HTTP_QUERY_FLAG_NUMBER, &code, &len, 0);
        status = (int)code;
        unsigned n = 0;
        DWORD got;
        while (n + 1 < cap && InternetReadFile(hUrl, buf + n, cap - 1 - n, &got) && got) n += got;
        buf[n] = 0;
        InternetCloseHandle(hUrl);
    }
    else *pErr = GetLastError();
    InternetCloseHandle(hNet);
    return status;
}

// ---- WinHTTP (Windows 7 without IE11), loaded at run time --------------------------------------------------------------
typedef void *HWINHTTP;
#define WINHTTP_ACCESS_TYPE_DEFAULT_PROXY_   0
#define WINHTTP_FLAG_SECURE_                 0x00800000
#define WINHTTP_OPTION_SECURE_PROTOCOLS_     84
#define WINHTTP_FLAG_SECURE_PROTOCOL_TLS1_2_ 0x00000800
#define WINHTTP_QUERY_STATUS_CODE_           19
#define WINHTTP_QUERY_FLAG_NUMBER_           0x20000000

static struct
{
    HWINHTTP (WINAPI *Open)(LPCWSTR, DWORD, LPCWSTR, LPCWSTR, DWORD);
    HWINHTTP (WINAPI *Connect)(HWINHTTP, LPCWSTR, WORD, DWORD);
    HWINHTTP (WINAPI *OpenRequest)(HWINHTTP, LPCWSTR, LPCWSTR, LPCWSTR, LPCWSTR, LPCWSTR *, DWORD);
    BOOL (WINAPI *SetOption)(HWINHTTP, DWORD, LPVOID, DWORD);
    BOOL (WINAPI *SetTimeouts)(HWINHTTP, int, int, int, int);
    BOOL (WINAPI *SendRequest)(HWINHTTP, LPCWSTR, DWORD, LPVOID, DWORD, DWORD, DWORD_PTR);
    BOOL (WINAPI *ReceiveResponse)(HWINHTTP, LPVOID);
    BOOL (WINAPI *QueryHeaders)(HWINHTTP, DWORD, LPCWSTR, LPVOID, LPDWORD, LPDWORD);
    BOOL (WINAPI *ReadData)(HWINHTTP, LPVOID, DWORD, LPDWORD);
    BOOL (WINAPI *CloseHandle)(HWINHTTP);
} W;

static bool LoadWinHttp()
{
    HMODULE h = LoadLibraryA("winhttp.dll");
    if (!h) return false;
    struct { void **pp; const char *name; } fns[] = {
        { (void **)&W.Open, "WinHttpOpen" }, { (void **)&W.Connect, "WinHttpConnect" },
        { (void **)&W.OpenRequest, "WinHttpOpenRequest" }, { (void **)&W.SetOption, "WinHttpSetOption" },
        { (void **)&W.SetTimeouts, "WinHttpSetTimeouts" }, { (void **)&W.SendRequest, "WinHttpSendRequest" },
        { (void **)&W.ReceiveResponse, "WinHttpReceiveResponse" }, { (void **)&W.QueryHeaders, "WinHttpQueryHeaders" },
        { (void **)&W.ReadData, "WinHttpReadData" }, { (void **)&W.CloseHandle, "WinHttpCloseHandle" },
    };
    for (unsigned i = 0; i < sizeof fns / sizeof fns[0]; ++i)
        if (!(*fns[i].pp = (void *)GetProcAddress(h, fns[i].name))) return false;
    return true;
}

// The same with WinHTTP and TLS 1.2 asked for (off by default on Windows 7; needs KB3140245).
static int GetWinHttp(const char *pszPath, char *buf, unsigned cap, DWORD *pErr)
{
    int status = 0;
    *pErr = 0;
    if (!LoadWinHttp()) { *pErr = ERROR_MOD_NOT_FOUND; return 0; }
    wchar_t szPathW[256];
    MultiByteToWideChar(CP_ACP, 0, pszPath, -1, szPathW, 256);
    HWINHTTP hSes = W.Open(L"seasons-autoupdater", WINHTTP_ACCESS_TYPE_DEFAULT_PROXY_, 0, 0, 0);
    HWINHTTP hCon = hSes ? W.Connect(hSes, kHostW, 443, 0) : 0;
    HWINHTTP hReq = hCon ? W.OpenRequest(hCon, L"GET", szPathW, 0, 0, 0, WINHTTP_FLAG_SECURE_) : 0;
    if (hReq)
    {
        W.SetTimeouts(hReq, 5000, 5000, 5000, 5000);
        DWORD protocols = WINHTTP_FLAG_SECURE_PROTOCOL_TLS1_2_;
        W.SetOption(hReq, WINHTTP_OPTION_SECURE_PROTOCOLS_, &protocols, sizeof protocols);
        if (W.SendRequest(hReq, L"Accept: application/vnd.github+json\r\n", (DWORD)-1, 0, 0, 0, 0) &&
            W.ReceiveResponse(hReq, 0))
        {
            DWORD code = 0, len = sizeof code;
            W.QueryHeaders(hReq, WINHTTP_QUERY_STATUS_CODE_ | WINHTTP_QUERY_FLAG_NUMBER_, 0, &code, &len, 0);
            status = (int)code;
            unsigned n = 0;
            DWORD got;
            while (n + 1 < cap && W.ReadData(hReq, buf + n, cap - 1 - n, &got) && got) n += got;
            buf[n] = 0;
        }
    }
    if (!status) *pErr = GetLastError();
    if (hReq) W.CloseHandle(hReq);
    if (hCon) W.CloseHandle(hCon);
    if (hSes) W.CloseHandle(hSes);
    return status;
}

// ---- JSON: the string value of a key of one object (the reply, or one release of the list) ---------------------------
// Skips a JSON string starting at p (on its opening quote); returns the character after the closing quote.
static const char *SkipString(const char *p)
{
    for (++p; *p && *p != '"'; ++p)
        if (*p == '\\' && p[1]) ++p;
    return *p ? p + 1 : p;
}

static int Hex4(const char *p)
{
    int v = 0;
    for (int i = 0; i < 4; ++i)
    {
        char c = p[i];
        int d = c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : c >= 'A' && c <= 'F' ? c - 'A' + 10 : -1;
        if (d < 0) return -1;
        v = v * 16 + d;
    }
    return v;
}

// Finds "key": "<value>" of the object json starts at (depth 1 in it; the search ends with the object) and decodes the
// value (UTF-8 and \ escapes) into out as UTF-16.
static bool JsonTopString(const char *json, const char *key, wchar_t *out, unsigned cap)
{
    int depth = 0;
    unsigned keyLen = lstrlenA(key);
    for (const char *p = json; *p; )
    {
        char c = *p;
        if (c == '{' || c == '[') { ++depth; ++p; continue; }
        if (c == '}' || c == ']') { if (--depth <= 0) return false; ++p; continue; }
        if (c != '"') { ++p; continue; }
        const char *end = SkipString(p);
        bool match = depth == 1 && (unsigned)(end - p) == keyLen + 2 && !memcmp(p + 1, key, keyLen);
        p = end;
        if (!match) continue;
        while (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n') ++p;
        if (*p != ':') continue;                                    // a string value, not a key
        ++p;
        while (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n') ++p;
        if (*p != '"') return false;                                // null or not a string
        unsigned n = 0;
        for (++p; *p && *p != '"' && n + 1 < cap; )
        {
            unsigned ch;
            if (*p == '\\')
            {
                char e = p[1];
                p += 2;
                switch (e)
                {
                case 'n': ch = '\n'; break;
                case 't': ch = '\t'; break;
                case 'r': ch = '\r'; break;
                case 'b': ch = '\b'; break;
                case 'f': ch = '\f'; break;
                case 'u': { int v = Hex4(p); if (v < 0) return false; ch = (unsigned)v; p += 4; break; }
                case 0: return false;
                default: ch = (unsigned char)e; break;               // \" \\ \/
                }
                out[n++] = (wchar_t)ch;                             // \u surrogates are already UTF-16
                continue;
            }
            unsigned char b = (unsigned char)*p;
            int extra = b < 0x80 ? 0 : b >= 0xf0 ? 3 : b >= 0xe0 ? 2 : b >= 0xc0 ? 1 : -1;
            if (extra < 0) { ++p; continue; }
            ch = extra ? b & (0x3f >> extra) : b;
            ++p;
            for (int k = 0; k < extra && (*p & 0xc0) == 0x80; ++k) ch = ch << 6 | (*p++ & 0x3f);
            if (ch >= 0x10000)
            {
                if (n + 2 >= cap) break;
                ch -= 0x10000;
                out[n++] = (wchar_t)(0xd800 + (ch >> 10));
                out[n++] = (wchar_t)(0xdc00 + (ch & 0x3ff));
            }
            else out[n++] = (wchar_t)ch;
        }
        out[n] = 0;
        return true;
    }
    return false;
}

// ---- versions: 1.2.3[.4][-pre][+build], compared like the Seasons installer does -------------------------------------
static bool IsDigit(char c) { return c >= '0' && c <= '9'; }

static void SplitVersion(const char *v, unsigned core[4], const char **pPre, const char **pEnd)
{
    while (*v == ' ' || *v == '\t') ++v;
    while (*v == 'v' || *v == 'V') ++v;
    for (int i = 0; i < 4; ++i) core[i] = 0;
    for (int i = 0; *v && *v != '-' && *v != '+' && *v != ' ' && *v != '\t'; ++v)
    {
        if (*v == '.') { if (i < 3) ++i; continue; }
        if (IsDigit(*v)) core[i] = core[i] * 10 + (*v - '0');
    }
    const char *pre = *v == '-' ? v + 1 : v;
    const char *end = pre;
    while (*end && *end != '+' && *end != ' ' && *end != '\t') ++end;
    *pPre = pre;
    *pEnd = end;
}

// > 0: a is newer than b
static int CompareVersions(const char *a, const char *b)
{
    unsigned ca[4], cb[4];
    const char *pa, *ea, *pb, *eb;
    SplitVersion(a, ca, &pa, &ea);
    SplitVersion(b, cb, &pb, &eb);
    for (int i = 0; i < 4; ++i)
        if (ca[i] != cb[i]) return ca[i] > cb[i] ? 1 : -1;
    if (pa == ea || pb == eb) return (pa == ea) - (pb == eb);       // a release is newer than its pre-releases
    // "prerelease..." is older than any other suffix of the same version (1.0-prerelease5 < 1.0-beta < 1.0)
    bool bPreA = ea - pa >= 10 && !_strnicmp(pa, "prerelease", 10), bPreB = eb - pb >= 10 && !_strnicmp(pb, "prerelease", 10);
    if (bPreA != bPreB) return bPreA ? -1 : 1;
    while (pa < ea && pb < eb)                                      // natural order: prerelease10 > prerelease9
    {
        if (IsDigit(*pa) && IsDigit(*pb))
        {
            while (pa < ea && *pa == '0') ++pa;
            while (pb < eb && *pb == '0') ++pb;
            const char *sa = pa, *sb = pb;
            while (pa < ea && IsDigit(*pa)) ++pa;
            while (pb < eb && IsDigit(*pb)) ++pb;
            if (pa - sa != pb - sb) return pa - sa > pb - sb ? 1 : -1;
            for (; sa < pa; ++sa, ++sb)
                if (*sa != *sb) return *sa > *sb ? 1 : -1;
            continue;
        }
        char x = *pa >= 'A' && *pa <= 'Z' ? *pa + 32 : *pa, y = *pb >= 'A' && *pb <= 'Z' ? *pb + 32 : *pb;
        if (x != y) return x > y ? 1 : -1;
        ++pa, ++pb;
    }
    return (pa < ea) - (pb < eb);
}

// The installed Seasons version, from the installers' state files. False: not installed by an installer.
static bool InstalledVersion(char *out, unsigned cap)
{
    static const char *const kFiles[] = { "SeasonsSetup\\version.txt", "SeasonsSetup\\STATE9X.TXT" };
    for (unsigned f = 0; f < 2; ++f)
    {
        char path[MAX_PATH];
        wsprintfA(path, "%s\\%s", s_api->exeDir, kFiles[f]);
        HANDLE h = CreateFileA(path, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, 0, OPEN_EXISTING, 0, 0);
        if (h == INVALID_HANDLE_VALUE) continue;
        char buf[512];
        DWORD n = 0;
        ReadFile(h, buf, sizeof buf - 1, &n, 0);
        CloseHandle(h);
        buf[n] = 0;
        const char *p = buf;
        if (n >= 3 && (unsigned char)p[0] == 0xef && (unsigned char)p[1] == 0xbb && (unsigned char)p[2] == 0xbf) p += 3;
        if (f == 1)                                                 // STATE9X.TXT: the line "version <v>"
        {
            while (*p && !((p == buf || p[-1] == '\n') && !memcmp(p, "version ", 8))) ++p;
            if (!*p) continue;
            p += 8;
        }
        unsigned i = 0;
        while (*p && *p != '\r' && *p != '\n' && i + 1 < cap) out[i++] = *p++;
        out[i] = 0;
        if (i) return true;
    }
    return false;
}

// ---- the box, and the update noted for the next start ---------------------------------------------------------------
static char s_szInstalled[64];
static bool s_bNewer;                           // the check found a newer release: s_szTag / s_szName / s_szPage
static char s_szTag[64], s_szPage[256];
static wchar_t s_szName[256];
static volatile LONG s_nWait;                   // 0: SimsMod_Init still waits, 1: it gave up (late answer), 2: answered

// Yes / No; Yes opens the release page (the game waits, so no fullscreen window hides the box)
static void ShowBox(const wchar_t *pszName, const char *pszPage)
{
    wchar_t winst[64], text[512];
    MultiByteToWideChar(CP_ACP, 0, s_szInstalled, -1, winst, 64);
    wsprintfW(text, L"%s is out.\n\nYou have Seasons %s. Open the download page?", pszName, winst);
    int nAnswer = MessageBoxW(0, text, L"The Sims: Seasons", MB_YESNO | MB_ICONINFORMATION | MB_TOPMOST | MB_SETFOREGROUND);
    s_api->Log("[autoupdater] the player answered %s", nAnswer == IDYES ? "Yes: opening the page" : "No");
    if (nAnswer == IDYES)
        ShellExecuteA(0, "open", pszPage, 0, 0, SW_SHOWNORMAL);
}

// there_is_an_update.txt: the game folder (Complete Collection), else Documents (looked up at run time: the DLL also
// loads on Windows 98, whose shell32 may not have SHGetFolderPathA)
static bool PendingPath(char *pszPath)
{
    if (SimsMod_GetGame(s_api) == SIMSMOD_GAME_COMPLETE)
    {
        wsprintfA(pszPath, "%s\\there_is_an_update.txt", s_api->exeDir);
        return true;
    }
    typedef HRESULT(WINAPI *PFN_SHGetFolderPathA)(HWND, int, HANDLE, DWORD, LPSTR);
    HMODULE hShell = GetModuleHandleA("shell32.dll");
    PFN_SHGetFolderPathA pfn = hShell ? (PFN_SHGetFolderPathA)GetProcAddress(hShell, "SHGetFolderPathA") : 0;
    char szDocs[MAX_PATH];
    if (!pfn || pfn(0, 0x0005 /* CSIDL_PERSONAL */, 0, 0, szDocs) != 0)
        return false;
    wsprintfA(pszPath, "%s\\there_is_an_update.txt", szDocs);
    return true;
}

// three lines: the version tag, the name (UTF-8), the page
static void SavePending()
{
    char szPath[MAX_PATH], szName[512], buf[1024];
    if (!PendingPath(szPath))
        return;
    WideCharToMultiByte(CP_UTF8, 0, s_szName, -1, szName, sizeof szName, 0, 0);
    int n = wsprintfA(buf, "%s\r\n%s\r\n%s\r\n", s_szTag, szName, s_szPage);
    HANDLE h = CreateFileA(szPath, GENERIC_WRITE, 0, 0, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, 0);
    DWORD nDone = 0;
    bool bOk = h != INVALID_HANDLE_VALUE && WriteFile(h, buf, (DWORD)n, &nDone, 0) && nDone == (DWORD)n;
    if (h != INVALID_HANDLE_VALUE)
        CloseHandle(h);
    s_api->Log("[autoupdater] %s %s", bOk ? "noted the update for the next start in" : "could not write", szPath);
}

static bool LoadPending(char *pszTag, wchar_t *pszName, char *pszPage)
{
    char szPath[MAX_PATH], buf[1024];
    if (!PendingPath(szPath))
        return false;
    HANDLE h = CreateFileA(szPath, GENERIC_READ, FILE_SHARE_READ, 0, OPEN_EXISTING, 0, 0);
    if (h == INVALID_HANDLE_VALUE)
        return false;
    DWORD n = 0;
    ReadFile(h, buf, sizeof buf - 1, &n, 0);
    CloseHandle(h);
    DeleteFileA(szPath);                        // shown once (a newer release found later notes it again)
    buf[n] = 0;
    char *apLine[3] = {};
    char *q = buf;
    for (int i = 0; i < 3 && *q; i++)
    {
        apLine[i] = q;
        while (*q && *q != '\r' && *q != '\n') ++q;
        while (*q == '\r' || *q == '\n') *q++ = 0;
    }
    if (!apLine[0] || !apLine[0][0] || !apLine[2] || strncmp(apLine[2], kPagePrefix, sizeof kPagePrefix - 1))
        return false;
    lstrcpynA(pszTag, apLine[0], 64);
    MultiByteToWideChar(CP_UTF8, 0, apLine[1] ? apLine[1] : apLine[0], -1, pszName, 256);
    lstrcpynA(pszPage, apLine[2], 256);
    return true;
}

// asks GitHub; s_bNewer and the release when it is newer than the installed version
static void Check()
{
    const char *installed = s_szInstalled;
    OSVERSIONINFOA vi = { sizeof vi };
#pragma warning(suppress: 4996)
    GetVersionExA(&vi);                         // without a manifest 8.1 and newer report 6.2: enough to tell 7 apart
    bool win7 = vi.dwMajorVersion == 6 && vi.dwMinorVersion == 1;
    if (vi.dwMajorVersion < 6 || (vi.dwMajorVersion == 6 && vi.dwMinorVersion < 1))
    {
        s_api->Log("[autoupdater] Windows %lu.%lu: checking for updates needs Windows 7 or newer (installed %s)",
                   vi.dwMajorVersion, vi.dwMinorVersion, installed);
        return;
    }
    // the track: an installed pre-release also hears about newer pre-releases, a release only about releases
    // TEMPORARY: the pre-release track is off, every install looks at /releases/latest only. Set to true to restore.
    static const bool kPreReleaseTrack = false;
    bool bPre = false;
    for (const char *q = installed; kPreReleaseTrack && *q && !bPre; ++q)
        bPre = !_strnicmp(q, "prerelease", 10);
    const char *pszPath = bPre ? kListPath : kLatestPath;
    static char json[512 * 1024];                                   // each release lists its assets too: ~8 KB each today
    DWORD err;
    int status = GetWinInet(pszPath, json, sizeof json, &err);
    if (!status && win7)
    {
        s_api->Log("[autoupdater] WinINet failed (error %lu), trying WinHTTP with TLS 1.2", err);
        status = GetWinHttp(pszPath, json, sizeof json, &err);
    }
    if (status != 200)
    {
        if (status) s_api->Log("[autoupdater] api.github.com answered HTTP %d, not checking for updates", status);
        else s_api->Log("[autoupdater] could not reach api.github.com (error %lu)%s, not checking for updates", err,
                        win7 ? " - Windows 7 needs IE11 or update KB3140245 for TLS 1.2" : "");
        return;
    }
    // the candidate: the one object (release track), or the highest version in the list (pre-release track)
    char tag[64] = "";
    wchar_t wname[256] = L"", wurl[256] = L"";
    int depth = 0;
    for (const char *p = json; *p; ++p)
    {
        if (*p == '"') { p = SkipString(p) - 1; continue; }
        if (*p == '[') { ++depth; continue; }
        if (*p == ']' || *p == '}') { --depth; continue; }
        if (*p != '{') continue;
        bool bRelease = bPre ? depth == 1 : depth == 0;          // a list element, or the reply itself
        ++depth;
        if (!bRelease)
            continue;
        wchar_t wtag[64], wn[256], wu[256];
        if (!JsonTopString(p, "tag_name", wtag, 64))
            continue;
        char t8[64];
        unsigned i = 0;
        for (; wtag[i] && i + 1 < sizeof t8; ++i) t8[i] = wtag[i] < 0x80 ? (char)wtag[i] : '?';
        t8[i] = 0;
        if (tag[0] && CompareVersions(t8, tag) <= 0)
            continue;
        lstrcpyA(tag, t8);
        if (!JsonTopString(p, "name", wn, 256) || !wn[0]) lstrcpynW(wn, wtag, 256);
        lstrcpynW(wname, wn, 256);
        wurl[0] = 0;
        if (JsonTopString(p, "html_url", wu, 256))
            lstrcpynW(wurl, wu, 256);
        if (!bPre)
            break;
    }
    if (!tag[0])
    {
        s_api->Log("[autoupdater] no release (tag_name) in the reply");
        return;
    }
    int cmp = CompareVersions(tag, installed);
    s_api->Log("[autoupdater] installed %s (%s track), newest %s: %s", installed, bPre ? "pre-release" : "release", tag,
               cmp > 0 ? "newer, telling the player" : "up to date");
    if (cmp <= 0) return;

    // the page: that release's own (a pre-release is not on /releases/latest), only if it is a Seasons release page
    char page[256];
    lstrcpyA(page, kLatestPage);
    if (bPre && wurl[0])
    {
        char u8[256];
        WideCharToMultiByte(CP_ACP, 0, wurl, -1, u8, sizeof u8, 0, 0);
        if (!strncmp(u8, kPagePrefix, sizeof kPagePrefix - 1))
            lstrcpyA(page, u8);
    }
    lstrcpyA(s_szTag, tag);
    lstrcpynW(s_szName, wname, 256);
    lstrcpyA(s_szPage, page);
    s_bNewer = true;
}

static DWORD WINAPI CheckThread(void *)
{
    Check();
    if (InterlockedCompareExchange(&s_nWait, 2, 0) == 0)
        return 0;                               // in time: SimsMod_Init shows the box before the game goes on
    if (s_bNewer)                               // late: the game is loading - note it for the next start, and tell now
    {
        SavePending();
        ShowBox(s_szName, s_szPage);
    }
    return 0;
}

extern "C" __declspec(dllexport) int SimsMod_Init(const SimsLoaderApi *api)
{
    s_api = api;
    // opt-in: the Seasons installer creates autoupdater.txt when the player ticks the box, and deletes it when not
    char optin[MAX_PATH];
    wsprintfA(optin, "%s\\autoupdater.txt", api->exeDir);
    if (GetFileAttributesA(optin) == INVALID_FILE_ATTRIBUTES)
    {
        api->Log("[autoupdater] no autoupdater.txt in the game folder, not checking for updates");
        return 0;
    }
    if (!InstalledVersion(s_szInstalled, sizeof s_szInstalled))
    {
        api->Log("[autoupdater] no SeasonsSetup\\version.txt or STATE9X.TXT, not checking for updates");
        return 0;
    }
    // an update a slow answer found last time: the box at once, before the game goes on loading
    char tag[64], page[256];
    wchar_t name[256];
    if (LoadPending(tag, name, page))
    {
        if (CompareVersions(tag, s_szInstalled) > 0)
        {
            api->Log("[autoupdater] update %s noted last time (installed %s): telling the player", tag, s_szInstalled);
            ShowBox(name, page);
            return 0;
        }
        api->Log("[autoupdater] update %s noted last time is not newer than the installed %s: dropped", tag, s_szInstalled);
    }
    HANDLE h = CreateThread(0, 0, CheckThread, 0, 0, 0);
    if (!h)
    {
        api->Log("[autoupdater] CreateThread failed (%lu)", GetLastError());
        return 1;
    }
    WaitForSingleObject(h, 1000);               // the game waits up to 1 s for the answer
    CloseHandle(h);
    if (InterlockedCompareExchange(&s_nWait, 1, 0) != 0 && s_bNewer)
        ShowBox(s_szName, s_szPage);            // answered in time: before the game goes on loading
    return 0;
}
