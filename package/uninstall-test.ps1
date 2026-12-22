# Test machines only: checks that the installed app keeps the script in its own storage, brings it back, and that uninstalling removes it.
$ErrorActionPreference = 'Stop'
$alias = "$env:LOCALAPPDATA\Microsoft\WindowsApps\teleprompter.exe"
$plain = "$env:LOCALAPPDATA\Teleprompter"
$own = (Get-Item "$env:LOCALAPPDATA\Packages\Teleprompter.Test_*").FullName
$bad = 0
function Say($what, $good) { if (!$good) { $script:bad++ }; "KEEP $(if ($good) { 'PASS' } else { '**FAIL**' }) $what" }
function Run { Start-Process $alias; Start-Sleep 3; $q = Get-Process teleprompter; [void]$q.CloseMainWindow(); if (!$q.WaitForExit(4000)) { taskkill /im teleprompter.exe | Out-Null; Start-Sleep 2 }; Get-Process teleprompter -ErrorAction SilentlyContinue | Stop-Process -Force }

Get-Process teleprompter -ErrorAction SilentlyContinue | Stop-Process -Force
Remove-Item $plain -Recurse -Force -ErrorAction SilentlyContinue      # left by the test build, which is not in a package
Remove-Item "$own\LocalCache\Local\Teleprompter" -Recurse -Force -ErrorAction SilentlyContinue
Run
Get-ChildItem "$own\LocalCache" -Recurse -File | ForEach-Object { "KEEP file $($_.FullName.Substring($own.Length)) $($_.Length)" }
Say 'settings are in the storage of the package' (Test-Path "$own\LocalCache\Local\Teleprompter\settings.ini")
Say 'nothing is written outside it' (!(Test-Path $plain))
Get-AppxPackage Teleprompter.Test | Remove-AppxPackage
Start-Sleep 2
Say 'uninstalling removes the program' (!(Get-AppxPackage Teleprompter.Test) -and !(Test-Path $alias))
Say 'uninstalling removes the saved text and settings' (!(Test-Path "$own\LocalCache\Local\Teleprompter"))

# Someone who used the plain program before: the package finds their script.
New-Item $plain -ItemType Directory | Out-Null
$text = "# From before`nthis script was here first"
[IO.File]::WriteAllText("$plain\script.txt", $text)
Add-AppxPackage out\teleprompter.msixbundle
$env:TELEPROMPTER_TEST = '1'
Add-Type -Namespace W -Name U -MemberDefinition '[DllImport("user32.dll",CharSet=CharSet.Unicode)] public static extern IntPtr FindWindow(string c, string t); [DllImport("user32.dll")] public static extern IntPtr SendMessage(IntPtr h, uint m, IntPtr w, IntPtr l);'
$i = New-Object Diagnostics.ProcessStartInfo $alias      # not through the shell, which would not hand over TELEPROMPTER_TEST
$i.UseShellExecute = $false
$p = [Diagnostics.Process]::Start($i)
Start-Sleep 3
$h = [W.U]::FindWindow('TeleprompterHud', 'Teleprompter')
$words = [int][W.U]::SendMessage($h, 0x8004, [IntPtr]0, [IntPtr]0)
Say 'the window is there' ($h -ne [IntPtr]::Zero)
Say "a script from the plain program is picked up, $words of 5 words" ($words -eq 5)
Get-Process teleprompter | Stop-Process -Force
exit $bad
