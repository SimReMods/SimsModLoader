// random_loadscreen.cpp - mods\random_loadscreen_steam.dll (random_loadscreen_ea.dll for the EA app,
// random_loadscreen_cc.dll for the Complete Collection): the start-up loading screen and its music from a pack, the one
// chosen in the mod options (EP8 by default) or a random one at every start.
//
// A pack is a folder in mods\random_loadscreen\ that holds loadloop.wav and setup_bmp\setup.bmp, and may hold the
// localized pictures under the game's own names (setupde.bmp, setupfr.bmp, ...). Folders without both files are not
// packs. The picture and the music always come from the same pack.
// The Legacy splash screen fits its picture to the window, enlarging it too; the mod keeps an enlarged one at its own
// size, centred (cTSWinSplashScreen::SetFrame).
//
// The picture is resource kSimsLogo (9003; UIGraphics\Res_Other.RT: "Other/setup.bmp" and one name per language); the
// pack's file of the same name is used, else the pack's setup.bmp.
//  - Complete Collection: the mods start before the splash screen. Image_LoadById builds the picture's path with
//    Path_BuildInstallPath, which is given the pack's path instead.
//  - Legacy Collection: the loader starts the mods from the game's first call into winmm. From Steam that is the splash
//    screen's, after cSimsApp::InitApp has given it the picture (SetFrame(1, <picture>, 0, <copyright>)): the mod sets
//    frame 1 again, to the pack's picture. From the EA app it comes before the splash screen: Texture_LoadFromFile,
//    which opens UIGraphics/Logos/<name> for it, is given the pack's path instead.
// The music: cSimsApp::StartLoadMusic, later, hands <game folder>Music/modes/load/loadloop.wav to cTSSnd::SetSoundFile;
// the pack's loadloop.wav is handed on instead.
#include <windows.h>
#include <stdlib.h>
#include <string.h>
#include "simsmod.h"

#ifndef GAME_CC
#define GAME_CC 0
#endif
#ifndef GAME_EA
#define GAME_EA 0
#endif
#if GAME_CC
#include "gen_sigs_cc.h"
#define GA_ADDR_FILE "game_addr_cc.h"
extern "C" __declspec(dllexport) const unsigned SimsMod_Games = SIMSMOD_GAME_COMPLETE;
#elif GAME_EA
#include "gen_sigs_ea.h"
#define GA_ADDR_FILE "game_addr_ea.h"
extern "C" __declspec(dllexport) const unsigned SimsMod_Games = SIMSMOD_GAME_LEGACY_EA;
#else
#include "gen_sigs.h"
#define GA_ADDR_FILE "game_addr.h"
extern "C" __declspec(dllexport) const unsigned SimsMod_Games = SIMSMOD_GAME_LEGACY;
#endif

// ---- the exe: addresses (game_addr.h) and calls ---------------------------------------------------------------------
namespace A
{
    enum : unsigned
    {
#define GA_FN(n, va) n = va,
#define GA_DATA(n, va) n = va,
#include GA_ADDR_FILE
#undef GA_FN
#undef GA_DATA
    };
}
static const SimsLoaderApi *s_api;
using simsmod::Va;
using simsmod::Call;
using simsmod::ThisCall;

// the game's StringBuffer; a StackString<N> keeps its N characters right after it
struct StringBuffer { void *m_vptr; char *m_pBuf; unsigned short m_nLen, m_nCapacity; };

static char s_szPack[MAX_PATH];     // the picked pack's folder with a trailing backslash; empty: no pack, nothing changes

// ---- paths -------------------------------------------------------------------------------------------------------------
static bool IsSep(char c) { return c == '/' || c == '\\'; }

static const char *FileName(const char *pszPath)
{
    const char *pszName = pszPath;
    for (const char *p = pszPath; *p; ++p)
        if (IsSep(*p))
            pszName = p + 1;
    return pszName;
}

static bool FileExists(const char *pszPath)
{
    DWORD nAttr = GetFileAttributesA(pszPath);
    return nAttr != INVALID_FILE_ATTRIBUTES && !(nAttr & FILE_ATTRIBUTE_DIRECTORY);
}

