@echo off
setlocal
set "devPlayers=menu"
call "%~dp0Launch-Development.cmd" %*
exit /b %ERRORLEVEL%
