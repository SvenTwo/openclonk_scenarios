@echo off
setlocal
set "scenario=%~dp0..\SpaceExplorers.ocf\Asteroid.ocs"
set "devPlayers=1"
call "%~dp0support\Launch-Development.cmd" --scenpar=Difficulty=2 %*
exit /b %ERRORLEVEL%