// the first n characters of s end with pszSuffix (case and / or \ ignored)
static bool EndsWith(const char *s, size_t n, const char *pszSuffix)
{
    size_t nSuffix = strlen(pszSuffix);
    if (n < nSuffix)
        return false;
    for (const char *a = s + n - nSuffix, *b = pszSuffix; *b; ++a, ++b)
        if (IsSep(*a) ? !IsSep(*b) : tolower((unsigned char)*a) != tolower((unsigned char)*b))
            return false;
    return true;
}

// the pack's picture for the game's file name (localized), else its setup.bmp; false: no pack
static bool PackPicture(const char *pszName, char (&szOut)[MAX_PATH])
{
    if (!*s_szPack || strlen(s_szPack) + strlen("setup_bmp\\") + strlen(pszName) >= MAX_PATH)
        return false;
    strcpy(szOut, s_szPack);
    strcat(szOut, "setup_bmp\\");
    strcat(szOut, pszName);
    if (!FileExists(szOut))
    {
        strcpy(szOut, s_szPack);
        strcat(szOut, "setup_bmp\\setup.bmp");
    }
    return true;
}

// ---- the picture -------------------------------------------------------------------------------------------------------
#if GAME_CC
// void Path_BuildInstallPath(const char *pszSubDir, const char *pszLeaf, StringBuffer *pOut): <data folder><sub dir><leaf>.
// The picture's leaf is its Res_Other.RT name, Other/setup*.bmp.
typedef void(__cdecl *PFN_BuildInstallPath)(const char *pszSubDir, const char *pszLeaf, StringBuffer *pOut);
static PFN_BuildInstallPath o_BuildInstallPath;
static void __cdecl W_BuildInstallPath(const char *pszSubDir, const char *pszLeaf, StringBuffer *pOut)
{
    o_BuildInstallPath(pszSubDir, pszLeaf, pOut);
    char szPicture[MAX_PATH];
    if (pszLeaf && _strnicmp(pszLeaf, "Other/setup", 11) == 0 && EndsWith(pszLeaf, strlen(pszLeaf), ".bmp")
        && PackPicture(FileName(pszLeaf), szPicture) && strlen(szPicture) < pOut->m_nCapacity)
    {
        strcpy(pOut->m_pBuf, szPicture);
        pOut->m_nLen = (unsigned short)strlen(szPicture);
        s_api->Log("[random_loadscreen] picture: %s", szPicture);
    }
}
#else
static const long kSimsLogo = 9003;
static const unsigned kSimsApp_m_pSplashScreen = 0x178;     // cTSWinSplashScreen *

// cTSBufferRef Texture_LoadFromFile(const char *pszPath, const TexLoadOptions *pOptions): the result through a hidden
// first argument. The picture's path is <data folder>UIGraphics/Logos/setup*.bmp.
typedef void *(__cdecl *PFN_TextureLoadFromFile)(void *pRet, const char *pszPath, const void *pOptions);
static PFN_TextureLoadFromFile o_TextureLoadFromFile;
static void *__cdecl W_TextureLoadFromFile(void *pRet, const char *pszPath, const void *pOptions)
{
    char szPicture[MAX_PATH];
    const char *pszName = pszPath ? FileName(pszPath) : 0;
    if (pszName && _strnicmp(pszName, "setup", 5) == 0 && EndsWith(pszName, strlen(pszName), ".bmp")
        && EndsWith(pszPath, (size_t)(pszName - pszPath), "/UIGraphics/Logos/") && PackPicture(pszName, szPicture))
    {
        s_api->Log("[random_loadscreen] picture: %s", szPicture);
        pszPath = szPicture;
    }
    return o_TextureLoadFromFile(pRet, pszPath, pOptions);
}

static void *SplashScreen()
{
    void *pApp = *(void **)Va(A::g_pSimsApp);
    return pApp ? *(void **)((char *)pApp + kSimsApp_m_pSplashScreen) : 0;
}

