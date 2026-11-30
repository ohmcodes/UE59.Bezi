# Renders every level's empty board (HUD hidden) and crops it to a 320x180 work-order thumbnail in RawAssets\Thumbs.
# Then import: powershell -File Tools\RunPython.ps1 Tools\Python\import_ui_textures.py
. "$PSScriptRoot\Env.ps1"
$shots = Join-Path $ProjectRoot 'Saved\Shots'
if (Test-Path $shots) { Remove-Item "$shots\*" -Force }
$p = Start-Process -FilePath $Editor -ArgumentList "`"$UProject`"", '-game', '-windowed', '-ResX=1280', '-ResY=720', '-nosound', '-nosplash', '-BeziThumbs', '-log' -PassThru
if (-not $p.WaitForExit(600000)) { $p.Kill(); Write-Warning 'timed out' }
$out = Join-Path $ProjectRoot 'RawAssets\Thumbs'
New-Item -ItemType Directory -Force $out | Out-Null
Get-ChildItem $shots -Filter 'thumb_*.png' | ForEach-Object {
    # The board sits in the middle of the frame; keep a 16:9 window around it.
    ffmpeg -hide_banner -loglevel error -y -i $_.FullName -vf "crop=1008:567:136:96,scale=320:180:flags=lanczos" (Join-Path $out $_.Name)
}
Get-ChildItem $out | Select-Object Name, Length
