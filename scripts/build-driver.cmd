@echo off
setlocal
if defined RESONVELLA_VCVARS goto init
if defined VSINSTALLDIR set "RESONVELLA_VCVARS=%VSINSTALLDIR%VC\Auxiliary\Build\vcvars64.bat"
if defined RESONVELLA_VCVARS goto init
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "%VSWHERE%" goto missing
for /f "usebackq delims=" %%I in (`"%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "RESONVELLA_VCVARS=%%I\VC\Auxiliary\Build\vcvars64.bat"
:init
if not exist "%RESONVELLA_VCVARS%" goto missing
call "%RESONVELLA_VCVARS%" >nul
if errorlevel 1 exit /b %errorlevel%
set ROOT=%~dp0..
set WDK=%ROOT%\work\toolchains\wdk-10.0.26100.6584\package\c
set SRC=%ROOT%\drivers\windows\resonvella-vad\driver\src
set SHARED=%ROOT%\drivers\windows\resonvella-vad\shared
set OUT=%ROOT%\build\driver
if not exist "%OUT%\obj" mkdir "%OUT%\obj"
cl /nologo /c /kernel /GS /W3 /EHs-c- /GR- /std:c++20 /Zc:threadSafeInit- /utf-8 /Z7 ^
 /D_AMD64_ /DAMD64 /D_WIN64 /DUNICODE /D_UNICODE /DNTDDI_VERSION=0x0A000008 ^
 /I"%ROOT%\drivers\windows\resonvella-vad\driver\include" ^
 /I"%WDK%\Include\10.0.26100.0\km" /I"C:\Program Files (x86)\Windows Kits\10\Include\10.0.26100.0\shared" /I"%WDK%\Include\10.0.26100.0\km\crt" ^
 /I"%SRC%" /I"%SHARED%" /Fo"%OUT%\obj\\" "%SRC%\*.cpp" "%SHARED%\*.cpp"
if errorlevel 1 exit /b %errorlevel%
link /NOLOGO /OUT:"%OUT%\ResonvellaVad.sys" /DEBUG:FULL /PDB:"%OUT%\ResonvellaVad.pdb" /DRIVER /SUBSYSTEM:NATIVE /ENTRY:GsDriverEntry ^
 /NODEFAULTLIB /MACHINE:X64 /RELEASE /INCREMENTAL:NO /INTEGRITYCHECK ^
 /LIBPATH:"%WDK%\Lib\10.0.26100.0\km\x64" "%OUT%\obj\*.obj" ^
 portcls.lib stdunk.lib ksguid.lib wdmsec.lib ntstrsafe.lib ntoskrnl.lib hal.lib wmilib.lib BufferOverflowFastFailK.lib
if errorlevel 1 exit /b %errorlevel%
echo Driver build complete. This package is unsigned and has not been loaded.
exit /b %errorlevel%
:missing
echo Set RESONVELLA_VCVARS to the full path of vcvars64.bat. 1>&2
exit /b 1
