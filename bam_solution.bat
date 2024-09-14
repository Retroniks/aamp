@echo off
mkdir workspace
pushd workspace

..\framework\tools\bam.exe -s ..\bam_solution.lua %*

popd
timeout /t 5