@echo off
setlocal
cd /d "%~dp0"
if not exist build mkdir build
cl /nologo /Brepro /c /MT /EHsc /O2 /std:c++17 /W3 /I..\..\include /Fobuild\ example_mod.cpp || exit /b 1
link /nologo /Brepro /DLL /MACHINE:X86 /OUT:build\example_mod.dll build\example_mod.obj kernel32.lib user32.lib || exit /b 1
echo built build\example_mod.dll
rem Windows 98: the same mod built with the small runtime in ..\..\rt98 in place of Visual Studio's, x87 floating point,
rem marked as a Windows 4.0 DLL (see ..\..\rt98\README.md)
if not exist build\98 mkdir build\98
cl /nologo /Brepro /c /O2 /std:c++17 /W3 /I..\..\include /Zl /GS- /EHs-c- /arch:IA32 /Fobuild\98\ example_mod.cpp ..\..\rt98\rt98.cpp || exit /b 1
link /nologo /Brepro /DLL /MACHINE:X86 /NODEFAULTLIB /ENTRY:_DllMainCRTStartup /OUT:build\98\example_mod.dll build\98\example_mod.obj build\98\rt98.obj kernel32.lib user32.lib || exit /b 1
editbin /nologo /SUBSYSTEM:WINDOWS,4.0 /OSVERSION:4.0 build\98\example_mod.dll >nul 2>&1
echo built build\98\example_mod.dll
