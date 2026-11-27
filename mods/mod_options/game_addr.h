// game_addr.h - every Legacy Collection (Steam) Sims.exe address the mod_options mod uses (link-time VAs, base 0x400000;
// the loader adds the ASLR delta). GA_FN entries are signature-checked (gen_sigs.h) before anything is patched; GA_DATA
// entries are globals read through their address.

// ---- the function the mod wraps (detoured at its entry) ----
GA_FN(cWinOptions__Init,                            0x4ae3e0)    // virtual: builds the Options panel's controls

// ---- functions the mod calls ----
GA_FN(operator_new,                                 0x7a78be)    // the exe's heap (windows the game deletes)
GA_FN(cTSWin__cTSWin,                               0x6dc420)    // 0x128 bytes
GA_FN(cTSWin__GetChildWindowFromID,                 0x6ddc60)
GA_FN(cTSWin__SetToolTipsText,                      0x6def20)    // (const cTSString &)
GA_FN(cTSWinBtn__cTSWinBtn,                         0x6e81e0)    // 0x1E0 bytes
GA_FN(cTSWinBtn__SetFont,                           0x6e99b0)    // (cITSFont *)
GA_FN(cTSWinBtn__SetTextAlignment,                  0x6e9db0)    // 0 left, 1 centre, 2 right
GA_FN(cTSWinCheck__cTSWinCheck,                     0x6e84b0)    // 0x138 bytes
GA_FN(cTSWinCheck__SetImage,                        0x6e9d70)    // (cTSBufferRef) by value
GA_FN(cTSFrameWork_CtrlMgr,                         0x6e4b00)    // the control manager: dialog art and controls
GA_FN(cTSWinCheck__SetChecked,                      0x6e9b80)    // (bool)
GA_FN(cTSWinCheck__GetState,                        0x6e9030)
GA_FN(cTSWinMsgBox__TSPaint,                        0x6f91d0)    // virtual: the message box's frame (reads +0x1C, +0x174)
GA_FN(Image_LoadById,                               0x448000)    // cdecl, returns cTSBufferRef: (ret *, id, descriptor *)
GA_FN(cTSString__cTSString,                         0x6d5f10)    // std::string(const char *), 24 bytes
GA_FN(cTSString___cTSString,                        0x6d5fe0)

// ---- globals ----
GA_DATA(g_pSimsApp,                                 0xa63570)    // cSimsApp *; its lot view (cDDDSimsView *) at +0x8C
GA_DATA(g_apFontBySize,                             0xa63e38)    // cITSFont *[]; the Options panel's text is [9]
GA_DATA(g_ImageResDescriptor,                       0xa52d98)    // the image loader's descriptor (Image_LoadById's last argument)
