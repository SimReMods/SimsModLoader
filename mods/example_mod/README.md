# example_mod

The smallest mod: when the loader starts it, it logs a line to `mod.log` and shows a message box.

Build (x86 Native Tools Command Prompt): `build.bat` -> `build\example_mod.dll`. It includes the loader
interface from `include\simsmod.h` at the top of the repository; copy that next to `example_mod.cpp` to build the
mod outside the repository.
Install: copy it to `<game folder>\mods\`.
