@echo off
setlocal
set "planetPlayers=2"
call "%~dp0support\PlanetDefense.cmd" %*
exit /b %ERRORLEVEL%
