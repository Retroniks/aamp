@echo off
mkdir .workspace
pushd .workspace

..\framework\tools\bam.exe -s ..\bam.lua -n workspace.generate=vs,vscode-ms

popd
timeout /t 5