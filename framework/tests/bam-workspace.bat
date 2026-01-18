@echo off
mkdir .workspace
pushd .workspace

..\..\tools\bam.exe workspace=vs -s ..\bam_tests.lua -n -t %*

popd
timeout /t 5