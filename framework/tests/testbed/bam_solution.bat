@echo off
mkdir workspace
pushd workspace

..\..\..\tools\bam.exe -s ..\bam_solution.lua %*

popd