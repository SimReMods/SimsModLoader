# trees_anywhere - Build mode plants placeable anywhere (SimsModLoader mod)

Everything in Build mode's Plants category (trees, shrubs, flowers, topiaries, ...) can be placed anywhere on the lot:
in the pool, over water, on slopes, on floors and indoors. Plants still cannot overlap walls or other objects, or go
past the edge of the lot. Off by default: the mod options popup ("Plants anywhere": Disabled / Enabled) turns it on,
saved in `mods\options.ini` as `[trees_anywhere] enabled`.

Builds: `trees_anywhere_steam.dll` (Legacy Collection from Steam), `ea\trees_anywhere_ea.dll` (Legacy Collection from
the EA app), `cc\trees_anywhere_cc.dll` (Complete Collection, 2003; built with rt98, so it also runs on Windows 98 / XP).

## How it works

Every placement test (buy / build mode, the move tool, undo, the cursor preview) is `cXObject::TestAndPlace(spec,
false)` (Steam 0x53d910, EA 0x53d930, Complete Collection 0x432a70). Its surface rules come from the object's own data:
the placement flags (object data 42: on floor, on terrain, on water, on slope, allowed on pool) and the room placement
(object data 30: 1 = outside only). For an object whose master OBJD has `build_mode_type` 4 (the Plants category) the
mod sets those for the one test and puts them back after it, so the object and the save are unchanged. The rest of the
test still runs: the lot bounds, the storey checks and the overlap test.

## Build

`build.bat` from the "x86 Native Tools Command Prompt for VS".
