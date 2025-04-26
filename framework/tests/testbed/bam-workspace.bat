@echo off
mkdir .workspace
pushd .workspace

..\..\..\tools\bam.exe workspace.generate=vs,vscode-ms -s ..\bam.lua -n -t %*

popd
timeout /t 5