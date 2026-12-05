# mod_options - the mods' options in the game (SimsModLoader mod)

Adds a **Mods** button to the game's Options panel. It opens a popup over the lot with every option the installed
mods registered with the loader, grouped under each mod's name:

- on / off options: the Options panel's check box
- numbers: the value between previous / next arrows, which step it within its range
- choices: the choice's name between the same arrows
- **OK** saves what changed, **Cancel** drops it; all the options on one screen, one mod below another

Values are kept by the loader in `mods\options.ini` (`[mod]`, `key=value`), and each mod is told about a change when
OK is pressed. Needs a loader (`winmm.dll`) with mod options; with an older one the mod logs that and stays off.

Builds: `mod_options_steam.dll` (Legacy Collection from Steam), `ea\mod_options_ea.dll` (Legacy Collection from the
EA app), `cc\mod_options_cc.dll` (Complete Collection, 2003).

## For mod authors

Register an option in `SimsMod_Init` (after checking `SimsMod_HasOptions(api)`):

```cpp
SimsModOption o = {};
o.mod = "seasons"; o.key = "season_length"; o.label = "Days per season";
o.help = "Sim days in each season";              // tooltip on the label
o.type = SIMSMOD_OPT_INT; o.def = 5; o.min = 1; o.max = 28; o.step = 1;
int nValue = api->RegisterOption(&o, OnChange, 0);  // the saved value, or the default
```

`OnChange(mod, key, value, ctx)` runs when the value changes (OK in the popup, or `SetOption`).

## How it works

The mod wraps `cWinOptions::Init` (0x513f10) and adds, after the panel's own controls, a small window holding the
Mods button (bottom right corner of the panel, under every tab page): the button's click goes to that window, not to
the Options panel's command handler. The popup is a window on the lot view, as the game's own popups are, and is
drawn and built as the game's message boxes are: the dialog frame art, and the standard labels and push buttons the
game's control manager makes for its dialogs. The on / off options use the Options panel's check box art
(image 0x1359) and the arrows are the clothing dialog's previous / next buttons (images 0x12C / 0x12D). Every function the mod calls is
signature-checked against the exe first (`gen_sigs_cc.h`); on any mismatch nothing is patched.

## Build

`build.bat` from the "x86 Native Tools Command Prompt for VS".
