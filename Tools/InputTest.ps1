# End-to-end input test: runs the game (-game) and drives Slate buttons, board clicks and keys synthetically.
# Prints PASS/FAIL lines. Usage: powershell -File Tools\InputTest.ps1
. "$PSScriptRoot\Env.ps1"
$p = Start-Process -FilePath $Editor -ArgumentList "`"$UProject`"", '-game', '-windowed', '-ResX=1280', '-ResY=720', '-nosound', '-nosplash', '-BeziInputTest', '-log' -PassThru
if (-not $p.WaitForExit(300000)) { $p.Kill(); Write-Warning 'timed out' }
Select-String -Path (Join-Path $ProjectRoot 'Saved\Logs\Bezi.log') -Pattern 'BeziInput:' | ForEach-Object { $_.Line -replace '^.*BeziInput: ', '' }
