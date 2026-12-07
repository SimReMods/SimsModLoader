# random_loadscreen - the start-up loading screen and music of any pack (SimsModLoader mod)

The game shows the loading screen picture of a pack and plays that pack's loading music (`loadloop.wav`): the pack
chosen in the mod options, or a random one at every start. The picture and the music always come from the same pack.
Only the start-up loading screen changes; the travel screens (downtown, vacation, ...) stay as they are.

In the Legacy Collection the picture is shown at its own size, centred, instead of enlarged to the window.

## Options

With the `mod_options` mod, its popup has a "Loading Screen" page with "Picture and music", used from the next start.

- Random: a pack picked at random at every start.
- then every installed pack, by name: the folder name up to ` - ` (`EP3 - Hot Date` is EP3, `MyEP` is MyEP).

The default is EP8 (Random when there is no EP8 pack); without `mod_options` the mod always uses it. The choice is kept
by name in `options.ini` (`[random_loadscreen] pack=EP3`), so adding or removing packs does not change it; when the
chosen pack is removed, the default is used.

## Install

Needs the SimsModLoader `winmm.dll` in the game folder. Copy the DLL for your game into the game's `mods` folder:

| game | DLL |
|---|---|
| The Sims Legacy Collection (Steam) | `random_loadscreen_steam.dll` |
| The Sims Legacy Collection (EA app) | `random_loadscreen_ea.dll` |
| The Sims Complete Collection | `random_loadscreen_cc.dll` |

Then put the packs into `mods\random_loadscreen\`, one folder per pack, with any name:

    mods\random_loadscreen\EP3 - Hot Date\loadloop.wav
    mods\random_loadscreen\EP3 - Hot Date\setup_bmp\setup.bmp
    mods\random_loadscreen\EP3 - Hot Date\setup_bmp\Setupde.bmp     (optional: the localized pictures)

A folder counts as a pack when it has both `loadloop.wav` and `setup_bmp\setup.bmp`; any folder name works, and
missing packs are simply left out. Two packs whose names up to ` - ` are the same are offered by their whole folder
names. The localized pictures have
the game's own names (`setupde.bmp`, `setupfr.bmp`, ... as in `UIGraphics\Res_Other.RT`); a pack without the game's
language uses its `setup.bmp`. The pictures are 800x600 BMPs. With no pack the game is unchanged.

Nothing is saved: the mod changes no game file and no save data.

## Build

From the "x86 Native Tools Command Prompt for VS": `build.bat` -> `build\random_loadscreen_steam.dll`,
`build\ea\random_loadscreen_ea.dll`, `build\cc\random_loadscreen_cc.dll`.

| file | |
|---|---|
| `random_loadscreen.cpp` | the pick, the hooks, the installer |
| `game_addr.h` | every Steam address the mod uses; `gen_sigs.h` from it by `tools/gen_sigs.py` |
| `game_addr_ea.h`, `gen_sigs_ea.h` | the EA app's, by `tools/port_addrs.py` |
| `game_addr_cc.h`, `gen_sigs_cc.h` | the Complete Collection's |

## What to report

`mod.log` next to `Sims.exe`: the lines starting with `[random_loadscreen]`. A healthy start logs the number of packs, the option and the
pick, then `picture:` and `music:` with the pack's files.
