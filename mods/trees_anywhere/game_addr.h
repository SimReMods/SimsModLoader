// game_addr.h - every Sims.exe address the trees_anywhere mod uses (link-time VAs, base 0x400000; Legacy Collection
// 1.10.7.0, Steam). GA_FN(name, va): a function ("A__B" is A::B). gen_sigs.h holds its 16-byte signature.

// the function the mod wraps (detoured at its entry): every placement test of an object (buy / build mode, the move
// tool, undo, the cursor preview) goes through it, as CanPlace / UserCanPlace -> TestAndPlace(spec, false)
GA_FN(cXObject__TestAndPlace,                       0x53d910)    // bool (PlacementSpec *, bool bDoIt), thiscall
// called to tell a Plants-category object (its master's OBJD)
GA_FN(ObjSelector__GetMasterSelector,               0x5964a0)    // ObjSelector *(), thiscall
