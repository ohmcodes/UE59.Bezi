# Package the Wasm (web) build to Build\Web\Wasm. Usage: powershell -File Tools\PackageWeb.ps1 [-Config Shipping|Development]
param([string]$Config = 'Shipping')
. "$PSScriptRoot\Env.ps1"
$out = Join-Path $ProjectRoot 'Build\Web'
& $UAT BuildCookRun "-project=$UProject" -platform=Wasm "-clientconfig=$Config" -build -cook -stage -pak -iostore -package -archive "-archivedirectory=$out" -map=/Game/Maps/Workshop -unattended -utf8output -nop4 '-AdditionalCookerOptions=-unattended -nopause -nosplash -nullrhi'
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
& $EnginePython (Join-Path $EngineRoot 'Engine\Platforms\Wasm\Build\Tools\deploy\check_stage.py') (Join-Path $out 'Wasm')
exit $LASTEXITCODE
