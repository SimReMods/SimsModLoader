@echo off
rem Builds build\catalog_badges_steam.dll (the Legacy Collection from Steam), build\ea\catalog_badges_ea.dll (the EA app)
rem and build\cc\catalog_badges_cc.dll (the Complete Collection).
rem Run from the "x86 Native Tools Command Prompt for VS".
setlocal
cd /d "%~dp0"
if not exist build mkdir build
cl /nologo /Brepro /c /MT /GS /EHsc /O2 /Oy- /std:c++17 /W3 /I..\..\include /wd4996 /Fobuild\ catalog_badges.cpp || exit /b 1
link /nologo /Brepro /DLL /MACHINE:X86 /OPT:REF /OPT:ICF /OUT:build\catalog_badges_steam.dll build\catalog_badges.obj kernel32.lib user32.lib || exit /b 1
echo built build\catalog_badges_steam.dll
if not exist build\ea mkdir build\ea
cl /nologo /Brepro /c /MT /GS /EHsc /O2 /Oy- /std:c++17 /W3 /I..\..\include /wd4996 /DGAME_EA=1 /Fobuild\ea\ catalog_badges.cpp || exit /b 1
link /nologo /Brepro /DLL /MACHINE:X86 /OPT:REF /OPT:ICF /OUT:build\ea\catalog_badges_ea.dll build\ea\catalog_badges.obj kernel32.lib user32.lib || exit /b 1
echo built build\ea\catalog_badges_ea.dll
rem Complete Collection: built with the small runtime and standard library in ..\..\rt98 in place of Visual Studio's,
rem so the one DLL runs on Windows 98 / XP as well as on newer Windows (..\..\rt98\README.md)
if not exist build\cc mkdir build\cc
cl /nologo /Brepro /c /O2 /Oy- /std:c++17 /W3 /I..\..\include /wd4996 /Zl /GS- /EHs-c- /GR- /Zc:threadSafeInit- /arch:IA32 /I..\..\rt98\include /DSIMSMOD_98=1 /DGAME_CC=1 /Fobuild\cc\ catalog_badges.cpp ..\..\rt98\rt98.cpp || exit /b 1
link /nologo /Brepro /DLL /MACHINE:X86 /NODEFAULTLIB /ENTRY:_DllMainCRTStartup /OPT:REF /OPT:ICF /OUT:build\cc\catalog_badges_cc.dll build\cc\catalog_badges.obj build\cc\rt98.obj kernel32.lib user32.lib || exit /b 1
editbin /nologo /SUBSYSTEM:WINDOWS,4.0 /OSVERSION:4.0 build\cc\catalog_badges_cc.dll >nul 2>&1
echo built build\cc\catalog_badges_cc.dll
