# Turns a Tools\Capture.ps1 frame folder into an itch-friendly GIF (palette-optimised, looping).
# Usage: powershell -File Tools\MakeGif.ps1 -Tag L12 -Out docs\media\itch\gif_1.gif [-Width 640] [-Crop "w:h:x:y"]
param([Parameter(Mandatory = $true)][string]$Tag, [Parameter(Mandatory = $true)][string]$Out, [int]$Width = 640, [string]$Crop = '', [int]$Height = -1, [int]$Fps = 15)
$root = Split-Path $PSScriptRoot -Parent
$frames = Join-Path $root "Saved\Capture\$Tag\f_%04d.png"
$outPath = if ([System.IO.Path]::IsPathRooted($Out)) { $Out } else { Join-Path $root $Out }
New-Item -ItemType Directory -Force (Split-Path $outPath) | Out-Null
$chain = @()
if ($Crop) { $chain += "crop=$Crop" }
$chain += "scale=${Width}:${Height}:flags=lanczos"
$vf = ($chain -join ',') + ",split[a][b];[a]palettegen=max_colors=128:stats_mode=diff[p];[b][p]paletteuse=dither=bayer:bayer_scale=4:diff_mode=rectangle"
ffmpeg -hide_banner -loglevel error -y -framerate $Fps -i $frames -vf $vf -loop 0 $outPath
Get-Item $outPath | Select-Object Name, @{n = 'MB'; e = { [math]::Round($_.Length / 1MB, 2) } }
