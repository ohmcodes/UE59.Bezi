# Shared paths for the Bezi build scripts. Dot-source this: . "$PSScriptRoot\Env.ps1"
$Global:EngineRoot = 'D:\UE5 Engines\UE_5.9'
$Global:ProjectRoot = Split-Path -Parent $PSScriptRoot
$Global:UProject = Join-Path $ProjectRoot 'Bezi.uproject'
$Global:UAT = Join-Path $EngineRoot 'Engine\Build\BatchFiles\RunUAT.bat'
$Global:BuildBat = Join-Path $EngineRoot 'Engine\Build\BatchFiles\Build.bat'
$Global:EditorCmd = Join-Path $EngineRoot 'Engine\Binaries\Win64\UnrealEditor-Cmd.exe'
$Global:Editor = Join-Path $EngineRoot 'Engine\Binaries\Win64\UnrealEditor.exe'
$Global:EnginePython = Join-Path $EngineRoot 'Engine\Binaries\ThirdParty\Python3\Win64\python.exe'
