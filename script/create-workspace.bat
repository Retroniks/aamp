@echo off
setlocal
pushd "%~dp0.."
mkdir .workspace
pushd .workspace

..\framework\tools\bam.exe workspace=vs,vscode-ms,zed -s ..\bam.lua -n -t %*
set "rc=%errorlevel%"

popd
popd
if %rc% neq 0 pause
exit /b %rc%
