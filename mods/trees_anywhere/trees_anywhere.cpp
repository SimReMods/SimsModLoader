// trees_anywhere.cpp - mods\trees_anywhere_*.dll: everything in build mode's Plants category (trees, shrubs, flowers,
// ...) can be placed anywhere on the lot - in the pool, over water, on slopes, on floors and indoors.
//
// Every placement test (buy / build mode, the move tool, undo, the cursor preview) is cXObject::TestAndPlace(spec,
// false). Its surface rules come from the object's own data: the placement flags (object data 42: on floor, on terrain,
// on water, on slope, allowed on pool) and the room placement (object data 30: 1 = outside only). For a plant the mod
// sets those for the one test and puts them back after it, so the object and the save are unchanged. The rest of the
// test still runs: the lot bounds, the storey checks and the overlap test (no plant inside a wall or another object).
// Off by default: the mod options popup turns it on ("Plants anywhere", saved in mods\options.ini).
#include <windows.h>
#include <stddef.h>
#include "simsmod.h"

#ifndef GAME_CC
#define GAME_CC 0
#endif
#ifndef GAME_EA
#define GAME_EA 0
#endif

namespace A
{
    enum : unsigned
    {
#define GA_FN(n, va) n = va,
#if GAME_CC
#include "game_addr_cc.h"
#elif GAME_EA
#include "game_addr_ea.h"
#else
#include "game_addr.h"
#endif
#undef GA_FN
    };
}

#if GAME_CC
#include "gen_sigs_cc.h"
#elif GAME_EA
#include "gen_sigs_ea.h"
#else
#include "gen_sigs.h"
#endif

extern "C" __declspec(dllexport) const unsigned SimsMod_Games =
    GAME_CC ? SIMSMOD_GAME_COMPLETE : GAME_EA ? SIMSMOD_GAME_LEGACY_EA : SIMSMOD_GAME_LEGACY;

static const SimsLoaderApi *s_api;
static uintptr_t s_nBase;
static void *Va(unsigned va) { return (void *)(va - 0x400000 + s_nBase); }

// the game's classes, only the fields the mod uses: GA_F(off, type, name) puts `name` at byte offset `off` (a struct of
// `off` padding bytes, then the field); the structs share one anonymous union, so each field sits at its own offset
#pragma warning(push)
#pragma warning(disable : 4201)     // anonymous structs
#define GA_F(off, type, name) struct { char _o_##name[off]; type name; };
#if GAME_CC
#define GA_O(legacy, cc) (cc)
#else
#define GA_O(legacy, cc) (legacy)
#endif

struct OBJD
{
    union { GA_F(0x8A, short, build_mode_type) };   // the build mode tool the object is in (4: Plants)
};

struct ObjSelector
{
    union { GA_F(0x60, OBJD *, m_pObjd) };
    ObjSelector *GetMasterSelector() { return ((ObjSelector *(__thiscall *)(void *))Va(A::ObjSelector__GetMasterSelector))(this); }
};

// cXObject: the object data (73 shorts) at +0x4A in every build, the selector at +0x120 (Complete Collection: +0x11C)
struct cXObject
{
    union
    {
        GA_F(0x86, short, m_nRoomPlacement)             // object data 30: 0 anywhere, 1 outside only, 2 inside only
        GA_F(0x9E, unsigned short, m_nPlacementFlags)   // object data 42: eObjdPlacementFlags
        GA_F(GA_O(0x120, 0x11C), ObjSelector *, m_pSelector)
    };
};

#undef GA_F
#undef GA_O
#pragma warning(pop)
static_assert(offsetof(OBJD, build_mode_type) == 0x8A, "build_mode_type");
static_assert(offsetof(ObjSelector, m_pObjd) == 0x60, "m_pObjd");
static_assert(offsetof(cXObject, m_nRoomPlacement) == 0x86, "m_nRoomPlacement");
static_assert(offsetof(cXObject, m_nPlacementFlags) == 0x9E, "m_nPlacementFlags");
static_assert(offsetof(cXObject, m_pSelector) == (GAME_CC ? 0x11C : 0x120), "m_pSelector");

static const short kBuildModePlants = 4;            // build mode's Plants category
// placement flags lifted for a plant
static const unsigned short kPlaceOnFloor = 0x1, kPlaceOnTerrain = 0x2, kPlaceOnWater = 0x4, kPlaceOnSlope = 0x100,
                            kPlaceAllowOnPool = 0x800;
