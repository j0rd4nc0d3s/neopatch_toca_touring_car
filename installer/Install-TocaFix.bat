@echo off
rem TOCA toca-fix installer launcher. Runs the PowerShell script without changing the system policy.
powershell.exe -NoProfile -STA -ExecutionPolicy Bypass -File "%~dp0Install-TocaFix.ps1" %*
echo.
pause
