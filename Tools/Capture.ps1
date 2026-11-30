# Records a level or prototype being built and solved, frame by frame, at a fixed 15 fps (Saved\Capture\<tag>\f_*.png).
# Usage: powershell -File Tools\Capture.ps1 -Tag L12      (level 12)
#        powershell -File Tools\Capture.ps1 -Tag P2       (prototype 2)
param([Parameter(Mandatory = $true)][string]$Tag, [int]$ResX = 1280, [int]$ResY = 720, [int]$Fps = 15)
. "$PSScriptRoot\Env.ps1"
$dir = Join-Path $ProjectRoot "Saved\Capture\$Tag"
if (Test-Path $dir) { Remove-Item $dir -Recurse -Force }
$p = Start-Process -FilePath $Editor -ArgumentList "`"$UProject`"", '-game', '-windowed', "-ResX=$ResX", "-ResY=$ResY", '-nosound', '-nosplash', '-benchmark', "-fps=$Fps", "-BeziCapture=$Tag", '-log' -PassThru
if (-not $p.WaitForExit(900000)) { $p.Kill(); Write-Warning 'timed out' }
$n = (Get-ChildItem $dir -Filter *.png -ErrorAction SilentlyContinue).Count
Write-Host "$Tag : $n frames in $dir"
