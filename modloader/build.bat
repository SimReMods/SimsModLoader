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
cl /nologo /Brepro /c /MT /GS /EHsc /GR /O2 /Oy- /std:c++17 /W3 /I..\include /wd4996 /Fobuild\ winmm.cpp winmm_exports.cpp loader_main.cpp detour.cpp x86len.cpp log.cpp options.cpp || exit /b 1
link /nologo /Brepro /DLL /MACHINE:X86 /OPT:REF /OPT:ICF /DEF:winmm.def /OUT:build\winmm.dll build\winmm.obj build\winmm_exports.obj build\loader_main.obj build\detour.obj build\x86len.obj build\log.obj build\options.obj build\version.res kernel32.lib user32.lib shell32.lib ole32.lib || exit /b 1
echo built build\winmm.dll (version %V%)
rem Windows 98 (Complete Collection only): the loader as gimex.dll, built with the small runtime in ..\rt98 in place of
rem Visual Studio's (which needs Windows functions 98 does not have), x87 floating point, marked as a Windows 4.0 DLL.
if not exist build\98 mkdir build\98
cl /nologo /Brepro /c /O2 /Oy- /std:c++17 /W3 /I..\include /wd4996 /Zl /GS- /EHs-c- /arch:IA32 /Fobuild\98\ gimex.cpp loader_main.cpp detour.cpp x86len.cpp log.cpp options.cpp ..\rt98\rt98.cpp || exit /b 1
link /nologo /Brepro /DLL /MACHINE:X86 /NODEFAULTLIB /ENTRY:_DllMainCRTStartup /OPT:REF /OPT:ICF /OUT:build\98\gimex.dll build\98\gimex.obj build\98\loader_main.obj build\98\detour.obj build\98\x86len.obj build\98\log.obj build\98\options.obj build\98\rt98.obj build\version.res kernel32.lib user32.lib || exit /b 1
editbin /nologo /SUBSYSTEM:WINDOWS,4.0 /OSVERSION:4.0 build\98\gimex.dll >nul 2>&1
echo built build\98\gimex.dll (version %V%)
