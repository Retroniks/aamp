@echo off
uv run "%~dp0package.py" %*
timeout /t 5
