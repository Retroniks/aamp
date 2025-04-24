@echo off
mkdir .workspace
pushd .workspace

..\framework\tools\bam.exe -s ..\bam.lua workspace.generate=vs,vscode-ms -n -t %*

popd
timeout /t 5