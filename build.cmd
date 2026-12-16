@echo off
setlocal
if /i "%~1"=="--msvc-environment" goto environment
powershell.exe -NoProfile -ExecutionPolicy Bypass -File "%~dp0build.ps1" %*
exit /b %errorlevel%

:environment
set VSCMD_SKIP_SENDTELEMETRY=1
where cl.exe >nul 2>&1
if not errorlevel 1 goto print_environment
set "vsfind=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "%vsfind%" exit /b 1
for /f "usebackq delims=" %%I in (`"%vsfind%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "vsroot=%%I"
if not defined vsroot exit /b 1
call "%vsroot%\VC\Auxiliary\Build\vcvars64.bat" >nul
if errorlevel 1 exit /b %errorlevel%
:print_environment
set
