@echo off
setlocal
set "scenario=%~dp0..\SpaceExplorers.ocf\AsteroidBelt.ocs"
set "devPlayers=1"
call "%~dp0support\Launch-Development.cmd" --scenpar=Difficulty=4 %*
exit /b %ERRORLEVEL%
