@echo off
rem Use the checkout executable and the unpacked assets used by the editor.
for %%I in ("%~dp0..\..\..\openclonk") do set "repo=%%~fI"
if defined devRepoOverride set "repo=%devRepoOverride%"
if not exist "%repo%\openclonk.exe" (
    echo Development executable missing at "%repo%\openclonk.exe".
    echo Use "1 Rebuild OpenClonk Local" to build it.
    exit /b 1
)
if not defined OPENCLONK_TOOLCHAIN set "OPENCLONK_TOOLCHAIN=%LOCALAPPDATA%\OpenClonkBuild\msys64\ucrt64"
set "PATH=%OPENCLONK_TOOLCHAIN%\bin;%PATH%"
set "QT_PLUGIN_PATH=%OPENCLONK_TOOLCHAIN%\share\qt6\plugins"
set "OC_SYSTEM_DATA_PATH=%repo%\planet"
exit /b 0
