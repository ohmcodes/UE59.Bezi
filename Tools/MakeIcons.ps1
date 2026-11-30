# Draws the tray icons (RawAssets\Icons\icon_<part>.png, 128x128) to match how each part looks on the board.
# Import with: powershell -File Tools\RunPython.ps1 Tools\Python\import_ui_textures.py
Add-Type -AssemblyName System.Drawing
$out = Join-Path (Split-Path $PSScriptRoot -Parent) 'RawAssets\Icons'
New-Item -ItemType Directory -Force $out | Out-Null

function C([double]$r, [double]$g, [double]$b, [int]$a = 255) { [System.Drawing.Color]::FromArgb($a, [int]($r * 255), [int]($g * 255), [int]($b * 255)) }
function Brush($c) { New-Object System.Drawing.SolidBrush $c }
function Round-Rect($g, $brush, [float]$x, [float]$y, [float]$w, [float]$h, [float]$r) {
    $p = New-Object System.Drawing.Drawing2D.GraphicsPath
    $p.AddArc($x, $y, $r, $r, 180, 90); $p.AddArc($x + $w - $r, $y, $r, $r, 270, 90)
    $p.AddArc($x + $w - $r, $y + $h - $r, $r, $r, 0, 90); $p.AddArc($x, $y + $h - $r, $r, $r, 90, 90); $p.CloseFigure()
    $g.FillPath($brush, $p)
}
function New-Icon([string]$Name, [System.Drawing.Color]$Tile, [scriptblock]$Draw) {
    $bmp = New-Object System.Drawing.Bitmap 128, 128
    $g = [System.Drawing.Graphics]::FromImage($bmp)
    $g.SmoothingMode = 'AntiAlias'
    $g.Clear([System.Drawing.Color]::Transparent)
    Round-Rect $g (Brush $Tile) 6 6 116 116 26
    & $Draw $g
    $bmp.Save((Join-Path $out "icon_$Name.png"), [System.Drawing.Imaging.ImageFormat]::Png)
    $g.Dispose(); $bmp.Dispose()
}

$light = C 1 0.97 0.85
# Gravity Arrow: a bold arrow pointing up.
New-Icon 'arrow' (C 0.85 0.52 0.08) {
    param($g)
    $g.FillRectangle((Brush $light), 54, 52, 20, 50)
    $g.FillPolygon((Brush $light), [System.Drawing.PointF[]]@((New-Object System.Drawing.PointF 64, 20), (New-Object System.Drawing.PointF 96, 60), (New-Object System.Drawing.PointF 32, 60)))
}
# Phase Gate: a glowing ring with a dark core and a bright diamond.
New-Icon 'phase' (C 0.45 0.2 0.65) {
    param($g)
    $g.FillEllipse((Brush (C 0.85 0.6 1)), 22, 22, 84, 84)
    $g.FillEllipse((Brush (C 0.08 0.02 0.16)), 36, 36, 56, 56)
    $g.FillPolygon((Brush (C 1 0.9 1)), [System.Drawing.PointF[]]@((New-Object System.Drawing.PointF 64, 48), (New-Object System.Drawing.PointF 80, 64), (New-Object System.Drawing.PointF 64, 80), (New-Object System.Drawing.PointF 48, 64)))
}
# Portal: a bright ring around a dark hole.
New-Icon 'portal' (C 0.05 0.55 0.45) {
    param($g)
    $g.FillEllipse((Brush (C 0.55 1 0.9)), 16, 16, 96, 96)
    $g.FillEllipse((Brush (C 0 0.08 0.1)), 32, 32, 64, 64)
}
# Shrink Pad: two cones squeezing a small cube.
New-Icon 'shrink' (C 0.75 0.2 0.4) {
    param($g)
    $b = Brush (C 1 0.8 0.88)
    $g.FillPolygon($b, [System.Drawing.PointF[]]@((New-Object System.Drawing.PointF 36, 20), (New-Object System.Drawing.PointF 92, 20), (New-Object System.Drawing.PointF 64, 50)))
    $g.FillPolygon($b, [System.Drawing.PointF[]]@((New-Object System.Drawing.PointF 36, 108), (New-Object System.Drawing.PointF 92, 108), (New-Object System.Drawing.PointF 64, 78)))
    $g.FillRectangle($b, 56, 56, 16, 16)
}
# Echo Splitter: one bright and one fading circle.
New-Icon 'echo' (C 0.15 0.45 0.75) {
    param($g)
    $g.FillEllipse((Brush (C 0.85 0.95 1)), 18, 42, 46, 46)
    $g.FillEllipse((Brush (C 0.6 0.8 1 150)), 66, 42, 46, 46)
}
Get-ChildItem $out | Select-Object Name, Length
