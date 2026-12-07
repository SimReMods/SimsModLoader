@echo off
rem Builds build\multistory_steam.dll (Legacy Collection from Steam) and build\ea\multistory_ea.dll (Legacy Collection
rem from the EA app). Run from the "x86 Native Tools Command Prompt for VS 2022".
rem Generated (do not edit): ms_game_api.h, msstubs.asm, ms_patches.h; their EA ports ms_game_api_ea.h, msstubs_ea.asm,
rem ms_patches_ea.h, ms_va_ea.h come from tools/port_multistory.py.
setlocal
cd /d "%~dp0"
if not exist build mkdir build
rem Version: MOD_VERSION (e.g. 1.0.0 or v1.0.0; CI sets it from the git tag), 0.0.0 when unset.
if not defined MOD_VERSION set MOD_VERSION=0.0.0
set V=%MOD_VERSION%
if /i "%V:~0,1%"=="v" set V=%V:~1%
for /f "tokens=1-3 delims=.-+" %%a in ("%V%") do (set VMAJ=%%a& set VMIN=%%b& set VPAT=%%c)
set /a VMAJ=VMAJ+0, VMIN=VMIN+0, VPAT=VPAT+0
> build\version.h echo #define VER_MAJOR %VMAJ%
>> build\version.h echo #define VER_MINOR %VMIN%
>> build\version.h echo #define VER_PATCH %VPAT%
>> build\version.h echo #define VER_STRING "%V%"
rc /nologo /i build /fo build\version.res version.rc || exit /b 1
ml /nologo /c /coff /Fobuild\msstubs.obj msstubs.asm || exit /b 1
ml /nologo /c /coff /Fobuild\ms_pick.obj ms_pick.asm || exit /b 1
cl /nologo /c /MT /GS /EHsc /GR /Gy /O2 /Oy- /TP /std:c++17 /W3 /I..\..\include /wd4996 /DNDEBUG /D_CRT_SECURE_NO_WARNINGS /Fobuild\ multistory.cpp || exit /b 1
link /nologo /DLL /MACHINE:X86 /OPT:REF /OPT:ICF /OUT:build\multistory_steam.dll build\multistory.obj build\msstubs.obj build\ms_pick.obj build\version.res kernel32.lib user32.lib || exit /b 1
echo built build\multistory_steam.dll (version %V%)
if not exist build\ea mkdir build\ea
ml /nologo /c /coff /Fobuild\ea\msstubs.obj msstubs_ea.asm || exit /b 1
ml /nologo /c /coff /Fobuild\ea\ms_pick.obj ms_pick.asm || exit /b 1
cl /nologo /c /MT /GS /EHsc /GR /Gy /O2 /Oy- /TP /std:c++17 /W3 /I..\..\include /wd4996 /DNDEBUG /D_CRT_SECURE_NO_WARNINGS /DGAME_EA=1 /Fobuild\ea\ multistory.cpp || exit /b 1
link /nologo /DLL /MACHINE:X86 /OPT:REF /OPT:ICF /OUT:build\ea\multistory_ea.dll build\ea\multistory.obj build\ea\msstubs.obj build\ea\ms_pick.obj build\version.res kernel32.lib user32.lib || exit /b 1
echo built build\ea\multistory_ea.dll (version %V%)
