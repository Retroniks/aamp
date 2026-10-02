@echo off
rem Compiles source\code\shaders\*.fshader to source\data\shader\*.fshaderbin for running aamp from the build tree
rem package.py does this itself so the binaries are not committed
setlocal
cd /d "%~dp0.."

call framework\tools\bam.exe config=optimized --win-msvc-mode unit=shadercompiler
if errorlevel 1 exit /b 1

.bam\optimized\win\exe\shadercompiler.exe -f=opengl,spirv -o=source\data\shader %* source\code\shaders
exit /b %errorlevel%
