@echo off
rem Builds build\eyedropper_steam.dll (Legacy Collection from Steam), build\ea\eyedropper_ea.dll (Legacy Collection from the EA app)
rem and, when game_addr_cc.h is present, build\cc\eyedropper_cc.dll (Complete Collection).
rem Run from the "x86 Native Tools Command Prompt for VS".
setlocal
cd /d "%~dp0"
if not exist build mkdir build
cl /nologo /Brepro /c /MT /GS /EHsc /O2 /Oy- /std:c++17 /W3 /I..\..\include /wd4996 /Fobuild\ eyedropper.cpp || exit /b 1
link /nologo /Brepro /DLL /MACHINE:X86 /OPT:REF /OPT:ICF /OUT:build\eyedropper_steam.dll build\eyedropper.obj kernel32.lib user32.lib || exit /b 1
echo built build\eyedropper_steam.dll
if not exist build\ea mkdir build\ea
cl /nologo /Brepro /c /MT /GS /EHsc /O2 /Oy- /std:c++17 /W3 /I..\..\include /wd4996 /DGAME_EA=1 /Fobuild\ea\ eyedropper.cpp || exit /b 1
link /nologo /Brepro /DLL /MACHINE:X86 /OPT:REF /OPT:ICF /OUT:build\ea\eyedropper_ea.dll build\ea\eyedropper.obj kernel32.lib user32.lib || exit /b 1
echo built build\ea\eyedropper_ea.dll
if not exist game_addr_cc.h (
    echo skipped build\cc\eyedropper_cc.dll: game_addr_cc.h not present
    exit /b 0
)
rem Complete Collection: built with the small runtime and standard library in ..\..\rt98 in place of Visual
rem Studio's, so the one DLL runs on Windows 98 / XP as well as on newer Windows (..\..\rt98\README.md)
if not exist build\cc mkdir build\cc
cl /nologo /Brepro /c /O2 /Oy- /std:c++17 /W3 /I..\..\include /wd4996 /Zl /GS- /EHs-c- /GR- /Zc:threadSafeInit- /arch:IA32 /I..\..\rt98\include /DSIMSMOD_98=1 /DGAME_CC=1 /Fobuild\cc\ eyedropper.cpp ..\..\rt98\rt98.cpp || exit /b 1
link /nologo /Brepro /DLL /MACHINE:X86 /NODEFAULTLIB /ENTRY:_DllMainCRTStartup /OPT:REF /OPT:ICF /OUT:build\cc\eyedropper_cc.dll build\cc\eyedropper.obj build\cc\rt98.obj kernel32.lib user32.lib || exit /b 1
editbin /nologo /SUBSYSTEM:WINDOWS,4.0 /OSVERSION:4.0 build\cc\eyedropper_cc.dll >nul 2>&1
echo built build\cc\eyedropper_cc.dll
