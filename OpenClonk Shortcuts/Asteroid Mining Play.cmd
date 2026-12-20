@echo off
setlocal
set "scenario=%~dp0..\Asteroid.ocs"
set "devPlayers=1"
set "skyBuild=%USERPROFILE%\.codex\worktrees\planet\openclonk\build"
if exist "%skyBuild%\openclonk.exe" if exist "%skyBuild%\planet\System.ocg\PlayerControl.c" set "devRepoOverride=%skyBuild%"
call "%~dp0support\Launch-Development.cmd" %*
exit /b %ERRORLEVEL%
