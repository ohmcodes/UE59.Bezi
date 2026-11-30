# Builds the web page branding from Branding\mascot-orange*.png (the Bezi mascot, recoloured orange):
#   Branding\splash.png   loading-cover image (Wasm SplashImage)
#   Branding\favicon.png  page icon (Wasm FaviconFile)
# Usage: powershell -File Tools\MakeBranding.ps1
Add-Type -AssemblyName System.Drawing
$dir = Join-Path (Split-Path $PSScriptRoot -Parent) 'Branding'

function New-Canvas([int]$W, [int]$H) {
    $bmp = New-Object System.Drawing.Bitmap $W, $H
    $g = [System.Drawing.Graphics]::FromImage($bmp)
    $g.InterpolationMode = 'HighQualityBicubic'; $g.SmoothingMode = 'AntiAlias'; $g.TextRenderingHint = 'AntiAliasGridFit'
    return $bmp, $g
}

# Splash: mascot over the title on blueprint navy.
$bmp, $g = New-Canvas 1024 576
$g.Clear([System.Drawing.Color]::FromArgb(255, 5, 19, 61))
$pen = New-Object System.Drawing.Pen ([System.Drawing.Color]::FromArgb(60, 64, 140, 255)), 1
for ($x = 0; $x -le 1024; $x += 48) { $g.DrawLine($pen, $x, 0, $x, 576) }
for ($y = 0; $y -le 576; $y += 48) { $g.DrawLine($pen, 0, $y, 1024, $y) }
$m = [System.Drawing.Image]::FromFile((Join-Path $dir 'mascot-orange-tile.png'))
$g.DrawImage($m, 412, 70, 200, 200)
$fmt = New-Object System.Drawing.StringFormat; $fmt.Alignment = 'Center'
$title = New-Object System.Drawing.Font 'Segoe UI', 64, ([System.Drawing.FontStyle]::Bold), 'Pixel'
$tag = New-Object System.Drawing.Font 'Segoe UI', 26, ([System.Drawing.FontStyle]::Regular), 'Pixel'
$g.DrawString('PARADOX WORKSHOP', $title, (New-Object System.Drawing.SolidBrush ([System.Drawing.Color]::FromArgb(255, 120, 230, 255))), (New-Object System.Drawing.RectangleF 0, 300, 1024, 90), $fmt)
$g.DrawString('Reality has rules. You have parts.', $tag, [System.Drawing.Brushes]::White, (New-Object System.Drawing.RectangleF 0, 392, 1024, 40), $fmt)
$bmp.Save((Join-Path $dir 'splash.png'), [System.Drawing.Imaging.ImageFormat]::Png)
$g.Dispose(); $bmp.Dispose()

# Favicon.
$bmp, $g = New-Canvas 64 64
$g.DrawImage($m, 0, 0, 64, 64)
$bmp.Save((Join-Path $dir 'favicon.png'), [System.Drawing.Imaging.ImageFormat]::Png)
$g.Dispose(); $bmp.Dispose(); $m.Dispose()
Get-ChildItem $dir -Filter *.png | Select-Object Name, Length
