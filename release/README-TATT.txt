Type attribute table fix {VERSION} for The Sims Legacy Collection (Steam, EA app) and The Sims Complete Collection
(2003).

Stops a crash when a neighborhood loads (at the start, or when you leave a lot) after an object was uninstalled.
Some objects keep extra data in the neighborhood file (Neighborhood.iff). When such an object is removed, the game
still finds that data in neighborhoods saved before, and crashes reading it. With this mod the game skips it instead,
and the next save leaves it out. Nothing else changes: the mod changes no files, only how the game reads that one
table.

Keep it installed after you remove a mod or object, at least until you have saved every neighborhood once.

Install: extract this zip into the game folder (the one with Sims.exe), keeping the folder structure:
  winmm.dll                                 the mod loader (a proxy of the system winmm.dll)
  mods\util_tatt_outofbounds_steam.dll      the mod for the Legacy Collection from Steam
  mods\util_tatt_outofbounds_ea.dll         the mod for the Legacy Collection from the EA app
  mods\util_tatt_outofbounds_cc.dll         the mod for the Complete Collection
The loader loads the one for your game and skips the other two, so you can keep all three.

Windows 98 / XP (Complete Collection): winmm.dll needs Windows 7 or newer. Install this zip, then follow the README
of modloader_98_xp.zip (the loader for older Windows).

Uninstall: delete these files from the game folder:
  winmm.dll                (keep it if another mod in the mods folder uses it)
  mods\util_tatt_outofbounds_steam.dll
  mods\util_tatt_outofbounds_ea.dll
  mods\util_tatt_outofbounds_cc.dll
  mod.log (if present)
Then delete the mods folder if nothing else is in it.

If you report a problem, attach mod.log from the game folder.
