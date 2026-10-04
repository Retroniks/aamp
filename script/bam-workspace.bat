@echo off
pushd "%~dp0.."
mkdir .workspace
pushd .workspace

..\framework\tools\bam.exe workspace=vs,vscode-ms,zed -s ..\bam.lua -n -t %*

popd
popd
timeout /t 5
