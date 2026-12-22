<#
.SYNOPSIS
Verifies PE security flags, zero-network import integrity, manifest presence, and Authenticode/MSIX signing.
#>
param(
    [Parameter(Mandatory)][string]$TargetPath,
    [string]$PfxPath = '',
    [string]$PfxPassword = '',
    [string]$TimestampUrl = 'http://timestamp.digicert.com'
)
$ErrorActionPreference = 'Stop'

if (!(Test-Path $TargetPath)) { throw "Target not found: $TargetPath" }
$ext = [IO.Path]::GetExtension($TargetPath).ToLowerInvariant()

if ($ext -eq '.exe') {
    $bytes = [IO.File]::ReadAllBytes($TargetPath)
    $pe = [BitConverter]::ToInt32($bytes, 0x3c)
    $dllChars = [BitConverter]::ToUInt16($bytes, $pe + 24 + 70)
    $aslr = ($dllChars -band 0x0040) -ne 0
    $nx   = ($dllChars -band 0x0100) -ne 0
    $cfg  = ($dllChars -band 0x4000) -ne 0
    $ascii = [Text.Encoding]::ASCII.GetString($bytes)
    $hasManifest = $ascii -match '<assembly[\s\S]*?</assembly>'
    $netDlls = @('ws2_32.dll','winhttp.dll','wininet.dll','dnsapi.dll') | Where-Object { $ascii.ToLowerInvariant().Contains($_) }
    Write-Output "PE Audit ($TargetPath): ASLR=$aslr NX=$nx CFG=$cfg EmbeddedManifest=$hasManifest NetworkDLLs=$($netDlls.Count)"
    if ($netDlls.Count -gt 0) { throw "Unexpected network DLL imports found: $($netDlls -join ', ')" }
}

if ($PfxPath) {
    $sdk = Get-ChildItem "${env:ProgramFiles(x86)}\Windows Kits\10\bin\10.*\x64\signtool.exe" -ErrorAction SilentlyContinue |
           Sort-Object { [version]$_.Directory.Parent.Name } | Select-Object -Last 1
    if (!$sdk) { throw 'signtool.exe (Windows SDK) is required for signing.' }
    $signArgs = @('sign', '/fd', 'SHA256', '/f', $PfxPath)
    if ($PfxPassword) { $signArgs += @('/p', $PfxPassword) }
    if ($TimestampUrl) { $signArgs += @('/tr', $TimestampUrl, '/td', 'SHA256') }
    $signArgs += $TargetPath
    & $sdk.FullName @signArgs
    if ($LASTEXITCODE) { throw "signtool sign failed with exit code $LASTEXITCODE" }
    & $sdk.FullName verify /pa /v $TargetPath
    if ($LASTEXITCODE) { throw "signtool verify failed with exit code $LASTEXITCODE" }
} else {
    Get-AuthenticodeSignature $TargetPath | Select-Object Status, StatusMessage, SignerCertificate | Format-List
}
