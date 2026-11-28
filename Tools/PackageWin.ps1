# Package the Windows build to Build\Win64. Usage: powershell -File Tools\PackageWin.ps1
. "$PSScriptRoot\Env.ps1"
$out = Join-Path $ProjectRoot 'Build\Win64'
& $UAT BuildCookRun "-project=$UProject" -platform=Win64 -clientconfig=Shipping -build -cook -stage -pak -iostore -package -archive "-archivedirectory=$out" -map=/Game/Maps/Workshop -unattended -utf8output -nop4 -prereqs
exit $LASTEXITCODE
