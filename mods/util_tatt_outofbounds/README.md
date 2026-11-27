# util_tatt_outofbounds - a bounds check for the neighborhood's type attribute table (SimsModLoader mod)

`Neighborhood.iff` holds a `TATT` chunk: one record per object that has type attributes (a GUID and its values). The
game streams it with one function for save and load. Before each record it takes the GUID from its own block list,
`m_TypeAttrBlocks[i]`, and on load that GUID is overwritten right away by the one in the file. The index is not
checked: a neighborhood saved with more records than the game now builds (an object with type attributes that was
uninstalled, such as Seasons' Help System `0x70AD9D45`) reads past the end of the list and crashes on load.

The mod replaces those instructions with a stub that does the same, but uses GUID 0 when `i` is past the end of the
list. GUID 0 has no block, so the record goes through the game's own path for unknown GUIDs: it is read into a scratch
buffer, skipped, and left out of the next save. mod.log gets a line for each skipped record (the first 20).

## Builds

| build | function | patched | resumes at |
|---|---|---|---|
| `util_tatt_outofbounds_steam.dll` | `SimpleReconObject<ObjectFolder>::DoStream` 0x572890 | 0x572910, 21 bytes | 0x572925 |
| `util_tatt_outofbounds_ea.dll` | the same, 0x572910 | 0x572990, 21 bytes | 0x5729a5 |
| `util_tatt_outofbounds_cc.dll` | `ObjectFolder::DoStream` 0x43e1d5 | 0x43e22f, 22 bytes | 0x43e245 |

The patched bytes are checked before anything is written; on a mismatch the mod logs it and stays off. The
Complete Collection build uses the small runtime in `..\..\rt98`, so it runs on Windows 98 / XP as well.

## Build

From the "x86 Native Tools Command Prompt for VS": `build.bat`.