static const unsigned short kPlantFlags = kPlaceOnFloor | kPlaceOnTerrain | kPlaceOnWater | kPlaceOnSlope | kPlaceAllowOnPool;

// an object of build mode's Plants category: the master selector's OBJD has build_mode_type 4 - the trees, shrubs,
// flowers, topiaries, the garden and vine plots, ... (the game's own catalog sorts by this field; tree parts and other
// multi-tile pieces carry -1 there and are read through their master).
static bool IsPlant(cXObject *pObj)
{
    ObjSelector *pSel = pObj->m_pSelector;
    ObjSelector *pMaster = pSel ? pSel->GetMasterSelector() : 0;
    return pMaster && pMaster->m_pObjd && pMaster->m_pObjd->build_mode_type == kBuildModePlants;
}

// [trees_anywhere] enabled (the options popup's "Plants anywhere"): 0 the game's rules (the default), 1 plants anywhere
static bool s_bEnabled;
static void OnOptionChanged(const char *, const char *, int nValue, void *)
{
    s_bEnabled = nValue != 0;
}

static bool(__thiscall *o_TestAndPlace)(cXObject *, void *, bool);

// cXObject::TestAndPlace(PlacementSpec *, bool bDoIt): for a Plants-category object's test, the surface rules lifted for the call
static bool __fastcall W_TestAndPlace(cXObject *pObj, void *, void *pSpec, bool bDoIt)
{
    if (bDoIt || !s_bEnabled || !IsPlant(pObj))
        return o_TestAndPlace(pObj, pSpec, bDoIt);
    unsigned short nOldFlags = pObj->m_nPlacementFlags;
    short nOldRoom = pObj->m_nRoomPlacement;
    pObj->m_nPlacementFlags = (unsigned short)(nOldFlags | kPlantFlags);
    pObj->m_nRoomPlacement = 0;
    bool bOk = o_TestAndPlace(pObj, pSpec, bDoIt);
    pObj->m_nPlacementFlags = nOldFlags;
    pObj->m_nRoomPlacement = nOldRoom;
    return bOk;
}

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
    s_nBase = (uintptr_t)GetModuleHandleA(0);
    // every function the mod calls or wraps must be the one it expects
    for (const GenSig &s : g_GenSigs)
    {
        char why[160] = "";
        if (!api->SigCheck(&s.sig, why, sizeof why))
        {
            api->Log("[trees_anywhere] 0x%06x: SIGNATURE MISMATCH (%s): nothing patched", s.va, why);
            return 2;
        }
    }
    const GenSig *pSig = FindSig(A::cXObject__TestAndPlace);
    if (!pSig || !api->Detour("cXObject__TestAndPlace", &pSig->sig, (void *)&W_TestAndPlace, (void **)&o_TestAndPlace) ||
        !o_TestAndPlace)
    {
        api->Log("[trees_anywhere] hook failed");
        return 3;
    }
    // off until the player turns it on (no options support in the loader: stays off)
    if (SimsMod_HasOptions(api))
    {
        static const SimsModOption kTitle = { "trees_anywhere", "title", "Plants anywhere", 0, SIMSMOD_OPT_TITLE, 0, 0, 0, 0, 0, 0 };
        static const char *const kChoices[] = { "Disabled", "Enabled" };
        static const SimsModOption kEnabled = { "trees_anywhere", "enabled", "Plants anywhere",
            "Everything in Build mode's Plants category (trees, shrubs, flowers, ...) can be placed anywhere on the lot: "
            "in the pool, over water, on slopes, on floors and indoors. It still cannot overlap walls or other objects.",
            SIMSMOD_OPT_CHOICE, 0, 0, 1, 1, kChoices, 2 };
        api->RegisterOption(&kTitle, 0, 0);
        s_bEnabled = api->RegisterOption(&kEnabled, OnOptionChanged, 0) != 0;
    }
    api->Log("[trees_anywhere] hook installed; plants anywhere: %s", s_bEnabled ? "enabled" : "disabled (mod options)");
    return 0;
}

BOOL WINAPI DllMain(HINSTANCE hinst, DWORD reason, LPVOID)
{
    if (reason == DLL_PROCESS_ATTACH)
        DisableThreadLibraryCalls(hinst);
    return TRUE;
}
