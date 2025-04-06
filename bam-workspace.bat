@echo off
mkdir .workspace
pushd .workspace

..\framework\tools\bam.exe -s ..\bam.lua -n workspace.generate=vs
..\framework\tools\bam.exe -s ..\bam.lua -n workspace.generate=vscode-ms

popd
timeout /t 5