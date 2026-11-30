# 30-second trailer (docs\media\itch\trailer.mp4, 1280x720, 30 fps) from Tools\Capture.ps1 clips + the game's music.
# Needs captures: L2 L7 L13 L16 P2. Optional: -Music path\to\track.wav|mp3 to use other music.
# Usage: powershell -File Tools\MakeTrailer.ps1 [-Music file]
param([string]$Music = '')
$root = Split-Path $PSScriptRoot -Parent
$tmp = Join-Path $root 'Saved\Trailer'
New-Item -ItemType Directory -Force $tmp | Out-Null
$out = Join-Path $root 'docs\media\itch\trailer.mp4'
if (-not $Music) { $Music = Join-Path $root 'RawAssets\Audio\S_music.wav' }
$font = 'C\:/Windows/Fonts/segoeuib.ttf'
$enc = @('-c:v', 'libx264', '-pix_fmt', 'yuv420p', '-r', '30', '-preset', 'medium', '-crf', '20')

function Caption([string]$Text) {
    "drawtext=fontfile='$font':text='$Text':fontcolor=white:fontsize=44:box=1:boxcolor=0x05133D@0.8:boxborderw=18:x=(w-text_w)/2:y=h-120"
}

# Title and end cards from the branding images.
ffmpeg -hide_banner -loglevel error -y -loop 1 -t 3 -i (Join-Path $root 'Branding\splash.png') -vf "scale=1280:720,fade=in:0:10" @enc (Join-Path $tmp 's0.mp4')
ffmpeg -hide_banner -loglevel error -y -loop 1 -t 3.5 -i (Join-Path $root 'docs\media\itch\embed_bg_1280x720.png') -vf "drawbox=y=440:h=70:w=iw:color=0x05133D:t=fill,drawtext=fontfile='$font':text='Free in your browser  -  Bezi Jam 15':fontcolor=white:fontsize=40:x=(w-text_w)/2:y=455,fade=out:st=2.7:d=0.8" @enc (Join-Path $tmp 's6.mp4')

# Gameplay clips: tag, start second, duration, caption.
$clips = @(
    @('L2', 1.0, 4.5, 'Build the impossible. Gravity points where you say.'),
    @('L7', 2.5, 4.5, 'Fold space with portals.'),
    @('L13', 3.0, 4.5, 'Bridges crumble. Find another way back.'),
    @('L16', 3.0, 5.0, 'Your past self comes back to help.'),
    @('P2', 1.0, 3.5, 'Bonus - 10 prototype experiments.')
)
$i = 1
foreach ($c in $clips) {
    $frames = Join-Path $root "Saved\Capture\$($c[0])\f_%04d.png"
    ffmpeg -hide_banner -loglevel error -y -framerate 15 -i $frames -vf "trim=start=$($c[1]):duration=$($c[2]),setpts=PTS-STARTPTS,scale=1280:720,$(Caption $c[3])" @enc (Join-Path $tmp "s$i.mp4")
    $i++
}

$list = Join-Path $tmp 'list.txt'
(0..6 | ForEach-Object { "file 's$_.mp4'" }) | Set-Content $list -Encoding ascii
$video = Join-Path $tmp 'video.mp4'
ffmpeg -hide_banner -loglevel error -y -f concat -safe 0 -i $list -c copy $video
$dur = [double](ffprobe -v error -show_entries format=duration -of csv=p=0 $video)
$fadeAt = [math]::Max(0, $dur - 1.5)
ffmpeg -hide_banner -loglevel error -y -i $video -stream_loop -1 -i $Music -map 0:v -map 1:a -c:v copy -c:a aac -b:a 160k -af "afade=in:0:d=0.5,afade=out:st=${fadeAt}:d=1.5" -t $dur -movflags +faststart $out
Get-Item $out | Select-Object Name, @{n = 'MB'; e = { [math]::Round($_.Length / 1MB, 2) } }, @{n = 'Seconds'; e = { $dur } }

