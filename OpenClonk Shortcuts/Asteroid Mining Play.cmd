@echo off
setlocal
set "scenario=%~dp0..\Asteroid.ocs"
set "devPlayers=1"
call "%~dp0support\Launch-Development.cmd" %*
exit /b %ERRORLEVEL%
