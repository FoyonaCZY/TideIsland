param([ValidateSet('Development','Shipping')][string]$Configuration='Development')
$ErrorActionPreference='Stop'
$Project=Split-Path $PSScriptRoot -Parent
$Engine=if($env:TIDE_ENGINE){$env:TIDE_ENGINE}else{'D:\Epic Games\UE_5.9\Engine'}
if(Test-Path (Join-Path $Project 'Tools\AutoSDK')){$env:UE_SDKS_ROOT=Join-Path $Project 'Tools\AutoSDK'}
$Log=Join-Path $Project "Saved\Logs\Package_$Configuration.log"
$Archive=Join-Path $Project "Builds\$Configuration"
$Arguments=@('BuildCookRun',"-project=$Project\TideIsland.uproject",'-noP4','-unattended','-utf8output','-platform=Win64',"-clientconfig=$Configuration",'-build','-cook','-stage','-pak','-archive',"-archivedirectory=$Archive",'-map=/Engine/Maps/Entry','-nocompileeditor','-noXGE','-nodebuginfo','-distribution',"-ubtargs=-UBADisableRemote",'-applocaldirectory=$(EngineDir)/Binaries/ThirdParty/AppLocalDependencies','-additionalcookeroptions=-RenderOffscreen -d3d11 -NoLiveCoding')
& "$Engine\Build\BatchFiles\RunUAT.bat" @Arguments 2>&1 | Tee-Object -FilePath $Log
if($LASTEXITCODE -ne 0){throw "Windows packaging failed with exit code $LASTEXITCODE. See $Log"}
# What a player should find next to the program: a few words and the licences.
$Package=Join-Path $Archive 'Windows'
Copy-Item -Path (Join-Path $Project 'Release\*') -Destination $Package -Recurse -Force
$Fonts=Join-Path $Package 'Licenses';New-Item -ItemType Directory -Force $Fonts | Out-Null
Copy-Item (Join-Path $Project 'Content\Fonts\ResourceHanRounded-OFL.txt') $Fonts -Force
Copy-Item (Join-Path $Project 'Content\Audio\README.md') (Join-Path $Fonts 'Sounds.md') -Force
Remove-Item (Join-Path $Package 'Manifest_*.txt') -ErrorAction SilentlyContinue
Write-Output "Packaged Windows game $Archive\Windows\TideIsland.exe"

