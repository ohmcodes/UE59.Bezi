# Serve the packaged web build locally with the headers it needs (COOP/COEP, ranges).
# Usage: powershell -File Tools\ServeWeb.ps1   then open http://127.0.0.1:8900/ in Chrome or Edge.
param([int]$Port = 8900)
. "$PSScriptRoot\Env.ps1"
$root = Join-Path $ProjectRoot 'Build\Web\Wasm'
& $EnginePython (Join-Path $EngineRoot 'Engine\Platforms\Wasm\Build\Tools\web\serve.py') --root $root --port $Port
