@echo off
mkdir .workspace
pushd .workspace

..\..\..\tools\bam.exe -s ..\bam.lua -n workspace.generate=vs,vscode-ms -t %*

popd
timeout /t 5