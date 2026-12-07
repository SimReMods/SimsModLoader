// simsmod.h - the interface between the loader (winmm.dll) and a mod DLL (<exe dir>\mods\*.dll).
//
// The loader proxies winmm, waits until the game's code is ready,
// then loads every mods\*.dll and calls its exported `SimsMod_Init(const SimsLoaderApi *)`. Everything a mod needs
// from the loader comes through that table; the mod never touches the proxy.
#pragma once
#include <stddef.h>

struct OrigSig                  // first bytes of a function in Sims.exe
{
    unsigned int rva;           // relative to the link-time base 0x400000
    unsigned char len;          // number of valid bytes (<= 16)
    unsigned char bytes[16];
    unsigned short relocmask;   // bit i set: bytes[i..i+3] is a 32-bit absolute address (a .reloc fixup site)
};

#define SIMSMOD_API_VERSION 1

struct SimsLoaderApi
{
    unsigned int size;          // sizeof(SimsLoaderApi)
    unsigned int version;       // SIMSMOD_API_VERSION
    unsigned int exeBase;       // actual module base of Sims.exe (ASLR)
    unsigned int exeDelta;      // exeBase - 0x400000
    const char *exeDir;         // folder of Sims.exe (no trailing backslash)

    void (*Log)(const char *fmt, ...);                                          // one line in mod.log
    // `why` gets the first difference on a mismatch.
    bool (*SigCheck)(const OrigSig *sig, char *why, unsigned whyLen);
    // Signature-checked 5-byte jmp detour at sig->rva; *ppTrampoline = callable copy of the stolen prologue.
    bool (*Detour)(const char *name, const OrigSig *sig, void *pHook, void **ppTrampoline);
    // Raw code write (VirtualProtect + FlushInstructionCache) with every other thread suspended. For patching
    // code the mod owns; use Detour for the exe.
    bool (*WriteCode)(void *pDst, const void *pSrc, unsigned n);

    // newer loaders only: read it through SimsMod_GetGame
    unsigned int gameBuild;     // SIMSMOD_GAME_* the game is

    // newer loaders only (check SimsMod_HasOptions): mod options, kept in one ini file (mods\options.ini, section =
    // the mod, key = the option) and shown by the options popup mod. Values are ints: a bool is 0 / 1, a choice the
    // index into its list. The loader copies everything RegisterOption is given.
    // Registers an option (again: updates its description and keeps its value) and returns its value: the saved one,
    // clamped to the option's range, else the default. onChange (may be 0) is called after every change of the value.
    int (*RegisterOption)(const struct SimsModOption *pOpt, void (*onChange)(const char *mod, const char *key, int value, void *ctx),
                          void *ctx);
    int (*GetOption)(const char *mod, const char *key, int fallback);               // fallback: not registered
    // Sets a registered option (clamped), saves the ini and calls its onChange. False: no such option.
    bool (*SetOption)(const char *mod, const char *key, int value);
    // every registered option, in registration order (for the options popup); 0 past the end
    int (*OptionCount)();
    const struct SimsModOption *(*OptionAt)(int index, int *pValue);

    // newer loaders only (check SimsMod_CanSaveChoiceName): SIMSMOD_OPTF_* bits, what RegisterOption understands
    unsigned int optionFeatures;
};

// an option of a mod (RegisterOption)
#define SIMSMOD_OPT_BOOL    0   // a checkbox: 0 / 1
#define SIMSMOD_OPT_INT     1   // a number from min to max, changed by step
#define SIMSMOD_OPT_CHOICE  2   // one of choices[0 .. nChoices - 1]
#define SIMSMOD_OPT_TITLE   3
// or'ed into SIMSMOD_OPT_CHOICE: the ini keeps the choice's name instead of its index, so a list that changes (choices
// added, removed or reordered) keeps the choice. A saved name that is no longer a choice gives the default. Only when
// SimsMod_CanSaveChoiceName.
#define SIMSMOD_OPT_SAVE_NAME   0x100

// SimsLoaderApi::optionFeatures
#define SIMSMOD_OPTF_SAVE_NAME  0x1u    // SIMSMOD_OPT_SAVE_NAME
struct SimsModOption
{
    const char *mod;            // the mod's name (ini section), e.g. "seasons"
    const char *key;            // the option's name (ini key), e.g. "season_length"
    const char *label;          // shown in the popup, e.g. "Days per season"
    const char *help;           // a longer explanation (tooltip), may be 0
    int type;                   // SIMSMOD_OPT_*
    int def;                    // default value
    int min, max, step;         // SIMSMOD_OPT_INT
    const char *const *choices; // SIMSMOD_OPT_CHOICE: the names shown
    int nChoices;
};

inline bool SimsMod_HasOptions(const struct SimsLoaderApi *api)
{
    return api->size > offsetof(SimsLoaderApi, OptionAt);
}

inline bool SimsMod_CanSaveChoiceName(const struct SimsLoaderApi *api)
{
    return api->size > offsetof(SimsLoaderApi, optionFeatures) && (api->optionFeatures & SIMSMOD_OPTF_SAVE_NAME);
}

// game builds (bits, also used by SimsMod_Games)
#define SIMSMOD_GAME_LEGACY     0x1u    // The Sims Legacy Collection 1.10.7.0 (Steam)
#define SIMSMOD_GAME_COMPLETE   0x2u    // The Sims Complete Collection (2003)
#define SIMSMOD_GAME_LEGACY_EA  0x4u    // The Sims Legacy Collection 1.10.7 (EA app): different exe layout from Steam

// The game the mod runs in (SIMSMOD_GAME_*). Loaders older than gameBuild only ever ran the Legacy Collection.
inline unsigned SimsMod_GetGame(const SimsLoaderApi *api)
{
    return api->size > offsetof(SimsLoaderApi, gameBuild) ? api->gameBuild : SIMSMOD_GAME_LEGACY;
}

#ifdef __cplusplus
// ---- calling into Sims.exe ----
// Addresses are the exe's link-time VAs (base 0x400000), as the mods' game_addr.h lists them. A mod calls
// simsmod::SetExeBase(api) first thing in SimsMod_Init; the helpers are relative to the actual base from then on.
namespace simsmod
{
    inline unsigned g_exeBase;                          // the actual base of Sims.exe (ASLR); one per mod DLL
    inline void SetExeBase(const SimsLoaderApi *api) { g_exeBase = api->exeBase; }
    inline void *Va(unsigned va) { return (void *)(va - 0x400000u + g_exeBase); }
    template <class T> inline T &Global(unsigned va) { return *(T *)Va(va); }
    // a game function by address: cdecl / thiscall. Reference parameters are passed as pointers (same ABI).
    template <class R, class... T> inline R Call(unsigned va, T... a) { return ((R(__cdecl *)(T...))Va(va))(a...); }
    template <class R, class... T> inline R ThisCall(unsigned va, const void *self, T... a)
    {
        return ((R(__thiscall *)(const void *, T...))Va(va))(self, a...);
    }
}
#endif

// A mod exports this. Return 0 on success; anything else is logged and the mod is left loaded but inactive.
typedef int (__cdecl *PFN_SimsMod_Init)(const SimsLoaderApi *api);

// Optional export: `extern "C" __declspec(dllexport) const unsigned SimsMod_Games = SIMSMOD_GAME_...;` (bits).
// Without it a mod is for the Legacy Collection only; the loader skips mods that do not list the running game.
