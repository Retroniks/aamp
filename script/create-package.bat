@echo off
setlocal
where uv >nul 2>nul
if errorlevel 1 (
	py "%~dp0create-package.py" %* --target win-clang
) else (
	uv run "%~dp0create-package.py" %* --target win-clang
)
set "rc=%errorlevel%"
timeout /t 5
exit /b %rc%
