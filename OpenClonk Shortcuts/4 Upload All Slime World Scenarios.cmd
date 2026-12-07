@echo off
powershell.exe -NoLogo -NoProfile -ExecutionPolicy Bypass -File "%~dp0support\Run-OpenClonk.ps1" UploadScenarios
set "result=%ERRORLEVEL%"
if not "%result%"=="0" echo OpenClonk task failed with exit code %result%.
pause
exit /b %result%
