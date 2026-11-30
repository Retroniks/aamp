@echo off
setlocal

rem Packages the extension and installs it with the VS Code command line
rem Usage: install.bat [code command]
rem Set NOPAUSE to skip the pause at the end

set CODE_CMD=%~1
if "%CODE_CMD%"=="" set CODE_CMD=code
set VSIX=%TEMP%\vscode-property-file.vsix
set EXIT_CODE=0

pushd "%~dp0" || goto :done
call npx --yes @vscode/vsce package --allow-missing-repository --skip-license --out "%VSIX%"
set VSCE_ERROR=%errorlevel%
popd
if not "%VSCE_ERROR%"=="0" echo Packaging failed& set EXIT_CODE=1& goto :done

call %CODE_CMD% --install-extension "%VSIX%" --force
if errorlevel 1 echo Install failed& set EXIT_CODE=1& goto :done

echo.
echo Done. Reload VS Code with Developer: Reload Window

:done
if not defined NOPAUSE pause
exit /b %EXIT_CODE%
