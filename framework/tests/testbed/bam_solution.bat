@echo off
mkdir workspace
pushd workspace

bam.exe -s ..\bam_solution.lua %*

popd