// void cTSWinSplashScreen::SetFrame(int nFrame, cTSBufferRef hImage, long nDurationMs, const char *pszCaption) fits the
// picture to the window, larger too; the splash screen draws it centred at that size. An enlarged picture is put back to
// its own size, which is sharp: 1:1, centred.
typedef void(__thiscall *PFN_SetFrame)(void *pSplash, int nFrame, void *pImage, long nDurationMs, const char *pszCaption);
static PFN_SetFrame o_SetFrame;
static void __fastcall W_SetFrame(void *pSplash, void *, int nFrame, void *pImage, long nDurationMs, const char *pszCaption)
{
    // the ImageRes starts with its drawn width and height; the frame keeps a reference, so it is there after the call
    unsigned anSize[2] = { 0, 0 };
    if (pImage)
        memcpy(anSize, pImage, sizeof anSize);
    o_SetFrame(pSplash, nFrame, pImage, nDurationMs, pszCaption);
    unsigned *pnSize = (unsigned *)pImage;
    if (pImage && (pnSize[0] > anSize[0] || pnSize[1] > anSize[1]))
    {
        s_api->Log("[random_loadscreen] splash frame %d: %ux%u, not enlarged to %ux%u", nFrame, anSize[0], anSize[1],
                   pnSize[0], pnSize[1]);
        memcpy(pnSize, anSize, sizeof anSize);
    }
}

// the splash screen is up already, with the game's picture: frame 1 set again, to the pack's picture
static void ShowPackPicture(void *pSplash)
{
    // the game's file name for the picture in the current language
    struct { StringBuffer sb; char buf[260]; } path;
    ThisCall<void>(A::StringBuffer__StringBuffer, &path, path.buf, 0u, (unsigned)sizeof path.buf);
    char szPicture[MAX_PATH];
    if (!Call<bool>(A::Localized_BuildAssetPath, kSimsLogo, &path.sb) || !PackPicture(FileName(path.sb.m_pBuf), szPicture))
        return;
    void *pImage = 0;       // cTSBufferRef: one reference to the picture
    Call<void *>(A::Texture_LoadFromFile, &pImage, (const char *)szPicture, (const void *)Va(A::g_ImageResDescriptor));
    if (!pImage)
    {
        s_api->Log("[random_loadscreen] %s did not load: the game's own picture", szPicture);
        return;
    }
    // SetFrame(int nFrame, cTSBufferRef hImage, long nDurationMs, const char *pszCaption) releases the handle it is
    // given by value, so this reference passes to it; no caption keeps the copyright line
    ThisCall<void>(A::cTSWinSplashScreen__SetFrame, pSplash, 1, pImage, 0L, (const char *)0);
    s_api->Log("[random_loadscreen] picture: %s", szPicture);
}
#endif

// ---- the music ---------------------------------------------------------------------------------------------------------
// bool cTSSnd::SetSoundFile(const char *pszSoundFile, unsigned long nLen, SndStreamingType eType)
typedef bool(__thiscall *PFN_SetSoundFile)(void *pSnd, const char *pszFile, unsigned long nLen, int eType);
static PFN_SetSoundFile o_SetSoundFile;
static bool __fastcall W_SetSoundFile(void *pSnd, void *, const char *pszFile, unsigned long nLen, int eType)
{
    char szMusic[MAX_PATH];
    if (*s_szPack && pszFile && EndsWith(pszFile, nLen, "Music/modes/load/loadloop.wav")
        && strlen(s_szPack) + strlen("loadloop.wav") < MAX_PATH)
    {
        strcpy(szMusic, s_szPack);
        strcat(szMusic, "loadloop.wav");
        pszFile = szMusic;
        nLen = (unsigned long)strlen(szMusic);
        s_api->Log("[random_loadscreen] music: %s", szMusic);
    }
    return o_SetSoundFile(pSnd, pszFile, nLen, eType);
}

