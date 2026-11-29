@echo off
setlocal
"%SystemRoot%\System32\WindowsPowerShell\v1.0\powershell.exe" -NoProfile -ExecutionPolicy Bypass -File "%~dp0Werkzeuge\V3-Erstinstallation.ps1"
set "result=%ERRORLEVEL%"
echo.
pause
exit /b %result%
