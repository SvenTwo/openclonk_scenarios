@echo off
setlocal
set "scenario=%~dp0..\RaceToTheArena.ocs"
set "devPlayers=editor"
call "%~dp0support\Launch-Development.cmd" %*
exit /b %ERRORLEVEL%
