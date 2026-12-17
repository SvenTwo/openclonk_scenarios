@echo off
setlocal
set "scenario=%~dp0..\..\..\openclonk\planet\Tests.ocf\Planet.ocs"
set "devPlayers=%planetPlayers%"
call "%~dp0Launch-Development.cmd" %*
exit /b %ERRORLEVEL%
