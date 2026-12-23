@echo off
setlocal
set "scenario=%~dp0..\SpaceExplorers.ocf\Pelagos.ocs"
set "devPlayers=2"
call "%~dp0support\Launch-Development.cmd" %*
exit /b %ERRORLEVEL%
