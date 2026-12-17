@echo off
setlocal
set "planetPlayers=1"
call "%~dp0support\Planet.cmd" %*
exit /b %ERRORLEVEL%
