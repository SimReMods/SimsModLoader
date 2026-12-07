// generated from game_addr.h and the Steam Legacy Collection Sims.exe: one 16-byte signature per entry (relocmask: bytes
// that are relocated dwords), the number of bytes the mod overwrites, and the original instructions there.
// cXObject__TestAndPlace: 13 bytes, the relocated dword at +13 (mov esi, [g_...]) does not fit in 16
#pragma once
struct GenSig { unsigned va; unsigned char patchLen; OrigSig sig; };
static const GenSig g_GenSigs[] = {
    { 0x53d910, 0, { 0x13d910, 13, { 0x55, 0x8b, 0xec, 0x83, 0xec, 0x58, 0x53, 0x8b, 0x5d, 0x08, 0x56, 0x8b, 0x35, 0x00, 0x00, 0x00 }, 0x0000 } },   // cXObject__TestAndPlace: push ebp | mov ebp, esp | sub esp, 0x58 | push ebx | mov ebx, dword ptr [ebp + 8] | push esi | mov esi, ...
    { 0x5964a0, 0, { 0x1964a0, 16, { 0x56, 0x8b, 0xf1, 0x8b, 0x86, 0x8c, 0x00, 0x00, 0x00, 0x85, 0xc0, 0x75, 0x12, 0x8b, 0x8e, 0x80 }, 0x0000 } },   // ObjSelector__GetMasterSelector: push esi | mov esi, ecx | mov eax, dword ptr [esi + 0x8c] | test eax, eax | jne 0x5964bf
};
