# Make the itch.io uploads from the packaged builds:
#   Build\Itch\ParadoxWorkshop-Web.zip  (HTML project; tick "SharedArrayBuffer support" in Embed options)
#   Build\Itch\ParadoxWorkshop-Win64.zip (downloadable fallback for browsers without WebGPU)
# Usage: powershell -File Tools\ZipForItch.ps1
. "$PSScriptRoot\Env.ps1"
$itch = Join-Path $ProjectRoot 'Build\Itch'
New-Item -ItemType Directory -Force $itch | Out-Null

$web = Join-Path $ProjectRoot 'Build\Web\Wasm'
if (Test-Path (Join-Path $web 'index.html')) {
    # The engine's deploy planner knows which files a public stage must (not) contain; let it check first.
    & $EnginePython (Join-Path $EngineRoot 'Engine\Platforms\Wasm\Build\Tools\deploy\check_stage.py') $web
    if ($LASTEXITCODE -ne 0) { Write-Error 'check_stage failed; not zipping the web build'; exit 1 }
    $zip = Join-Path $itch 'ParadoxWorkshop-Web.zip'
    if (Test-Path $zip) { Remove-Item $zip -Force }
    # Skip stray archives (e.g. a hand-made Wasm.zip left in the stage) so they don't end up inside the upload.
    $items = Get-ChildItem $web | Where-Object { $_.Extension -ne '.zip' }
    Compress-Archive -Path $items.FullName -DestinationPath $zip -CompressionLevel Optimal
    $count = (Get-ChildItem $web -Recurse -File).Count
    $mb = [math]::Round((Get-ChildItem $web -Recurse -File | Measure-Object Length -Sum).Sum / 1MB, 1)
    Write-Host "Web zip: $zip ($count files, $mb MB unpacked; itch limits: 1000 files, 500 MB)"
} else {
    Write-Warning "No web build at $web. Run Tools\PackageWeb.ps1 first."
}

$win = Join-Path $ProjectRoot 'Build\Win64'
if (Test-Path (Join-Path $win 'Bezi.exe')) {
    # Debug symbols (~240 MB) don't belong in a player download; keep them beside the build for crash symbolication.
    $dbg = Join-Path $ProjectRoot 'Build\Win64-Debug'
    New-Item -ItemType Directory -Force $dbg | Out-Null
    Get-ChildItem $win -Recurse -Include *.pdb, Manifest_*.txt -File | ForEach-Object { Move-Item $_.FullName $dbg -Force }
    $zip = Join-Path $itch 'ParadoxWorkshop-Win64.zip'
    if (Test-Path $zip) { Remove-Item $zip -Force }
    Compress-Archive -Path (Join-Path $win '*') -DestinationPath $zip -CompressionLevel Optimal
    Write-Host "Win64 zip: $zip"
} else {
    Write-Warning "No Windows build at $win. Run Tools\PackageWin.ps1 first."
}
