@echo off
setlocal
set "scenario=%~dp0..\..\..\openclonk\planet\Tests.ocf\PumpHoseFlow.ocs"
set "devPlayers=1"
call "%~dp0Launch-Development.cmd" --seed=1 --scenpar=FlowMaterial=1 %*
exit /b %ERRORLEVEL%
