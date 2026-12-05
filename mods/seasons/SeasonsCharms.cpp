// SeasonsCharms.cpp - the engine side of the four Seasons charms (spell ids 25 Make Holiday, 26 Turn of the Seasons,
// 27 Clear Skies, 28 Winter's Kiss). Their ids, recipes, ingredients and texts are data in the overridden
// Maxis iffs (ExpansionPack7/MagicMasterSpells.iff, CharmMaker.iff, GameData/magic.iff), which the game loads by name.
// The engine needs three changes:
//
//   1. The spellbook lists 26 entries instead of 22: CWinMagicBook::Init, spells case, `m_nItemCount = 22` becomes 26
//      (the kids' book and the cookbook keep 9). Entries 23..26 of MagicMasterSpells STR# 15 "Spellbook order" are
//      spell ids 25..28. (Ids 29..31 are reserved, not in the order: more entries would show empty ones.)
//   2. The Seasons charms use the charm page and "Unknown Charm": the game takes every id below 12 for a charm. The
//      tests in CWinMagicBook::GetSpellDescription, GetSpellTitle and UpdateDescription become IsCharm(id).
//   3. A family's made spells merge with OR instead of "keep the larger": Family::SaveSpellsForFamily /
//      LoadSpellsForFamily copy the Magic
//      Controller's (GUID 0xB6C90029) attributes 0..5 to / from Family::m_SpellCounts[6] (+0x14E). These are bit sets:
//      the signed "larger" lost bits whenever the two sets differed. The Legacy build never calls its
//      SaveSpellsForFamily: the live save loop is the copy inlined into Family::DoStream, patched there instead.
//
// Every site is a few instructions replaced with a jmp to a stub here; the rest of each function is the game's own.
#include <windows.h>
#include "Seasons.h"
#include "SeasonsHooks.h"

// 2: Maxis charms are ids 1..11 (spells 13..22); the Seasons charms are 25..28
static bool IsCharm(int nSpellId)
{
    return nSpellId < 12 || (nSpellId >= 25 && nSpellId <= 28);
}
static int __cdecl Q_IsCharm(int nSpellId)
{
    return IsCharm(nSpellId) ? 1 : 0;
}

// 3: dst[i] |= src[i] for the six bit-set words
static void __cdecl Q_OrSpellBits(short *pDst, const short *pSrc)
{
    if (!pDst || !pSrc)
        return;
    for (int i = 0; i < 6; i++)
        pDst[i] |= pSrc[i];
}

static void *s_vaSpellCountNext;
static void *s_vaDescCharm, *s_vaDescSpell, *s_vaTitleCharm, *s_vaTitleSpell;
static void *s_vaPageCharm, *s_vaPageSpell, *s_vaPageNext;
static void *s_vaSaveSpellsEnd, *s_vaLoadSpellsEnd;

void Seasons_CharmsInit()
{
    s_vaSpellCountNext = Va(A::MB_SpellCountNext);
    s_vaDescCharm = Va(A::MB_DescCharmYes);
    s_vaDescSpell = Va(A::MB_DescCharmNo);
    s_vaTitleCharm = Va(A::MB_TitleCharmYes);
    s_vaTitleSpell = Va(A::MB_TitleCharmNo);
    s_vaSaveSpellsEnd = Va(A::FAM_SaveSpellsEnd);
    s_vaLoadSpellsEnd = Va(A::FAM_LoadSpellsEnd);
#if GAME_CC
    s_vaPageCharm = Va(A::MB_PageCharm);
    s_vaPageSpell = Va(A::MB_PageSpell);
#else
    s_vaPageNext = Va(A::MB_PageNext);
#endif
}

#if GAME_CC
// ---- 2003 (VC6) -------------------------------------------------------------------------------------------------------

// ASM: replaces `mov dword ptr [esi+0x448], 22` (10 bytes; esi = this, m_nItemCount) in CWinMagicBook::Init's spells case.
__declspec(naked) static void S_SpellCount()
{
    __asm
    {
        mov dword ptr [esi + 0x448], 26          // 22 Maxis + 4 Seasons entries
        jmp dword ptr [s_vaSpellCountNext]
    }
}

// ASM: replaces `cmp dword ptr [ebp+0xC], 12 / push -1 / jge spell` (8 bytes) in GetSpellDescription after the "not made
// yet" test; [ebp+0xC] = the spell id. The push stays (both branches pop it); eax is free on both (a call's result next).
__declspec(naked) static void S_DescCharm()
{
    __asm
    {
        push -1
        push dword ptr [ebp + 0xC]
        call Q_IsCharm
        add esp, 4
        test eax, eax
        jz spell
        jmp dword ptr [s_vaDescCharm]
    spell:
        jmp dword ptr [s_vaDescSpell]
    }
}
// ASM: the same 8 bytes in GetSpellTitle.
__declspec(naked) static void S_TitleCharm()
{
    __asm
    {
        push -1
        push dword ptr [ebp + 0xC]
        call Q_IsCharm
        add esp, 4
        test eax, eax
        jz spell
        jmp dword ptr [s_vaTitleCharm]
    spell:
        jmp dword ptr [s_vaTitleSpell]
    }
}
// ASM: replaces `cmp dword ptr [ebp-0x10], 11 / jle charm` (6 bytes) in UpdateDescription's spells case; [ebp-0x10] =
// the selected spell id. The charm branch sets page image 1, the other 2. eax is free (the next instruction stores).
__declspec(naked) static void S_PageImage()
{
    __asm
    {
        push dword ptr [ebp - 0x10]
        call Q_IsCharm
        add esp, 4
        test eax, eax
        jz spell
        jmp dword ptr [s_vaPageCharm]
    spell:
        jmp dword ptr [s_vaPageSpell]
    }
}

