// game_addr_cc.h - every Complete Collection (2003, VC6) Sims.exe address the mod_options mod uses (link-time VAs, base
// 0x400000, no relocations). GA_FN entries are signature-checked (gen_sigs_cc.h) before anything is patched; GA_DATA
// entries are globals read through their address.

// ---- the function the mod wraps (detoured at its entry) ----
GA_FN(cWinOptions__Init,                            0x513f10)    // virtual: builds the Options panel's controls

// ---- functions the mod calls ----
GA_FN(operator_new,                                 0x634c43)    // the exe's heap (windows the game deletes)
GA_FN(cTSWin__cTSWin,                               0x5dbd68)    // 0xD4 bytes
GA_FN(cTSWin__GetChildWindowFromID,                 0x5dc6f2)
GA_FN(cTSWin__SetToolTipsText,                      0x5dd9c8)    // (const cTSString &)
GA_FN(cTSWinBtn__cTSWinBtn,                         0x5e372a)    // 0x194 bytes
GA_FN(cTSWinBtn__SetFont,                           0x5e4071)    // (cITSFont *)
GA_FN(cTSWinBtn__SetTextAlignment,                  0x5e4ada)    // 0 left, 1 centre, 2 right
GA_FN(cTSFrameWork_CtrlMgr,                         0x5e7743)    // the control manager: dialog art and controls
GA_FN(cTSWinCheck__cTSWinCheck,                     0x5e4ba8)    // 0xE8 bytes
GA_FN(cTSWinCheck__SetImage,                        0x5e4f47)    // (cTSBuffer *): not owned
GA_FN(cTSWinCheck__SetChecked,                      0x5e4f65)    // (bool)
GA_FN(cTSWinCheck__GetState,                        0x5e4f8d)
GA_FN(Image_LoadById,                               0x5a5631)    // cdecl (id, cTSBuffer **, 4)
GA_FN(cTSString__cTSString,                         0x5d4956)    // std::string(const char *), 12 bytes
GA_FN(cTSString___cTSString,                        0x5b8770)
GA_FN(cTSBuffer__MakeNativeColor,                   0x5dfe3b)    // (r, g, b) -> 16-bit pixel

// ---- globals ----
GA_DATA(g_pSimsApp,                                 0x6f2a08)    // cSimsApp *; its lot view (cDDDSimsView *) at +0x84
GA_DATA(g_apFontBySize,                             0x6f2a74)    // cITSFont *[]; the Options panel's text is [9]
GA_DATA(g_nTransparentColor,                        0x6f2a64)    // the colour key of the UI images
