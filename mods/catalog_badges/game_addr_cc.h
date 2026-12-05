// game_addr_cc.h - every Complete Collection (2003, VC6) Sims.exe address the catalog_badges mod uses (link-time VAs, base
// 0x400000, no relocations). Same names as game_addr.h; the catalog is drawn in software here, so the Legacy renderer
// entries are replaced by the one 2003 buffer helper the badge needs.
#pragma once

// ---- functions the mod wraps (detoured at their entry) ----
// the only caller of AddSelector (called by ObjFolderScanner::ProcessOneFile and ObjectFolder::NewFileAdded)
GA_FN(ObjectFolder__AddAllSelectors,                0x43b981)    // (const StackString<260> &path, int nSourceCategory)
// ProductButton vtable entry (draws the thumbnail into the button's buffer)
GA_FN(ProductButton__ForegroundBlt,                 0x4cca1c)

// ---- functions the mod calls ----
GA_FN(ObjSelector__GetGUID,                         0x45741b)
GA_FN(cTSBuffer__MakeNativeColor,                   0x5dfe3b)    // (r, g, b) -> 16-bit pixel, thiscall