// ASM: replaces the loop body `cmp dx, word ptr [ecx] / jle +3 / mov word ptr [ecx], dx` (8 bytes) in
// SaveSpellsForFamily: ecx = &m_SpellCounts[i], dx = the controller's attribute i. Back to the loop's `inc ecx`.
__declspec(naked) static void S_SaveSpells()
{
    __asm
    {
        or word ptr [ecx], dx
        jmp dword ptr [s_vaSaveSpellsEnd]
    }
}
// ASM: replaces `cmp word ptr [ecx], dx / jge +3 / mov word ptr [ecx], dx` (8 bytes) in LoadSpellsForFamily: ecx = the
// controller's attribute i, dx = m_SpellCounts[i]. Back to the loop's next instruction.
__declspec(naked) static void S_LoadSpells()
{
    __asm
    {
        or word ptr [ecx], dx
        jmp dword ptr [s_vaLoadSpellsEnd]
    }
}

#else
// ---- Legacy Collection (Steam, EA app: the same code) ---------------------------------------------------------------

// ASM: replaces `mov dword ptr [ebx+0x46C], 22` (10 bytes; ebx = this) in CWinMagicBook::Init's spells case.
__declspec(naked) static void S_SpellCount()
{
    __asm
    {
        mov dword ptr [ebx + 0x46C], 26          // 22 Maxis + 4 Seasons entries
        jmp dword ptr [s_vaSpellCountNext]
    }
}

// ASM: replaces `cmp dword ptr [ebp-0x44], 12 / lea ecx, [esi+0x1E0] / push -1 / jge spell` (14 bytes) in
// GetSpellDescription after the "not made yet" test; [ebp-0x44] = the spell id, esi = this. ecx and the push are
// redone; eax is free on both branches (a call's result next).
__declspec(naked) static void S_DescCharm()
{
    __asm
    {
        push dword ptr [ebp - 0x44]
        call Q_IsCharm
        add esp, 4
        lea ecx, [esi + 0x1E0]
        push -1
        test eax, eax
        jz spell
        jmp dword ptr [s_vaDescCharm]
    spell:
        jmp dword ptr [s_vaDescSpell]
    }
}
// ASM: the same in GetSpellTitle, whose string set is at [esi+0x324].
__declspec(naked) static void S_TitleCharm()
{
    __asm
    {
        push dword ptr [ebp - 0x44]
        call Q_IsCharm
        add esp, 4
        lea ecx, [esi + 0x324]
        push -1
        test eax, eax
        jz spell
        jmp dword ptr [s_vaTitleCharm]
    spell:
        jmp dword ptr [s_vaTitleSpell]
    }
}
// ASM: replaces `xor eax, eax / cmp ebx, 11 / setg al / inc eax / mov [edi+0x164], eax` (15 bytes) in UpdateDescription's
// spells case; ebx = the selected spell id, edi = this (m_nPageImageIndex at +0x164: 1 charm page, 2 spell page).
__declspec(naked) static void S_PageImage()
{
    __asm
    {
        push ecx
        push edx
        push ebx
        call Q_IsCharm
        add esp, 4
        pop edx
        pop ecx
        neg eax
        add eax, 2                      // charm 1, spell 2
        mov dword ptr [edi + 0x164], eax
        jmp dword ptr [s_vaPageNext]
    }
}

// ASM: replaces `mov ecx, [eax+0x2C] / movzx edx, word ptr [esi+0x14E]` (10 bytes), the start of the six unrolled steps
// in LoadSpellsForFamily; eax = the controller, esi = the family. Controller |= family, then on to the epilogue.
__declspec(naked) static void S_LoadSpells()
{
    __asm
    {
        lea edx, [esi + 0x14E]
        push edx
        push dword ptr [eax + 0x2C]
        call Q_OrSpellBits
        add esp, 8
        jmp dword ptr [s_vaLoadSpellsEnd]
    }
}
// ASM: replaces `mov ecx, [edx+0x2C] / movzx eax, word ptr [ecx]` (6 bytes), the start of the six unrolled
// compare-and-store steps of the save loop inlined into Family::DoStream; edx = the controller, edi = the family. All
// six as OR, then on to the instruction after the last step (eax / ecx / edx are reloaded there).
__declspec(naked) static void S_SaveSpells()
{
    __asm
    {
        push dword ptr [edx + 0x2C]
        lea eax, [edi + 0x14E]
        push eax
        call Q_OrSpellBits
        add esp, 8
        jmp dword ptr [s_vaSaveSpellsEnd]
    }
}
#endif

const Hook g_CharmHooks[] = {
    JMP_STUB(MB_SpellCount,                         S_SpellCount),
    JMP_STUB(MB_DescCharm,                          S_DescCharm),
    JMP_STUB(MB_TitleCharm,                         S_TitleCharm),
    JMP_STUB(MB_PageImage,                          S_PageImage),
    JMP_STUB(FAM_SaveSpells,                        S_SaveSpells),     // CC: SaveSpellsForFamily; Legacy: its copy in DoStream
    JMP_STUB(FAM_LoadSpells,                        S_LoadSpells),
};
const size_t g_nCharmHooks = sizeof g_CharmHooks / sizeof g_CharmHooks[0];
