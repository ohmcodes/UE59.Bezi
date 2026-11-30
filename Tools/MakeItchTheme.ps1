# itch.io page theme images into docs\media\itch:
#   banner_960x240.png     page banner (itch shows banners up to 960 px wide)
#   background_tile.png    256x256 seamless blueprint grid (Background image, set to Repeat)
#   embed_bg_1280x720.png  shown behind the game before it starts (Embed background)
# Usage: powershell -File Tools\MakeItchTheme.ps1
Add-Type -AssemblyName System.Drawing
$root = Split-Path $PSScriptRoot -Parent
$out = Join-Path $root 'docs\media\itch'
$navy = [System.Drawing.Color]::FromArgb(255, 5, 19, 61)
$cyan = [System.Drawing.Color]::FromArgb(255, 120, 230, 255)
$m = [System.Drawing.Image]::FromFile((Join-Path $root 'Branding\mascot-orange.png'))

function New-G($bmp) {
    $g = [System.Drawing.Graphics]::FromImage($bmp)
    $g.SmoothingMode = 'AntiAlias'; $g.TextRenderingHint = 'AntiAliasGridFit'; $g.InterpolationMode = 'HighQualityBicubic'
    return $g
}
function Draw-Grid($g, [int]$W, [int]$H, [int]$Step) {
    $minor = New-Object System.Drawing.Pen ([System.Drawing.Color]::FromArgb(45, 64, 140, 255)), 1
    $major = New-Object System.Drawing.Pen ([System.Drawing.Color]::FromArgb(90, 64, 140, 255)), 2
    for ($x = 0; $x -lt $W; $x += $Step) { $g.DrawLine($(if ($x % ($Step * 4) -eq 0) { $major } else { $minor }), $x, 0, $x, $H) }
    for ($y = 0; $y -lt $H; $y += $Step) { $g.DrawLine($(if ($y % ($Step * 4) -eq 0) { $major } else { $minor }), 0, $y, $W, $y) }
}

# Background tile (seamless: 256 = 4 x 64).
$bmp = New-Object System.Drawing.Bitmap 256, 256; $g = New-G $bmp
$g.Clear($navy); Draw-Grid $g 256 256 32
$bmp.Save((Join-Path $out 'background_tile.png'), [System.Drawing.Imaging.ImageFormat]::Png); $g.Dispose(); $bmp.Dispose()

# Banner.
$bmp = New-Object System.Drawing.Bitmap 960, 240; $g = New-G $bmp
$g.Clear($navy); Draw-Grid $g 960 240 24
$g.DrawImage($m, 30, 40, 180, 180)
$title = New-Object System.Drawing.Font 'Segoe UI', 58, ([System.Drawing.FontStyle]::Bold), 'Pixel'
$tag = New-Object System.Drawing.Font 'Segoe UI', 28, ([System.Drawing.FontStyle]::Regular), 'Pixel'
$g.DrawString('PARADOX WORKSHOP', $title, (New-Object System.Drawing.SolidBrush ([System.Drawing.Color]::FromArgb(170, 0, 0, 0))), 233, 63)
$g.DrawString('PARADOX WORKSHOP', $title, (New-Object System.Drawing.SolidBrush $cyan), 230, 60)
$g.DrawString('Reality has rules. You have parts.', $tag, [System.Drawing.Brushes]::White, 236, 140)
$bmp.Save((Join-Path $out 'banner_960x240.png'), [System.Drawing.Imaging.ImageFormat]::Png); $g.Dispose(); $bmp.Dispose()

# Embed background: the loading splash at the embed size.
$bmp = New-Object System.Drawing.Bitmap 1280, 720; $g = New-G $bmp
$g.Clear($navy); Draw-Grid $g 1280 720 40
$g.DrawImage($m, 540, 110, 200, 200)
$fmt = New-Object System.Drawing.StringFormat; $fmt.Alignment = 'Center'
$t2 = New-Object System.Drawing.Font 'Segoe UI', 80, ([System.Drawing.FontStyle]::Bold), 'Pixel'
$g.DrawString('PARADOX WORKSHOP', $t2, (New-Object System.Drawing.SolidBrush $cyan), (New-Object System.Drawing.RectangleF 0, 330, 1280, 110), $fmt)
$g.DrawString('Click to play  |  Chrome or Edge recommended', $tag, [System.Drawing.Brushes]::White, (New-Object System.Drawing.RectangleF 0, 450, 1280, 50), $fmt)
$bmp.Save((Join-Path $out 'embed_bg_1280x720.png'), [System.Drawing.Imaging.ImageFormat]::Png); $g.Dispose(); $bmp.Dispose()
$m.Dispose()
Get-ChildItem $out -Filter *.png | Select-Object Name, Length
