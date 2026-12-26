@echo off
setlocal
pushd "%~dp0"
if not defined TIDE_ENGINE set "TIDE_ENGINE=D:\Epic Games\UE_5.9\Engine"
if exist "%~dp0Tools\AutoSDK\HostWin64\Win64\VS2022" set "UE_SDKS_ROOT=%~dp0Tools\AutoSDK"
call "%TIDE_ENGINE%\Build\BatchFiles\Build.bat" TideIslandEditor Win64 Development "-Project=%~dp0TideIsland.uproject" -WaitMutex -UBADisableRemote -NoHotReloadFromIDE %*
set "EC=%errorlevel%"
popd
exit /b %EC%
