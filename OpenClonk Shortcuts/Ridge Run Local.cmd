@echo off
setlocal
set "install=%LOCALAPPDATA%\Programs\OpenClonk-SvenTwo"
set "scenario=%~dp0..\SlimeWorldRidgeRun.ocs"
set "profile=%APPDATA%\OpenClonk\SlimeWorld Player.ocp"
if not exist "%install%\openclonk.exe" goto missing
if not exist "%scenario%\Scenario.txt" goto missing
if not exist "%profile%" goto missing
start "" /D "%install%" "%install%\openclonk.exe" --fullscreen "%scenario%" "%profile%"
exit /b

:missing
echo Ridge Run needs the installed OpenClonk-SvenTwo game, the scenario folder, and the SlimeWorld player profile.
pause
exit /b 1
