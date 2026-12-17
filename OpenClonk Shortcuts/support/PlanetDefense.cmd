@echo off
setlocal
set "scenario=%~dp0..\..\PlanetDefense.ocs"
set "devPlayers=%planetPlayers%"
call "%~dp0Launch-Development.cmd" %*
exit /b %ERRORLEVEL%
