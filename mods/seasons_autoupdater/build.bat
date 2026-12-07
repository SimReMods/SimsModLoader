@echo off
rem Builds build\seasons_autoupdater.dll, one DLL for every game (no game code is patched). Built with the small runtime
rem in ..\..\rt98 in place of Visual Studio's, so it loads on Windows 98 / XP too (where it only logs that it cannot check).
rem Run from the "x86 Native Tools Command Prompt for VS".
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
cl /nologo /Brepro /c /O2 /Oy- /std:c++17 /W3 /I..\..\include /Zl /GS- /EHs-c- /GR- /Zc:threadSafeInit- /arch:IA32 /I..\..\rt98\include /DSIMSMOD_98=1 /Fobuild\ seasons_autoupdater.cpp ..\..\rt98\rt98.cpp || exit /b 1
link /nologo /Brepro /DLL /MACHINE:X86 /NODEFAULTLIB /ENTRY:_DllMainCRTStartup /OPT:REF /OPT:ICF /OUT:build\seasons_autoupdater.dll build\seasons_autoupdater.obj build\rt98.obj build\version.res kernel32.lib user32.lib shell32.lib wininet.lib || exit /b 1
editbin /nologo /SUBSYSTEM:WINDOWS,4.0 /OSVERSION:4.0 build\seasons_autoupdater.dll >nul 2>&1
echo built build\seasons_autoupdater.dll (version %V%)
