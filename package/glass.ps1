# Test machines only: they have no graphics card, so Windows leaves out the blur behind windows. This tells it to blur anyway.
reg add "HKLM\SOFTWARE\Microsoft\Windows\Dwm" /v ForceEffectMode /t REG_DWORD /d 2 /f
Stop-Process -Name dwm -Force
Start-Sleep 5
exit 0
