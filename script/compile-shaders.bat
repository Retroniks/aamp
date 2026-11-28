@echo off
setlocal
cd /d "%~dp0.."

call framework\tools\bam.exe config=optimized --win-msvc-mode unit=shadercompiler
if %errorlevel% neq 0 goto :fail

.bam\win\optimized\exe\shadercompiler.exe -f=opengl3,spirv -o=source\data\shaders source\code\shaders
if %errorlevel% neq 0 goto :fail
exit /b 0

:fail
set "rc=%errorlevel%"
pause
exit /b %rc%
