@echo off
setlocal
set "planetPlayers=1"
call "%~dp0support\PlanetDefense.cmd" %*
exit /b %ERRORLEVEL%
