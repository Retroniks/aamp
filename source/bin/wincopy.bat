@ECHO OFF

:: Copy file
COPY /Y %1 %2 >nul

:: Set icon
%~dp0rcedit %3 --set-icon %~dp0\..\ui\app\icon.ico