// game_addr.h - every Sims.exe address the random_loadscreen mod uses (The Sims Legacy Collection from Steam; link-time
// VAs, base 0x400000). Names are the game's ("A__B" is A::B). gen_sigs.h holds the 16-byte signature of each function
// (tools/gen_sigs.py checks this table against the exe and writes it).
//
//   GA_FN(name, va)    a function
//   GA_DATA(name, va)  a global
#pragma once

// ---- functions the mod wraps (detoured at their entry) ----
// every picture file; the loading screen's is UIGraphics/Logos/setup*.bmp, when the mods start before cSimsApp::InitApp
// loads it (the EA app; from Steam the splash screen already has it)
GA_FN(Texture_LoadFromFile,                         0x424550)    // cTSBufferRef (const char *pszPath, const TexLoadOptions *)
// every sound file name; cSimsApp::StartLoadMusic's is <game folder>Music/modes/load/loadloop.wav
GA_FN(cTSSnd__SetSoundFile_sz,                      0x70f250)    // bool (const char *pszFile, unsigned long nLen, SndStreamingType), thiscall

// the splash screen's picture: fitted to the window, enlarged too; an enlarged one is put back to its own size
GA_FN(cTSWinSplashScreen__SetFrame,                 0x6fc9c0)    // (int nFrame, cTSBufferRef hImage, long nDurationMs, const char *pszCaption), thiscall

// ---- functions the mod calls ----
GA_FN(StringBuffer__StringBuffer,                   0x532cf0)    // (char *pBuf, unsigned nLen, unsigned nCapacity), thiscall
GA_FN(Localized_BuildAssetPath,                     0x447ec0)    // bool (long nResId, StringBuffer *pOut): the current language's file

// ---- globals ----
GA_DATA(g_pSimsApp,                                 0xa63570)    // cSimsApp *
GA_DATA(g_ImageResDescriptor,                       0xa52d98)    // const TexLoadOptions
