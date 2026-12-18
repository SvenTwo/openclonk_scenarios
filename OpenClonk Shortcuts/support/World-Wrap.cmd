@echo off
setlocal
set "scenario=%~dp0..\..\WorldWrap.ocs"
set "devPlayers=%wrapPlayers%"
rem Prefer the local weapon test build together with its planet junction.
set "wrapBuild=%USERPROFILE%\.codex\worktrees\planet\openclonk\build"
if exist "%wrapBuild%\openclonk.exe" if exist "%wrapBuild%\planet\System.ocg\PlayerControl.c" set "devRepoOverride=%wrapBuild%"
call "%~dp0Launch-Development.cmd" %*
exit /b %ERRORLEVEL%
