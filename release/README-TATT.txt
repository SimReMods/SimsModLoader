Type attribute table fix {VERSION} for {GAME}.
THIS ZIP IS ONLY FOR {GAME_UPPER}. For another version of the game download that version's zip{CRACKED}.

Stops a crash when a neighborhood loads (at the start, or when you leave a lot) after an object was uninstalled.
Some objects keep extra data in the neighborhood file (Neighborhood.iff). When such an object is removed, the game
still finds that data in neighborhoods saved before, and crashes reading it. With this mod the game skips it instead,
and the next save leaves it out. Nothing else changes: the mod changes no files, only how the game reads that one
table.

Keep it installed after you remove a mod or object, at least until you have saved every neighborhood once.

Install: extract this zip into the game folder (the one with Sims.exe), keeping the folder structure:
  winmm.dll                 the mod loader (a proxy of the system winmm.dll)
  mods\{DLL}       the mod

Uninstall: delete these files from the game folder:
  winmm.dll                (keep it if another mod in the mods folder uses it)
  mods\{DLL}
  mod.log (if present)
Then delete the mods folder if nothing else is in it.

{WIN98XP}If you report a problem, attach mod.log from the game folder.
