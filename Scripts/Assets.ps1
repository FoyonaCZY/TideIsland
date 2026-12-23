param([string]$Task='MakeMaterials')
$ErrorActionPreference='Stop'
$proj=Split-Path $PSScriptRoot -Parent
$eng=if($env:TIDE_ENGINE){$env:TIDE_ENGINE}else{'D:\Epic Games\UE_5.9\Engine'}
if(Test-Path "$proj\Tools\AutoSDK"){$env:UE_SDKS_ROOT="$proj\Tools\AutoSDK"}
$log="$proj\Saved\Logs\Assets_$Task.log"
& "$eng\Binaries\Win64\UnrealEditor-Cmd.exe" "$proj\TideIsland.uproject" -unattended -AllowCommandletRendering -RenderOffscreen -d3d11 -nop4 -nosplash -noLiveCoding -run=pythonscript "-script=$PSScriptRoot\$Task.py" "-abslog=$log" 2>&1 | ForEach-Object {if($_ -match 'TIDE_|Error:|Failed to compile'){Write-Output $_}}
$ec=$LASTEXITCODE
Get-Content -LiteralPath $log | Select-String 'TIDE_|Error:|Traceback|Failed to compile' | Select-Object -Last 20 |ForEach-Object {$_.Line}
exit $ec