// ---- the pick ----------------------------------------------------------------------------------------------------------
// A pack is a folder of mods\random_loadscreen\ with loadloop.wav and setup_bmp\setup.bmp. The mod option offers Random,
// then every pack by its name: the folder name up to " - " ("EP3 - Hot Date": EP3), or the whole folder name when two
// packs would share it. The loader keeps the choice by that name, so added or removed packs do not move it.
enum { kMaxPacks = 64 };
static const char kDefaultPack[] = "EP8";           // the choice without a saved one (Random when there is no EP8)

static char s_aszPacks[kMaxPacks][MAX_PATH];        // the pack folders, sorted by name
static char s_aszNames[kMaxPacks][MAX_PATH];        // their names in the option
static int s_nPacks;
static const char *s_apszChoices[1 + kMaxPacks];    // Random, then the packs' names
static int s_nChoices;

// the packs in mods\random_loadscreen\ and the option's choices
static void FindPacks()
{
    char szPath[MAX_PATH];
    if (strlen(s_api->exeDir) + strlen("\\mods\\random_loadscreen\\*") >= MAX_PATH)
        return;
    strcpy(szPath, s_api->exeDir);
    strcat(szPath, "\\mods\\random_loadscreen\\*");
    WIN32_FIND_DATAA fd;
    HANDLE hFind = FindFirstFileA(szPath, &fd);
    if (hFind != INVALID_HANDLE_VALUE)
    {
        do
        {
            char szFile[MAX_PATH];
            if (!(fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) || fd.cFileName[0] == '.' || s_nPacks == kMaxPacks
                || strlen(s_api->exeDir) + strlen("\\mods\\random_loadscreen\\") + strlen(fd.cFileName)
                           + strlen("\\setup_bmp\\setup.bmp") >= MAX_PATH)
                continue;
            strcpy(szFile, s_api->exeDir);
            strcat(szFile, "\\mods\\random_loadscreen\\");
            strcat(szFile, fd.cFileName);
            size_t nDir = strlen(szFile);
            strcat(szFile, "\\loadloop.wav");
            bool bMusic = FileExists(szFile);
            strcpy(szFile + nDir, "\\setup_bmp\\setup.bmp");
            if (bMusic && FileExists(szFile))
            {
                int i = s_nPacks++;                         // sorted by name
                for (; i > 0 && _stricmp(s_aszPacks[i - 1], fd.cFileName) > 0; --i)
                    strcpy(s_aszPacks[i], s_aszPacks[i - 1]);
                strcpy(s_aszPacks[i], fd.cFileName);
            }
        } while (FindNextFileA(hFind, &fd));
        FindClose(hFind);
    }

    // the names: up to " - ", unless another pack has the same one
    for (int i = 0; i < s_nPacks; ++i)
    {
        strcpy(s_aszNames[i], s_aszPacks[i]);
        if (char *pszDash = strstr(s_aszNames[i], " - "))
            *pszDash = 0;
    }
    for (int i = 0; i < s_nPacks; ++i)
    {
        bool bShared = false;
        for (int j = 0; j < s_nPacks; ++j)
            bShared = bShared || (j != i && _stricmp(s_aszNames[i], s_aszNames[j]) == 0);
        s_apszChoices[1 + i] = bShared ? s_aszPacks[i] : s_aszNames[i];
    }
    s_apszChoices[0] = "Random";
    s_nChoices = 1 + s_nPacks;
}

// the option's value (0: Random, 1 + n: pack n). The option needs a loader that keeps a choice by name; without one the
// mod uses the default (EP8).
static int RegisterOptions()
{
    int nDefault = 0;
    for (int c = 1; c < s_nChoices && !nDefault; ++c)
        if (_stricmp(s_apszChoices[c], kDefaultPack) == 0)
            nDefault = c;
    if (!SimsMod_HasOptions(s_api) || !SimsMod_CanSaveChoiceName(s_api))
        return nDefault;
    static const SimsModOption kTitle = { "random_loadscreen", "title", "Loading Screen", 0, SIMSMOD_OPT_TITLE,
                                          0, 0, 0, 0, 0, 0 };
    SimsModOption pack = { "random_loadscreen", "pack", "Picture and music",
        "The start-up loading screen's picture and music, from the next start: one pack, or a random one at every "
        "start. Packs are the folders in mods\\random_loadscreen.",
        SIMSMOD_OPT_CHOICE | SIMSMOD_OPT_SAVE_NAME, nDefault, 0, s_nChoices - 1, 1, s_apszChoices, s_nChoices };
    s_api->RegisterOption(&kTitle, 0, 0);
    return s_api->RegisterOption(&pack, 0, 0);
}

