@echo off
setlocal
call "%~dp0Prepare-OpenClonk-Development.cmd"
if errorlevel 1 goto :failed
set "scenario=%~dp0..\..\SlimeWorldCollection.ocf\SlimeRace.ocs"
if not exist "%scenario%\Scenario.txt" (
    echo Slime Race was not found at "%scenario%".
    goto :failed
)
set "data=%LOCALAPPDATA%\OpenClonkBuild\SlimeRace\%racePlayers%P"
for /L %%N in (1,1,%racePlayers%) do (
    if not exist "%data%\Race Player %%N.ocp" mkdir "%data%\Race Player %%N.ocp"
    if not exist "%data%\Race Player %%N.ocp\Player.txt" (
        (
            echo [Player]
            echo Name=Race Player %%N
            echo [Preferences]
            if %%N==1 (
                echo ControlSet=WASD_Hotkeys_IntQueue_MouseCon_
            ) else (
                echo ControlSet=Keypad_IntQueue_MouseCon_
            )
        ) > "%data%\Race Player %%N.ocp\Player.txt"
    )
    if not exist "%data%\Race Player %%N.ocp\Player.txt" goto :failed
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
if "%racePlayers%"=="2" set second="%data%\Race Player 2.ocp"
start "" /D "%repo%" "%repo%\openclonk.exe" --nonetwork --fullscreen "--data=%OC_SYSTEM_DATA_PATH%" "--config=%data%\Game.ini" "%scenario%" "%data%\Race Player 1.ocp" %second% %*
exit /b %ERRORLEVEL%


:failed
echo Could not start Slime Race.
pause
exit /b 1
