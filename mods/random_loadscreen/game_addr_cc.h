// game_addr_cc.h - every Complete Collection (2003, VC6) Sims.exe address the random_loadscreen mod uses (link-time VAs,
// base 0x400000, no relocations). The loading screen picture is found by name here: Image_LoadById builds its path with
// Path_BuildInstallPath and opens it either through Texture_LoadFromBmpFile or through cTSBufferBMPProxy, so the path is
// changed where it is built.
#pragma once

// ---- functions the mod wraps (detoured at their entry) ----
GA_FN(Path_BuildInstallPath,                        0x4ee9ce)    // void (const char *pszSubDir, const char *pszLeaf, StringBuffer *pOut)
GA_FN(cTSSnd__SetSoundFile_sz,                      0x5f8725)    // bool (const char *pszFile, unsigned long nLen, SndStreamingType), thiscall
