@echo off
setlocal
set "wrapPlayers=editor"
call "%~dp0support\World-Wrap.cmd" %*
exit /b %ERRORLEVEL%
