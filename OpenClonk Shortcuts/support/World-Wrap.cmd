@echo off
setlocal
set "scenario=%~dp0..\..\WorldWrap.ocs"
set "devPlayers=%wrapPlayers%"
call "%~dp0Launch-Development.cmd" %*
exit /b %ERRORLEVEL%
