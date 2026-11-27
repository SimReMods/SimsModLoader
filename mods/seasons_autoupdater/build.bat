@echo off
rem Builds build\seasons_autoupdater.dll, one DLL for every game (no game code is patched). Built with the small runtime
rem in ..\..\rt98 in place of Visual Studio's, so it loads on Windows 98 / XP too (where it only logs that it cannot check).
rem Run from the "x86 Native Tools Command Prompt for VS".
setlocal
cd /d "%~dp0"
if not exist build mkdir build
cl /nologo /Brepro /c /O2 /Oy- /std:c++17 /W3 /I..\..\include /Zl /GS- /EHs-c- /GR- /Zc:threadSafeInit- /arch:IA32 /I..\..\rt98\include /DSIMSMOD_98=1 /Fobuild\ seasons_autoupdater.cpp ..\..\rt98\rt98.cpp || exit /b 1
link /nologo /Brepro /DLL /MACHINE:X86 /NODEFAULTLIB /ENTRY:_DllMainCRTStartup /OPT:REF /OPT:ICF /OUT:build\seasons_autoupdater.dll build\seasons_autoupdater.obj build\rt98.obj kernel32.lib user32.lib shell32.lib wininet.lib || exit /b 1
editbin /nologo /SUBSYSTEM:WINDOWS,4.0 /OSVERSION:4.0 build\seasons_autoupdater.dll >nul 2>&1
echo built build\seasons_autoupdater.dll
