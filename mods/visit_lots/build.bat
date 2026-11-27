@echo off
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
cl /nologo /Brepro /c /MT /GS /EHsc /O2 /Oy- /std:c++17 /W3 /wd4996 /Fobuild\ visitlots.cpp LotVisit.cpp LotVisitText.cpp || exit /b 1
link /nologo /Brepro /DLL /MACHINE:X86 /OPT:REF /OPT:ICF /OUT:build\visit_lots_steam.dll build\visitlots.obj build\LotVisit.obj build\LotVisitText.obj build\version.res kernel32.lib user32.lib || exit /b 1
echo built build\visit_lots_steam.dll (version %V%)
if not exist build\ea mkdir build\ea
cl /nologo /Brepro /c /MT /GS /EHsc /O2 /Oy- /std:c++17 /W3 /wd4996 /DGAME_EA=1 /Fobuild\ea\ visitlots.cpp LotVisit.cpp LotVisitText.cpp || exit /b 1
link /nologo /Brepro /DLL /MACHINE:X86 /OPT:REF /OPT:ICF /OUT:build\ea\visit_lots_ea.dll build\ea\visitlots.obj build\ea\LotVisit.obj build\ea\LotVisitText.obj build\version.res kernel32.lib user32.lib || exit /b 1
echo built build\ea\visit_lots_ea.dll (version %V%)
if not exist game_addr_cc.h (
    echo skipped build\cc\visit_lots_cc.dll: game_addr_cc.h not present
    exit /b 0
)
if not exist build\cc mkdir build\cc
cl /nologo /Brepro /c /MT /GS /EHsc /O2 /Oy- /std:c++17 /W3 /wd4996 /DGAME_CC=1 /Fobuild\cc\ visitlots.cpp LotVisit.cpp LotVisitText.cpp || exit /b 1
link /nologo /Brepro /DLL /MACHINE:X86 /OPT:REF /OPT:ICF /OUT:build\cc\visit_lots_cc.dll build\cc\visitlots.obj build\cc\LotVisit.obj build\cc\LotVisitText.obj build\version.res kernel32.lib user32.lib || exit /b 1
echo built build\cc\visit_lots_cc.dll (version %V%)
rem Windows 98 (Complete Collection): the same sources with the small runtime and standard library in ..\..\rt98 in place
rem of Visual Studio's (..\..\rt98\README.md)
if not exist build\98 mkdir build\98
cl /nologo /Brepro /c /O2 /Oy- /std:c++17 /W3 /wd4996 /Zl /GS- /EHs-c- /GR- /Zc:threadSafeInit- /arch:IA32 /I..\..\rt98\include /DSIMSMOD_98=1 /DGAME_CC=1 /Fobuild\98\ visitlots.cpp LotVisit.cpp LotVisitText.cpp ..\..\rt98\rt98.cpp || exit /b 1
link /nologo /Brepro /DLL /MACHINE:X86 /NODEFAULTLIB /ENTRY:_DllMainCRTStartup /OPT:REF /OPT:ICF /OUT:build\98\visit_lots_cc.dll build\98\visitlots.obj build\98\LotVisit.obj build\98\LotVisitText.obj build\98\rt98.obj build\version.res kernel32.lib user32.lib || exit /b 1
editbin /nologo /SUBSYSTEM:WINDOWS,4.0 /OSVERSION:4.0 build\98\visit_lots_cc.dll >nul 2>&1
echo built build\98\visit_lots_cc.dll (version %V%)
