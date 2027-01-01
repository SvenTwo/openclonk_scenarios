@echo off
setlocal
call "%~dp0Prepare-OpenClonk-Development.cmd"
if errorlevel 1 goto failed
if not "%devPlayers%"=="menu" if not exist "%scenario%\Scenario.txt" (
    echo Scenario missing at "%scenario%".
    goto failed
)
rem All games share the unpacked checkout, user data, saves and controls.
set "data=%APPDATA%\OpenClonk"
if not exist "%data%" mkdir "%data%"
set "config=%data%\Development.ini"
if not exist "%config%" (
    (
        echo [General]
        echo UserDataPath="%data:\=/%/"
        echo FirstStart=0
        echo [Graphics]
        echo Windowed=0
        echo ResolutionX=-1
        echo ResolutionY=-1
    ) > "%config%"
)
if not exist "%config%" goto failed
if "%devPlayers%"=="menu" (
    start "" /D "%repo%" "%repo%\openclonk.exe" "--data=%OC_SYSTEM_DATA_PATH%" "--config=%config%" %*
    exit /b
)
if "%devPlayers%"=="editor" (
    start "" /D "%repo%" "%repo%\openclonk.exe" --editor --nonetwork "--data=%OC_SYSTEM_DATA_PATH%" "--config=%config%" "%scenario%" %*
    exit /b
)
for /L %%N in (1,1,%devPlayers%) do (
    if not exist "%data%\Dev Player %%N.ocp" (
        mkdir "%data%\Dev Player %%N.ocp" || goto failed
        (
            echo [Player]
            echo Name=Dev Player %%N
            echo [Preferences]
            if %%N==1 (
                echo ColorDw=16756004
                echo ControlSet=WASD_Hotkeys_IntQueue_MouseCon_
            ) else (
                echo Color=1
                echo ColorDw=15990784
                echo ControlSet=Keypad_IntQueue_MouseCon_
            )
        ) > "%data%\Dev Player %%N.ocp\Player.txt"
        if errorlevel 1 goto failed
    )
)
set "second="
if "%devPlayers%"=="2" set second="%data%\Dev Player 2.ocp"
start "" /D "%repo%" "%repo%\openclonk.exe" --nonetwork --fullscreen "--data=%OC_SYSTEM_DATA_PATH%" "--config=%config%" "%scenario%" "%data%\Dev Player 1.ocp" %second% %*
exit /b %ERRORLEVEL%

:failed
echo Could not launch the development game.
pause
exit /b 1
