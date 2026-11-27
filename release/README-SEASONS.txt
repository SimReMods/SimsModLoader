Seasons mod {VERSION} for The Sims Legacy Collection (Steam, EA app) and The Sims Complete Collection (2003) - the
engine part of "The Sims: Seasons".

DO NOT INSTALL THIS ZIP ON YOUR OWN. IT IS NOT A COMPLETE MOD.
The files Seasons needs (objects, careers, clothes, art) and the installer are shipped in
https://github.com/SimReMods/Seasons - install Seasons from there. That installer downloads this zip itself.

What this part does: seasons and weather on normal lots (autumn leaves, snow on the ground, rain / snow / thunderstorm),
the season icon and calendar next to the funds, raincoats, umbrellas and winter clothes at the door, snow locations for
Seasons objects, the ExpansionPack8 objects folder and the extra careers of ExpansionPack8\SeasonsCareers.iff.

Contents:
  winmm.dll                     the mod loader (a proxy of the system winmm.dll)
  mods\seasons_steam.dll        the mod for the Legacy Collection from Steam
  mods\seasons_ea.dll           the mod for the Legacy Collection from the EA app
  mods\seasons_cc.dll           the mod for the Complete Collection
The loader loads the one for the running game and skips the other two.
  mods\seasons_autoupdater.dll  at start, checks GitHub for a newer Seasons release and offers to open its download
                                page - only if autoupdater.txt is in the game folder (the installer creates it when
                                the player opts in), and only on Windows 7 or newer
