@echo off
setlocal
set "scenario=%~dp0..\SpaceExplorers.ocf\AsteroidBelt.ocs"
set "devPlayers=2"
call "%~dp0support\Launch-Development.cmd" --scenpar=Difficulty=1 %*
exit /b %ERRORLEVEL%
