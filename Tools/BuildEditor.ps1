# Compile the editor target (C++ changes). Usage: powershell -File Tools\BuildEditor.ps1
. "$PSScriptRoot\Env.ps1"
& $BuildBat BeziEditor Win64 Development "-Project=$UProject" -WaitMutex -NoHotReloadFromIDE
exit $LASTEXITCODE
