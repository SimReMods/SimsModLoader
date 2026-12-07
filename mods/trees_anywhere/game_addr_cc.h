// game_addr_cc.h - every Sims.exe address the trees_anywhere mod uses in the Complete Collection (2003 exe, TimeDateStamp
// 0x3f735f2b; link-time VAs, base 0x400000, no relocations). Names and addresses from the 2003 decomp's
// ida/cc_functions.json. gen_sigs_cc.h holds the 16-byte signatures.

// the function the mod wraps (detoured at its entry): CanPlace / UserCanPlace -> TestAndPlace(spec, false), as in Legacy
GA_FN(cXObject__TestAndPlace,                       0x432a70)    // bool (PlacementSpec *, bool bDoIt), thiscall
// called to tell a Plants-category object (its master's OBJD)
GA_FN(ObjSelector__GetMasterSelector,               0x4573f9)    // ObjSelector *(), thiscall
