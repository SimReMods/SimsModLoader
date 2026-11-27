// util_tatt_outofbounds.cpp - mods\util_tatt_outofbounds_steam.dll / _ea.dll / _cc.dll: a bounds check for the
// neighborhood's type attribute table ('TATT' in Neighborhood.iff).
//
// The game streams the table with one function for save and load. Before reading each record it takes the record's
// GUID from its own block list, m_TypeAttrBlocks[i], and on load that GUID is then overwritten by the one in the
// file. The list is indexed without a check: a neighborhood saved with more records than the game now builds (an
// object with type attributes that was uninstalled, e.g. Seasons' Help System) reads past the end of the list and
// crashes when it loads.
//
// The mod replaces those few instructions with a stub that does the same, but uses GUID 0 when i is past the end of
// the list. GUID 0 has no block, so the record goes through the game's own path for unknown GUIDs: it is read into a
// scratch buffer, skipped, and left out of the next save. Everything else is unchanged.
#include <windows.h>
#include <string.h>
#include "simsmod.h"

#ifndef GAME_CC
#define GAME_CC 0
#endif
#ifndef GAME_EA
#define GAME_EA 0
#endif

extern "C" __declspec(dllexport) const unsigned SimsMod_Games =
    GAME_CC ? SIMSMOD_GAME_COMPLETE : GAME_EA ? SIMSMOD_GAME_LEGACY_EA : SIMSMOD_GAME_LEGACY;

static const SimsLoaderApi *s_api;
static unsigned s_resume;           // the instruction after the patched ones (actual address)
static int s_nSkipped;

// The patched instructions, checked before anything is written. Link-time VAs (base 0x400000).
#if GAME_CC
// ObjectFolder::DoStream 0x43e1d5: esi = this, i at [ebp-8], pBuf at [ebp+8], nKey at [ebp-14h]
//   43e22f  mov eax,[esi+1250h] / mov ecx,[ebp-8] / push 1 / mov eax,[eax+ecx*4] / mov ecx,[ebp+8] / mov eax,[eax]
//           mov [ebp-14h],eax
static const unsigned kSite = 0x43e22f, kLen = 22;
static const OrigSig kSig1 = { kSite - 0x400000, 16,
    { 0x8b, 0x86, 0x50, 0x12, 0x00, 0x00, 0x8b, 0x4d, 0xf8, 0x6a, 0x01, 0x8b, 0x04, 0x88, 0x8b, 0x4d }, 0 };
static const OrigSig kSig2 = { kSite + 16 - 0x400000, 6, { 0x08, 0x8b, 0x00, 0x89, 0x45, 0xec }, 0 };
#else
// SimpleReconObject<ObjectFolder>::DoStream (Steam 0x572890, EA app 0x572910): edi = this, i in ebx, pBuf in esi,
// nKey at [ebp-118h]
//   mov eax,[edi+1250h] / mov ecx,esi / push 1 / mov eax,[eax+ebx*4] / mov eax,[eax] / mov [ebp-118h],eax
static const unsigned kSite = GAME_EA ? 0x572990 : 0x572910, kLen = 21;
static const OrigSig kSig1 = { kSite - 0x400000, 16,
    { 0x8b, 0x87, 0x50, 0x12, 0x00, 0x00, 0x8b, 0xce, 0x6a, 0x01, 0x8b, 0x04, 0x98, 0x8b, 0x00, 0x89 }, 0 };
static const OrigSig kSig2 = { kSite + 16 - 0x400000, 5, { 0x85, 0xe8, 0xfe, 0xff, 0xff }, 0 };
#endif

// called by the stub for a record past the end of the block list (all registers are saved around it)
static void __cdecl OnSkip(int i, int nBlocks)
{
    if (++s_nSkipped <= 20)
        s_api->Log("[tatt] neighborhood type attribute record %d is past the %d blocks this game builds (an uninstalled "
                   "object): skipped, and left out of the next save", i, nBlocks);
    else if (s_nSkipped == 21)
        s_api->Log("[tatt] more records skipped; not logging them any more");
}

#if GAME_CC
static __declspec(naked) void Stub()
{
    __asm {
        mov     eax, [esi + 1250h]          // m_TypeAttrBlocks.begin
        mov     ecx, [ebp - 8]              // i
        lea     edx, [eax + ecx * 4]
        cmp     edx, [esi + 1254h]          // &m_TypeAttrBlocks[i] < end?
        jae     past_end
        mov     eax, [edx]
        mov     eax, [eax]                  // m_TypeAttrBlocks[i]->m_nGuid
    store:
        mov     [ebp - 14h], eax            // nKey
        mov     ecx, [ebp + 8]              // pBuf
        push    1
        jmp     dword ptr [s_resume]
    past_end:
        pushad
        mov     eax, [esi + 1254h]
        sub     eax, [esi + 1250h]
        sar     eax, 2
        push    eax
        push    ecx
        call    OnSkip
        add     esp, 8
        popad
        xor     eax, eax                    // GUID 0: no block, the record is read and skipped
        jmp     store
    }
}
#else
static __declspec(naked) void Stub()
{
    __asm {
        mov     eax, [edi + 1250h]          // m_TypeAttrBlocks.begin
        lea     edx, [eax + ebx * 4]        // ebx = i
        cmp     edx, [edi + 1254h]          // &m_TypeAttrBlocks[i] < end?
        jae     past_end
        mov     eax, [edx]
        mov     eax, [eax]                  // m_TypeAttrBlocks[i]->m_nGuid
    store:
        mov     [ebp - 118h], eax           // nKey
        mov     ecx, esi                    // pBuf
        push    1
        jmp     dword ptr [s_resume]
    past_end:
        pushad
        mov     eax, [edi + 1254h]
        sub     eax, [edi + 1250h]
        sar     eax, 2
        push    eax
        push    ebx
        call    OnSkip
        add     esp, 8
        popad
        xor     eax, eax                    // GUID 0: no block, the record is read and skipped
        jmp     store
    }
}
#endif

extern "C" __declspec(dllexport) int __cdecl SimsMod_Init(const SimsLoaderApi *api)
{
    if (api->version != SIMSMOD_API_VERSION)
        return 1;
    s_api = api;
    char why[128];
    if (!api->SigCheck(&kSig1, why, sizeof why) || !api->SigCheck(&kSig2, why, sizeof why))
    {
        api->Log("[tatt] patch site 0x%06x does not match this Sims.exe (%s): nothing patched, the mod is off", kSite, why);
        return 2;
    }
    unsigned char *pSite = (unsigned char *)(api->exeBase + (kSite - 0x400000));
    s_resume = (unsigned)(pSite + kLen);
    unsigned char patch[kLen];
    memset(patch, 0x90, sizeof patch);              // jmp Stub, then nops up to the next instruction
    patch[0] = 0xE9;
    int rel = (int)((unsigned char *)&Stub - (pSite + 5));
    memcpy(patch + 1, &rel, 4);
    if (!api->WriteCode(pSite, patch, sizeof patch))
    {
        api->Log("[tatt] patch at 0x%06x failed", kSite);
        return 3;
    }
    api->Log("[tatt] type attribute table bounds check installed at 0x%06x", kSite);
    return 0;
}

BOOL WINAPI DllMain(HINSTANCE hinst, DWORD reason, LPVOID)
{
    if (reason == DLL_PROCESS_ATTACH)
        DisableThreadLibraryCalls(hinst);
    return TRUE;
}
