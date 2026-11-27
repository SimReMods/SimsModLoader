// gimex.cpp - proxy gimex.dll, the loader's entry on Windows 98 (the Complete Collection, 2003).
//
// Windows 98 does not let a program use its own copy of a system DLL such as winmm.dll: a module of that name is
// already loaded, and every program gets that one. gimex.dll (the game's image library) is the game's own file,
// loaded from the game folder, so the loader takes its name and the original is renamed to gimex_orig.dll. The game
// loads gimex.dll at start-up and looks up its functions by name; each of them reports its return address to the
// loader (the first call from the game's code loads the mods), then jumps to the original. GIMEXabout, the one data
// export, is a copy of the original's.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <string.h>
#include "mod.h"
#include "log.h"

enum { kFunctions = 21 };

static const char *const s_apszNames[kFunctions] = {
    "_GIMEX_about@0",    "_GIMEX_close@4",     "_GIMEX_count@0",          "_GIMEX_find@8",     "_GIMEX_freebitmap@4",
    "_GIMEX_get@0",      "_GIMEX_gopen@8",     "_GIMEX_gopenstream@8",    "_GIMEX_info@8",     "_GIMEX_init@0",
    "_GIMEX_installcallbacks@4", "_GIMEX_is@4", "_GIMEX_loadframe@8",     "_GIMEX_open@12",    "_GIMEX_open@16",
    "_GIMEX_read@16",    "_GIMEX_restore@0",   "_GIMEX_set@4",            "_GIMEX_wclose@4",   "_GIMEX_wopen@16",
    "_GIMEX_write@16",
};

extern "C" {
void *g_gimex_real[kFunctions];
// the original's GIMEXabout (its first dword is its size, 0x12c in the 2003 game's copy), copied at attach
__declspec(align(16)) unsigned char GIMEXabout[1024];
}

static HMODULE s_hReal;

static void __stdcall OnCall(unsigned i, const void *pRet)
{
    Loader_OnProxyCall(pRet, i < kFunctions ? s_apszNames[i] : "gimex");
}

// each export: OnCall(index, its return address), then on to the original with the stack as the caller left it.
// __stdcall gives the thunk a decorated symbol (_gimex_thunk_N@0); exported under a decorated symbol, the export keeps
// the name exactly as written (the game's names end in @N, which the linker would otherwise strip).
#define GIMEX_THUNK(i, ord, name)                                                                                      \
    extern "C" __declspec(naked) void __stdcall gimex_thunk_##i()                                                      \
    {                                                                                                                  \
        __asm push dword ptr [esp]                                                                                     \
        __asm push i                                                                                                   \
        __asm call OnCall                                                                                              \
        __asm jmp dword ptr [g_gimex_real + 4 * i]                                                                     \
    }                                                                                                                  \
    __pragma(comment(linker, "/EXPORT:" name "=_gimex_thunk_" #i "@0,@" #ord))
GIMEX_THUNK(0, 1, "_GIMEX_about@0")
GIMEX_THUNK(1, 2, "_GIMEX_close@4")
GIMEX_THUNK(2, 3, "_GIMEX_count@0")
GIMEX_THUNK(3, 4, "_GIMEX_find@8")
GIMEX_THUNK(4, 5, "_GIMEX_freebitmap@4")
GIMEX_THUNK(5, 6, "_GIMEX_get@0")
GIMEX_THUNK(6, 7, "_GIMEX_gopen@8")
GIMEX_THUNK(7, 8, "_GIMEX_gopenstream@8")
GIMEX_THUNK(8, 9, "_GIMEX_info@8")
GIMEX_THUNK(9, 10, "_GIMEX_init@0")
GIMEX_THUNK(10, 11, "_GIMEX_installcallbacks@4")
GIMEX_THUNK(11, 12, "_GIMEX_is@4")
GIMEX_THUNK(12, 13, "_GIMEX_loadframe@8")
GIMEX_THUNK(13, 14, "_GIMEX_open@12")
GIMEX_THUNK(14, 15, "_GIMEX_open@16")
GIMEX_THUNK(15, 16, "_GIMEX_read@16")
GIMEX_THUNK(16, 17, "_GIMEX_restore@0")
GIMEX_THUNK(17, 18, "_GIMEX_set@4")
GIMEX_THUNK(18, 19, "_GIMEX_wclose@4")
GIMEX_THUNK(19, 20, "_GIMEX_wopen@16")
GIMEX_THUNK(20, 21, "_GIMEX_write@16")
#pragma comment(linker, "/EXPORT:GIMEXabout=_GIMEXabout,@22,DATA")

static void LoadReal(HINSTANCE hThis)
{
    char path[MAX_PATH];
    GetModuleFileNameA(hThis, path, MAX_PATH);
    char *slash = strrchr(path, '\\');
    lstrcpyA(slash ? slash + 1 : path, "gimex_orig.dll");
    s_hReal = LoadLibraryA(path);
    if (!s_hReal)
    {
        Log("FATAL: cannot load the original %s (error %lu): rename the game's gimex.dll to gimex_orig.dll", path,
            GetLastError());
        MessageBoxA(0, "The mod loader (gimex.dll) cannot find the game's original gimex.dll.\n\n"
                       "Rename the game's own gimex.dll to gimex_orig.dll, next to the loader's gimex.dll.",
                    "Sims mod loader", MB_OK | MB_ICONERROR | MB_TOPMOST);
        return;
    }
    unsigned missing = 0;
    for (unsigned i = 0; i < kFunctions; ++i)
        if (!(g_gimex_real[i] = (void *)GetProcAddress(s_hReal, s_apszNames[i])))
            ++missing;
    const unsigned char *pAbout = (const unsigned char *)GetProcAddress(s_hReal, "GIMEXabout");
    if (pAbout)
    {
        unsigned n = *(const unsigned *)pAbout;
        if (n < 4 || n > sizeof GIMEXabout)
            n = sizeof GIMEXabout;
        memcpy(GIMEXabout, pAbout, n);
    }
    Log("original gimex: %s @ %p, %u of %u functions, GIMEXabout %s", path, s_hReal, kFunctions - missing, kFunctions,
        pAbout ? "copied" : "missing");
}

BOOL WINAPI DllMain(HINSTANCE hinst, DWORD reason, LPVOID)
{
    if (reason == DLL_PROCESS_ATTACH)
    {
        DisableThreadLibraryCalls(hinst);
        Loader_OnAttach(hinst);
        LoadReal(hinst);
    }
    else if (reason == DLL_PROCESS_DETACH)
        Loader_OnDetach();
    return TRUE;
}
