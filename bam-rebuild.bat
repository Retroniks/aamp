@echo off
mkdir .workspace
pushd .workspace

..\framework\tools\bam.exe config=release unit=cli,gui -s ..\bam.lua -n -t -f %*

popd
timeout /t 5