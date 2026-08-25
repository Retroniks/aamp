@echo off
setlocal

if not exist .workspace mkdir .workspace
pushd .workspace || exit /b 1

..\..\..\tools\bam.exe workspace=vs -s ..\bam.lua -n -t %*
set _bam_error=%errorlevel%

popd
if "%_bam_error%"=="0" exit /b 0

timeout /t 10 >nul 2>nul
exit /b %_bam_error%
