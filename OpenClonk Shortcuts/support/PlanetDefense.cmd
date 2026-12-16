@echo off
setlocal
rem Use a Planet-capable build and load the scenario from this repository.
if not defined OPENCLONK_PLANET_DEFENSE_REPO set "OPENCLONK_PLANET_DEFENSE_REPO=%OPENCLONK_PLANET_REPO%"
if not defined OPENCLONK_PLANET_DEFENSE_REPO if exist "%USERPROFILE%\.codex\worktrees\planet\openclonk\build\openclonk.exe" set "OPENCLONK_PLANET_DEFENSE_REPO=%USERPROFILE%\.codex\worktrees\planet\openclonk"
if not defined OPENCLONK_PLANET_DEFENSE_REPO set "OPENCLONK_PLANET_DEFENSE_REPO=%OPENCLONK_REPO%"
if not defined OPENCLONK_PLANET_DEFENSE_REPO set "OPENCLONK_PLANET_DEFENSE_REPO=%~dp0..\..\..\openclonk"
set "repo=%OPENCLONK_PLANET_DEFENSE_REPO%"
set "exe=%repo%\build\openclonk.exe"
set "OC_SYSTEM_DATA_PATH=%repo%\planet"
set "scenario=%~dp0..\..\PlanetDefense.ocs"
if not exist "%exe%" goto :missing
if not exist "%scenario%\Scenario.txt" goto :missing
if not exist "%OC_SYSTEM_DATA_PATH%\Graphics.ocg\PlanetShader.glsl" goto :missing
if not defined OPENCLONK_TOOLCHAIN set "OPENCLONK_TOOLCHAIN=%LOCALAPPDATA%\OpenClonkBuild\msys64\ucrt64"
set "PATH=%OPENCLONK_TOOLCHAIN%\bin;%PATH%"
set "QT_PLUGIN_PATH=%OPENCLONK_TOOLCHAIN%\share\qt6\plugins"

set "data=%LOCALAPPDATA%\OpenClonkBuild\PlanetDefense\%planetPlayers%P"
for /L %%N in (1,1,%planetPlayers%) do (
    if not exist "%data%\Defender %%N.ocp" mkdir "%data%\Defender %%N.ocp"
    if not exist "%data%\Defender %%N.ocp\Player.txt" (
        (
            echo [Player]
            echo Name=Defender %%N
            echo [Preferences]
            if %%N==1 (
                echo ControlSet=WASD_Hotkeys_IntQueue_MouseCon_
            ) else (
                echo Mouse=0
                echo ControlSet=Keypad_IntQueue_MouseCon_
            )
        ) > "%data%\Defender %%N.ocp\Player.txt"
    )
    if not exist "%data%\Defender %%N.ocp\Player.txt" goto :failed
)
if not exist "%data%\Game.ini" (
    (
        echo [General]
        echo UserDataPath="%data:\=/%/"
        echo FirstStart=0
        echo [Graphics]
        echo Windowed=0
        echo ResolutionX=-1
        echo ResolutionY=-1
    ) > "%data%\Game.ini"
)
if not exist "%data%\Game.ini" goto :failed
set "second="
if "%planetPlayers%"=="2" set second="%data%\Defender 2.ocp"
start "" /D "%repo%" "%exe%" --nonetwork --fullscreen "--data=%OC_SYSTEM_DATA_PATH%" "--config=%data%\Game.ini" "%scenario%" "%data%\Defender 1.ocp" %second% %*
exit /b %ERRORLEVEL%

:missing
echo Planet Defense needs "%exe%" and the unpacked data from "%repo%".
echo Set OPENCLONK_PLANET_DEFENSE_REPO to a checkout with Planet support.
pause
exit /b 1

:failed
echo Could not prepare the local test profiles in "%data%".
pause
exit /b 1
