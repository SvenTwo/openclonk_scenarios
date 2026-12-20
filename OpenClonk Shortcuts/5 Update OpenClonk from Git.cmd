@echo off
powershell.exe -NoLogo -NoProfile -ExecutionPolicy Bypass -File "%~dp0support\Update-OpenClonk.ps1"
set "result=%ERRORLEVEL%"
if not "%result%"=="0" echo OpenClonk update failed with exit code %result%.
pause
exit /b %result%
