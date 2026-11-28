# Run the Bezi automation tests headless. Usage: powershell -File Tools\RunTests.ps1
. "$PSScriptRoot\Env.ps1"
& $EditorCmd $UProject "-ExecCmds=Automation RunTests Bezi; Quit" -unattended -nopause -nosplash -nullrhi -stdout -NoSound -TestExit="Automation Test Queue Empty" -log
exit $LASTEXITCODE
