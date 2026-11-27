Mod loader {VERSION} for Windows 98 / XP - The Sims Complete Collection (2003).

The mod zips come with a mod loader (winmm.dll) that needs Windows 7 or newer. On Windows 98 or XP use this loader
instead: gimex_loader.dll. It takes the place of the game's own gimex.dll and passes everything on to it.

These mods work with it (their Complete Collection zips, the files ending in _cc): Seasons, Eyedropper, Visit Lots.

Install:
1. Install the mod from its Complete Collection zip as its README says.
2. Delete winmm.dll from the game folder (the one with Sims.exe). On Windows XP the game does not start while it is
   there; on Windows 98 it is not needed.
3. In the game folder, rename gimex.dll to gimex_orig.dll.
4. Copy gimex_loader.dll from this zip into the game folder and rename it to gimex.dll.
The game folder then has gimex.dll (this loader), gimex_orig.dll (the game's own) and the mods folder.

A later mod zip again contains winmm.dll: skip it (or delete it again) when installing.

Uninstall: delete gimex.dll and rename gimex_orig.dll back to gimex.dll.

The loader also works on newer Windows. Use one loader only: if winmm.dll and this one are both in the game folder,
the second to start only passes its calls on and the mods load once.

If you report a problem, attach mod.log from the game folder.
