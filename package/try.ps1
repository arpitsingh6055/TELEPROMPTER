# Starts a program and says whether Windows let it run. Works in the restricted PowerShell that the policy leaves.
param([string]$Name, [string]$Path, [string]$Process = 'teleprompter')
$text = ''
try { Start-Process $Path } catch { $text = "$_" }
Start-Sleep 4
$up = Get-Process $Process -ErrorAction SilentlyContinue
"TRY $Name : " + $(if ($up) { 'runs, ' + ($up | Select-Object -First 1).Path } else { "BLOCKED $text" })
$up | Stop-Process -Force -ErrorAction SilentlyContinue
