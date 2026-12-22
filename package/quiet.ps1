# Test machines only: closes the pop-ups that would land in the captures.
reg add HKCU\Software\Microsoft\Windows\CurrentVersion\Explorer\AutoplayHandlers /v DisableAutoplay /t REG_DWORD /d 1 /f
reg add HKCU\Software\Microsoft\Windows\CurrentVersion\PushNotifications /v ToastEnabled /t REG_DWORD /d 0 /f
if ([Environment]::OSVersion.Version.Build -ge 22000 -and (Get-CimInstance Win32_OperatingSystem).ProductType -eq 1) {
    Stop-Service ShellHWDetection -Force -ErrorAction SilentlyContinue
    Get-Service WpnUserService* | Stop-Service -Force -ErrorAction SilentlyContinue
    reg add "HKLM\SOFTWARE\Microsoft\Windows NT\CurrentVersion\Image File Execution Options\wsl.exe" /v Debugger /t REG_SZ /d systray.exe /f
    Get-Process WindowsTerminal, wsl -ErrorAction SilentlyContinue | Stop-Process -Force -ErrorAction SilentlyContinue
    Start-Sleep 1
}
Get-Process ShellExperienceHost, StartMenuExperienceHost, SearchHost, WWAHost, UserOOBEBroker, WebExperienceHostApp, CloudExperienceHostBroker, OOBENetworkConnectionFlow -ErrorAction SilentlyContinue | Stop-Process -Force -ErrorAction SilentlyContinue
exit 0
