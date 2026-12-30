@echo off
setlocal
python -B "%~dp0support\pack_space_explorers.py"
set "result=%ERRORLEVEL%"
if not "%result%"=="0" echo Packing failed. The previous archive was kept.
if not defined OC_NO_PAUSE pause
exit /b %result%
