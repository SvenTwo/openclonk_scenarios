@echo off
setlocal
set "wrapPlayers=1"
call "%~dp0support\World-Wrap.cmd" %*
exit /b %ERRORLEVEL%
