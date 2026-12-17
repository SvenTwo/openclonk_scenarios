@echo off
setlocal
set "racePlayers=1"
set "raceDifficulty=2"
call "%~dp0support\Slime-Race.cmd" %*
exit /b %ERRORLEVEL%
