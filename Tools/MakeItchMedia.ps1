# Builds the itch.io page images into docs\media\itch:
#   cover_630x500.png / cover_1260x1000.png  (itch cover: 630x500, the 2x version looks sharper)
#   screenshot_1..5.png                      (16:9, 1280x720)
# Usage: powershell -File Tools\MakeItchMedia.ps1
Add-Type -AssemblyName System.Drawing
$root = Split-Path $PSScriptRoot -Parent
$media = Join-Path $root 'docs\media'
$out = Join-Path $media 'itch'
New-Item -ItemType Directory -Force $out | Out-Null

function Save-Cover([string]$Source, [int]$W, [int]$H, [string]$Path) {
    $src = [System.Drawing.Image]::FromFile($Source)
    $bmp = New-Object System.Drawing.Bitmap $W, $H
    $g = [System.Drawing.Graphics]::FromImage($bmp)
    $g.InterpolationMode = 'HighQualityBicubic'
    $g.SmoothingMode = 'AntiAlias'
    $g.TextRenderingHint = 'AntiAliasGridFit'
    # Crop the centre of the gameplay shot to the cover's aspect.
    # 17%-83% of the height: below the HUD card, above the status line and tray.
    $cropH = [int]($src.Height * 0.66)
    $cropW = [int]($cropH * $W / $H)
    $cx = [int](($src.Width - $cropW) / 2)
    $cy = [int]($src.Height * 0.17)
    $g.DrawImage($src, (New-Object System.Drawing.Rectangle 0, 0, $W, $H), (New-Object System.Drawing.Rectangle $cx, $cy, $cropW, $cropH), 'Pixel')
    # Title band.
    $band = New-Object System.Drawing.Drawing2D.LinearGradientBrush (New-Object System.Drawing.Rectangle 0, 0, $W, ([int]($H * 0.42))), ([System.Drawing.Color]::FromArgb(235, 3, 10, 35)), ([System.Drawing.Color]::FromArgb(0, 3, 10, 35)), 90
    $g.FillRectangle($band, 0, 0, $W, [int]($H * 0.42))
    $s = $W / 630.0
    $fmt = New-Object System.Drawing.StringFormat
    $fmt.Alignment = 'Center'
    $title = New-Object System.Drawing.Font 'Segoe UI', ([float](44 * $s)), ([System.Drawing.FontStyle]::Bold), 'Pixel'
    $tag = New-Object System.Drawing.Font 'Segoe UI', ([float](20 * $s)), ([System.Drawing.FontStyle]::Regular), 'Pixel'
    $shadow = New-Object System.Drawing.SolidBrush ([System.Drawing.Color]::FromArgb(160, 0, 0, 0))
    $cyan = New-Object System.Drawing.SolidBrush ([System.Drawing.Color]::FromArgb(255, 120, 230, 255))
    $white = New-Object System.Drawing.SolidBrush ([System.Drawing.Color]::White)
    $g.DrawString('PARADOX WORKSHOP', $title, $shadow, (New-Object System.Drawing.RectangleF ([float](3 * $s)), ([float](33 * $s)), $W, ([float](70 * $s))), $fmt)
    $g.DrawString('PARADOX WORKSHOP', $title, $cyan, (New-Object System.Drawing.RectangleF 0, ([float](30 * $s)), $W, ([float](70 * $s))), $fmt)
    $g.DrawString('Reality has rules. You have parts.', $tag, $white, (New-Object System.Drawing.RectangleF 0, ([float](92 * $s)), $W, ([float](40 * $s))), $fmt)
    $bmp.Save($Path, [System.Drawing.Imaging.ImageFormat]::Png)
    $g.Dispose(); $bmp.Dispose(); $src.Dispose()
}

$coverSrc = Join-Path $media 'shots\07_b_run.png'
Save-Cover $coverSrc 630 500 (Join-Path $out 'cover_630x500.png')
Save-Cover $coverSrc 1260 1000 (Join-Path $out 'cover_1260x1000.png')

$shots = @('shots\00_title.png', 'shots\04_b_run.png', 'shots\07_b_run.png', 'shots\12_b_run.png', 'proto\p00_menu.png')
$i = 1
foreach ($s in $shots) {
    $src = [System.Drawing.Image]::FromFile((Join-Path $media $s))
    $bmp = New-Object System.Drawing.Bitmap 1280, 720
    $g = [System.Drawing.Graphics]::FromImage($bmp)
    $g.InterpolationMode = 'HighQualityBicubic'
    $g.DrawImage($src, 0, 0, 1280, 720)
    $bmp.Save((Join-Path $out "screenshot_$i.png"), [System.Drawing.Imaging.ImageFormat]::Png)
    $g.Dispose(); $bmp.Dispose(); $src.Dispose()
    $i++
}
Get-ChildItem $out | Select-Object Name, Length
