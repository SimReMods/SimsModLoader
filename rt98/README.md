# rt98 - a small runtime for Windows 98 builds

Visual Studio 2022 builds use Visual Studio's C/C++ runtime, which calls Windows functions that Windows 98 does not
have (`EncodePointer`, `FlsAlloc`, `InitializeCriticalSectionEx`, ...). Windows 98 refuses to load a DLL whose imports
it cannot find, so such a DLL never runs there. `rt98.cpp` takes the runtime's place: only Windows 95 functions, and
just what the loader and the mods use (see the list at the top of the file).

The Windows 98 loader is `modloader\build\98\gimex.dll`: Windows 98 hands every program the system's `winmm.dll`, but
it loads the game's own `gimex.dll` from the game folder. Install: rename the game's `gimex.dll` to `gimex_orig.dll`,
put the loader's `gimex.dll` and the `mods` folder next to `Sims.exe`. Only the Complete Collection (2003) runs on 98.
The same files also work on newer Windows.

## Building a mod for Windows 98

Compile `rt98.cpp` with the mod and link without Visual Studio's libraries:

```
cl /c /O2 /std:c++17 /Zl /GS- /EHs-c- /arch:IA32 mymod.cpp ..\..\rt98\rt98.cpp
link /DLL /NODEFAULTLIB /ENTRY:_DllMainCRTStartup mymod.obj rt98.obj kernel32.lib user32.lib
editbin /SUBSYSTEM:WINDOWS,4.0 /OSVERSION:4.0 mymod.dll
```

- `/Zl` and `/NODEFAULTLIB`: no Visual Studio runtime; `rt98.cpp` provides the pieces instead.
- `/EHs-c-`: no C++ exceptions (the runtime has no exception support), and no C++ standard library containers.
- `/arch:IA32`: x87 floating point; many CPUs of the Windows 98 years have no SSE2.
- `editbin`: marks the DLL as a Windows 4.0 binary (the linker only writes 6.0 and warns about 4.0; editbin's
  warning is harmless).

`mods\example_mod\build.bat` builds `build\98\example_mod.dll` this way. Check a build with
`dumpbin /imports`: everything listed has to exist on Windows 98.
