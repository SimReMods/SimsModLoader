// game_addr.h - every Sims.exe address the catalog_badges mod uses (The Sims Legacy Collection from Steam; link-time VAs,
// base 0x400000). Names are the game's ("A__B" is A::B). gen_sigs.h holds the 16-byte signature of each function the
// mod wraps (tools/gen_sigs.py checks this table against the exe and writes it).
//
//   GA_FN(name, va)    a function
#pragma once

// ---- functions the mod wraps (detoured at their entry) ----
// each file the folder scan or a new download adds: its objects and their full source category. It is the only caller
// of AddSelector (which keeps only two bits of the category); Seasons wraps AddSelector itself, and two detours cannot
// share one entry
GA_FN(ObjectFolder__AddAllSelectors,                0x5719f0)    // (const StackString<260> &path, int nSourceCategory)
// a catalog thumbnail button's foreground (ProductButton vtable slot 101): the badge is drawn after it
GA_FN(ProductButton__ForegroundBlt,                 0x535a80)

// ---- functions the mod calls ----
GA_FN(ObjSelector__GetGUID,                         0x5963c0)
GA_FN(Graphics_GetCurrentTarget,                    0x6d8050)    // RenderDevice *()
GA_FN(RenderDevice__GetCurrentState,                0x7376b0)    // RenderPassState *(), thiscall
GA_FN(Texture_LoadWithDecoder,                      0x739b10)    // RefHandle<ImageRes> (RenderDevice *, ImageDataSrc *, const TexLoadOptions *)
GA_FN(Canvas__DrawTexturedQuad_2,                   0x409b70)    // Canvas::DrawTexturedQuad<2>
