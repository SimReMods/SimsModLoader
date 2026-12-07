// exe_identity.h - the game builds this loader knows: PE identity, entry point bytes, .text range and hash
#pragma once
#include "simsmod.h"

// .text bytes other tools are known to patch, in the exe file or in memory: left out of the hash (hashed as 0), so the game is
// still recognised with them changed. Nothing of ours may hook or SigCheck these bytes.
struct FreeBytes
{
    unsigned rva;                       // relative to the link-time base 0x400000
    unsigned len;
};

struct GameBuild
{
    unsigned id;                        // SIMSMOD_GAME_*
    const char *pszName;
    unsigned timestamp, checksum, sizeOfImage;
    unsigned textRva, textSize;
    unsigned long long textFnv64;       // FNV-1a 64 of .text once it is runnable, reloc sites zeroed
    OrigSig oep;                        // entry point bytes (Legacy: present only after the Steam stub decrypted .text)
    unsigned relocRva, relocSize;       // reloc table for the hash mask; 0 = the PE header's (EA: the header points at
                                        // the OOA stub's own table, the game's is the .reloc section)
    const FreeBytes *pFree;             // bytes hashed as 0 (0: none)
    unsigned nFree;
};

// The Complete Collection: the Sims 1 Complete Collection Widescreen Patcher (github.com/FaithBeam/
// Sims-1-Complete-Collection-Widescreen-Patcher) writes the resolution into cSimsApp::PreFrameWorkInit
// (mov [ebp-10h],800 / mov [ebp-20h],600) and, for "enable all cheats", NOPs the jnz in
// cTSCheatCodeManager::AllowCheat (75 04 -> 90 90).
static const FreeBytes g_CompleteFree[] = {
    { 0x0f485bu, 2 },                   // 0x4f485b width (800)
    { 0x0f4862u, 2 },                   // 0x4f4862 height (600)
    { 0x1e6995u, 2 },                   // 0x5e6995 jnz in AllowCheat
};

// The Legacy Collection: Sims1LegacyCollectionHacks (github.com/FaithBeam/Sims1LegacyCollectionHacks), "debug cheats",
// finds 80 7B 4C 00 75 43 (cmp byte [ebx+4Ch],0 / jnz: AllowCheat inlined into cTSCheatCodeManager::RegisterCheat) and
// turns the jnz into a jmp (75 -> EB), in memory. Same spot, RegisterCheat+0x69, in both builds.
static const FreeBytes g_LegacyFree[] = {
    { 0x2e7029u, 1 },                   // 0x6e7029 jnz in RegisterCheat
};
static const FreeBytes g_LegacyEaFree[] = {
    { 0x575459u, 1 },                   // 0x975459 jnz in RegisterCheat
};

static const GameBuild g_GameBuilds[] = {
    { SIMSMOD_GAME_LEGACY, "The Sims Legacy Collection 1.10.7.0 (Steam)",
      0x67e72e1bu, 0x006ce782u, 0x00702000u, 0x001000u, 0x579ac3u, 0xc139fb66251f2349ull,   // g_LegacyFree as 0
      { 0x3a8a86u, 16, { 0xe8, 0x40, 0x0b, 0x00, 0x00, 0xe9, 0x35, 0xfe, 0xff, 0xff, 0x8b, 0x44, 0x24, 0x08, 0x8b, 0x4c }, 0x0000 }, 0, 0,
      g_LegacyFree, sizeof g_LegacyFree / sizeof g_LegacyFree[0] },
    { SIMSMOD_GAME_LEGACY_EA, "The Sims Legacy Collection 1.10.7 (EA app)",
      0x67e72d66u, 0x00a6de54u, 0x00aa3000u, 0x001000u, 0x85ce63u, 0x36eb878521b93075ull,   // g_LegacyEaFree as 0
      { 0x637fc6u, 16, { 0xe8, 0x90, 0x0d, 0x00, 0x00, 0xe9, 0x35, 0xfe, 0xff, 0xff, 0x8b, 0x44, 0x24, 0x08, 0x8b, 0x4c }, 0x0000 },
      0xa42000u, 0x5f0b8u, g_LegacyEaFree, sizeof g_LegacyEaFree / sizeof g_LegacyEaFree[0] },
    { SIMSMOD_GAME_COMPLETE, "The Sims Complete Collection (2003)",
      0x3f735f2bu, 0x00000000u, 0x0030d39eu, 0x001000u, 0x263b29u, 0x7cda537c76b3d0ccull,   // g_CompleteFree as 0
      { 0x238274u, 16, { 0x55, 0x8b, 0xec, 0x6a, 0xff, 0x68, 0x60, 0x93, 0x68, 0x00, 0x68, 0xd0, 0x83, 0x63, 0x00, 0x64 }, 0x0000 }, 0, 0,
      g_CompleteFree, sizeof g_CompleteFree / sizeof g_CompleteFree[0] },
};
