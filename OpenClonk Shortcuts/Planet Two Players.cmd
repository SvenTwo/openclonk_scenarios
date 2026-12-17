@echo off
setlocal
set "planetPlayers=2"
call "%~dp0support\Planet.cmd" %*
exit /b %ERRORLEVEL%
