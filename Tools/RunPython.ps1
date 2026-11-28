# Run an editor Python script headless. Usage: powershell -File Tools\RunPython.ps1 Tools\Python\make_assets.py
param([Parameter(Mandatory)][string]$Script)
. "$PSScriptRoot\Env.ps1"
$full = (Resolve-Path $Script).Path -replace '\\', '/'
& $EditorCmd $UProject -run=pythonscript "-script=$full" -unattended -nopause -nosplash -AllowCommandletRendering -stdout -FullStdOutLogOutput
exit $LASTEXITCODE
