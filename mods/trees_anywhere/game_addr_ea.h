// game_addr_ea.h - every Sims.exe address the trees_anywhere mod uses in the Legacy Collection from the EA app
// (link-time VAs, base 0x400000). GA_FN(name, va): a function ("A__B" is A::B). gen_sigs_ea.h holds its signature.

// the function the mod wraps (detoured at its entry): every placement test of an object (buy / build mode, the move
// tool, undo, the cursor preview) goes through it, as CanPlace / UserCanPlace -> TestAndPlace(spec, false)
GA_FN(cXObject__TestAndPlace,                       0x53d930)    // bool (PlacementSpec *, bool bDoIt), thiscall
// called to tell a Plants-category object (its master's OBJD)
GA_FN(ObjSelector__GetMasterSelector,               0x596510)    // ObjSelector *(), thiscall