// the chosen pack, else a random one, into s_szPack
static void PickPack(int nChoice)
{
    int nPack = nChoice > 0 && nChoice < s_nChoices ? nChoice - 1 : -1;
    if (nPack < 0)
    {
        srand(GetTickCount() ^ GetCurrentProcessId());
        nPack = rand() % s_nPacks;
    }
    strcpy(s_szPack, s_api->exeDir);
    strcat(s_szPack, "\\mods\\random_loadscreen\\");
    strcat(s_szPack, s_aszPacks[nPack]);
    strcat(s_szPack, "\\");
}

// ---- install -----------------------------------------------------------------------------------------------------------
struct Hook { const char *pszName; unsigned va; void *pFn; void **ppOrig; };
#define WRAP(site, fn, orig) { #site, A::site, (void *)&fn, (void **)&orig }
static const Hook s_Hooks[] = {
#if GAME_CC
    WRAP(Path_BuildInstallPath,                     W_BuildInstallPath, o_BuildInstallPath),
#else
    WRAP(Texture_LoadFromFile,                      W_TextureLoadFromFile, o_TextureLoadFromFile),
    WRAP(cTSWinSplashScreen__SetFrame,              W_SetFrame, o_SetFrame),
#endif
    WRAP(cTSSnd__SetSoundFile_sz,                   W_SetSoundFile, o_SetSoundFile),
};
static const int kHookCount = (int)(sizeof s_Hooks / sizeof s_Hooks[0]);

static const GenSig *FindSig(unsigned va)
{
    for (const GenSig &s : g_GenSigs)
        if (s.va == va)
            return &s;
    return 0;
}

extern "C" __declspec(dllexport) int __cdecl SimsMod_Init(const SimsLoaderApi *api)
{
    if (api->version != SIMSMOD_API_VERSION)
        return 1;
    s_api = api;
    simsmod::SetExeBase(api);
    FindPacks();
    int nChoice = RegisterOptions();
    if (!s_nPacks)
    {
        api->Log("[random_loadscreen] no pack in mods\\random_loadscreen (a folder with loadloop.wav and "
                 "setup_bmp\\setup.bmp): the game's own loading screen");
        return 0;
    }
    PickPack(nChoice);
    // every function the mod wraps or calls must match its signature, or nothing is changed
    for (const GenSig &s : g_GenSigs)
    {
        char why[160];
        if (!api->SigCheck(&s.sig, why, sizeof why))
        {
            api->Log("[random_loadscreen] function @ 0x%06x: SIGNATURE MISMATCH (%s): nothing changed", s.va, why);
            return 2;
        }
    }
    int nOk = 0;
    for (const Hook &h : s_Hooks)
        if (FindSig(h.va) && api->Detour(h.pszName, &FindSig(h.va)->sig, h.pFn, h.ppOrig) && *h.ppOrig)
            ++nOk;
    if (nOk != kHookCount)
    {
        api->Log("[random_loadscreen] only %d of %d hooks installed", nOk, kHookCount);
        return 3;
    }
    api->Log("[random_loadscreen] %d packs, option %s, this start: %s", s_nPacks,
             nChoice >= 0 && nChoice < s_nChoices ? s_apszChoices[nChoice] : "?", s_szPack);
#if !GAME_CC
    if (void *pSplash = SplashScreen())
        ShowPackPicture(pSplash);
#endif
    return 0;
}

BOOL WINAPI DllMain(HINSTANCE hinst, DWORD reason, LPVOID)
{
    if (reason == DLL_PROCESS_ATTACH)
        DisableThreadLibraryCalls(hinst);
    return TRUE;
}
