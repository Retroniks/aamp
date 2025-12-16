@echo off
mkdir .workspace
pushd .workspace

..\..\tools\bam.exe workspace=vs,vscode-ms -s ..\bam_unittest.lua -n -t %*

popd
timeout /t 5