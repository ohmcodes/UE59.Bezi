# Visual smoke test: runs the game (uncooked, -game), plays the reference solutions and saves screenshots to Saved\Shots.
# Usage: powershell -File Tools\Shots.ps1 [-Levels "1,4,12"]   (all levels when omitted)
#        powershell -File Tools\Shots.ps1 -Proto              (solves all 10 prototype-lab games instead)
param([string]$Levels = '', [switch]$Proto, [int]$ResX = 1600, [int]$ResY = 900, [string]$Out = '')
. "$PSScriptRoot\Env.ps1"
$shots = Join-Path $ProjectRoot 'Saved\Shots'
if (Test-Path $shots) { Remove-Item "$shots\*" -Force }
$arg = if ($Proto) { '-BeziProtoShots' } elseif ($Levels) { "-BeziShots=$Levels" } else { '-BeziShots' }
$p = Start-Process -FilePath $Editor -ArgumentList "`"$UProject`"", '-game', '-windowed', "-ResX=$ResX", "-ResY=$ResY", '-nosound', '-nosplash', $arg, '-log' -PassThru
if (-not $p.WaitForExit(600000)) { $p.Kill(); Write-Warning 'timed out' }
Get-ChildItem $shots -Filter *.png | Select-Object Name, Length
Select-String -Path (Join-Path $ProjectRoot 'Saved\Logs\Bezi.log') -Pattern 'BeziShots: level|BeziProtoShots: prototype' | ForEach-Object { $_.Line }
if ($Out) { New-Item -ItemType Directory -Force $Out | Out-Null; Copy-Item "$shots\*.png" $Out -Force; Write-Host "copied to $Out" }
