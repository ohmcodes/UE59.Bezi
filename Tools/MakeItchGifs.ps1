# Builds the animated itch.io media from Tools\Capture.ps1 frame folders into docs\media\itch:
#   gif_1..5.gif       640x360 screenshots (itch shows GIF screenshots animated)
#   cover_630x500.gif  animated cover with the title over gameplay
# Usage: powershell -File Tools\MakeItchGifs.ps1   (captures needed: L2 L7 L12 L13 P2)
Add-Type -AssemblyName System.Drawing
$root = Split-Path $PSScriptRoot -Parent
$out = Join-Path $root 'docs\media\itch'
$i = 1
foreach ($t in @('L2', 'L7', 'L12', 'L13', 'P2')) {
    & "$PSScriptRoot\MakeGif.ps1" -Tag $t -Out (Join-Path $out "gif_$i.gif")
    $i++
}

# Title overlay for the cover (transparent PNG).
$bmp = New-Object System.Drawing.Bitmap 630, 500
$g = [System.Drawing.Graphics]::FromImage($bmp)
$g.SmoothingMode = 'AntiAlias'; $g.TextRenderingHint = 'AntiAliasGridFit'
$band = New-Object System.Drawing.Drawing2D.LinearGradientBrush (New-Object System.Drawing.Rectangle 0, 0, 630, 190), ([System.Drawing.Color]::FromArgb(235, 3, 10, 35)), ([System.Drawing.Color]::FromArgb(0, 3, 10, 35)), 90
$g.FillRectangle($band, 0, 0, 630, 190)
$m = [System.Drawing.Image]::FromFile((Join-Path $root 'Branding\mascot-orange.png'))
$g.DrawImage($m, 552, 418, 70, 70)
$fmt = New-Object System.Drawing.StringFormat; $fmt.Alignment = 'Center'
$title = New-Object System.Drawing.Font 'Segoe UI', 46, ([System.Drawing.FontStyle]::Bold), 'Pixel'
$tag = New-Object System.Drawing.Font 'Segoe UI', 21, ([System.Drawing.FontStyle]::Regular), 'Pixel'
$g.DrawString('PARADOX WORKSHOP', $title, (New-Object System.Drawing.SolidBrush ([System.Drawing.Color]::FromArgb(170, 0, 0, 0))), (New-Object System.Drawing.RectangleF 3, 23, 630, 70), $fmt)
$g.DrawString('PARADOX WORKSHOP', $title, (New-Object System.Drawing.SolidBrush ([System.Drawing.Color]::FromArgb(255, 120, 230, 255))), (New-Object System.Drawing.RectangleF 0, 20, 630, 70), $fmt)
$g.DrawString('Reality has rules. You have parts.', $tag, [System.Drawing.Brushes]::White, (New-Object System.Drawing.RectangleF 0, 82, 630, 40), $fmt)
$overlay = Join-Path $root 'Saved\cover_overlay.png'
$bmp.Save($overlay, [System.Drawing.Imaging.ImageFormat]::Png)
$g.Dispose(); $bmp.Dispose(); $m.Dispose()

# Cover: 630x500 cut straight out of the level 2 capture (1:1 pixels), title on top.
$frames = Join-Path $root 'Saved\Capture\L2\f_%04d.png'
$cover = Join-Path $out 'cover_630x500.gif'
$vf = "[0:v]trim=end_frame=72,setpts=PTS-STARTPTS,crop=630:500:325:120[bg];[bg][1:v]overlay=0:0,split[a][b];[a]palettegen=max_colors=128:stats_mode=diff[p];[b][p]paletteuse=dither=bayer:bayer_scale=4:diff_mode=rectangle"
ffmpeg -hide_banner -loglevel error -y -framerate 15 -i $frames -i $overlay -filter_complex $vf -loop 0 $cover
# A still version (itch also accepts PNG covers).
ffmpeg -hide_banner -loglevel error -y -i $cover -vf "select=eq(n\,52)" -frames:v 1 (Join-Path $out 'cover_630x500.png')
Get-ChildItem $out -Filter *.gif | Select-Object Name, @{n = 'MB'; e = { [math]::Round($_.Length / 1MB, 2) } }
