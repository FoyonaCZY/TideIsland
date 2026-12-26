@echo off
setlocal
pushd "%~dp0"
if not defined TIDE_ENGINE set "TIDE_ENGINE=D:\Epic Games\UE_5.9\Engine"
if exist "%~dp0Tools\AutoSDK" set "UE_SDKS_ROOT=%~dp0Tools\AutoSDK"
call "%TIDE_ENGINE%\Binaries\Win64\UnrealEditor.exe" "%~dp0TideIsland.uproject" -game -windowed -ResX=1600 -ResY=900 -nosplash -d3d11 %*
popd
