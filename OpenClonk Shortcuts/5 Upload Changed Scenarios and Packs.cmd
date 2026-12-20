@echo off
setlocal
set "PSModulePath=%SystemRoot%\System32\WindowsPowerShell\v1.0\Modules"
powershell.exe -NoProfile -ExecutionPolicy Bypass -File "%~dp0support\Upload-Packs.ps1" %*
set "result=%ERRORLEVEL%"
if not "%result%"=="0" echo Upload failed with exit code %result%.
if not defined OC_NO_PAUSE pause
exit /b %result%
