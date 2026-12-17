@echo off
setlocal
set "racePlayers=1"
set "raceDifficulty=1"
call "%~dp0support\Slime-Race.cmd" %*
exit /b %ERRORLEVEL%
