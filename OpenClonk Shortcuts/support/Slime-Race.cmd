@echo off
setlocal
set "scenario=%~dp0..\..\SlimeWorldCollection.ocf\SlimeRace.ocs"
set "devPlayers=%racePlayers%"
call "%~dp0Launch-Development.cmd" --scenpar=Difficulty=%raceDifficulty% %*
exit /b %ERRORLEVEL%
