# Test machines only. Packs the release candidate, signs it with a certificate made here, and checks the signature on the real
# bundle: that it is accepted, that a changed copy is refused, and that what gets installed is the same program.
param([Parameter(Mandatory)][string]$Arch)
$ErrorActionPreference = 'Stop'
$lines = @('## The signed package', '', '| check | result | note |', '| --- | --- | --- |'); $script:bad = 0
function Check($what, $good, $note = '') { if (!$good) { $script:bad++ }; $script:lines += "| $what | $(if ($good) { 'PASS' } else { 'FAIL' }) | $note |"; "$(if ($good) { 'PASS' } else { 'FAIL' }) $what $note" }
try {
    & package\build.ps1 -Exe @{ x64 = 'rc\x64\teleprompter.exe'; arm64 = 'rc\arm64\teleprompter.exe' } -Out out
    $bundle = 'out\teleprompter.msixbundle'
    Check 'before signing, the bundle has no signature' ((Get-AuthenticodeSignature $bundle).Status -ne 'Valid') (Get-AuthenticodeSignature $bundle).Status
    $id = Get-Content package\identity.json -Raw | ConvertFrom-Json
    $c = New-SelfSignedCertificate -Type CodeSigningCert -Subject $id.publisher -CertStoreLocation Cert:\CurrentUser\My
    Export-Certificate -Cert $c -FilePath test.cer | Out-Null
    Import-Certificate -FilePath test.cer -CertStoreLocation Cert:\LocalMachine\TrustedPeople | Out-Null
    Import-Certificate -FilePath test.cer -CertStoreLocation Cert:\LocalMachine\Root | Out-Null
    $host64 = if ($env:PROCESSOR_ARCHITECTURE -eq 'ARM64') { 'arm64' } else { 'x64' }
    $tool = (Get-ChildItem "${env:ProgramFiles(x86)}\Windows Kits\10\bin\10.*\$host64\signtool.exe" | Select-Object -Last 1).FullName
    & $tool sign /fd SHA256 /sha1 $c.Thumbprint $bundle | Out-Host
    & $tool verify /pa /v $bundle | Out-Host
    Check 'signtool accepts the signature on the bundle' ($LASTEXITCODE -eq 0) "test certificate $($id.publisher)"
    $s = Get-AuthenticodeSignature $bundle
    Check 'Windows calls the signature valid, from the publisher in the package' ($s.Status -eq 'Valid' -and $s.SignerCertificate.Thumbprint -eq $c.Thumbprint -and $s.SignerCertificate.Subject -eq $id.publisher) $s.Status
    $b = [IO.File]::ReadAllBytes("$pwd\$bundle"); $i = [int]($b.Length / 2); $b[$i] = $b[$i] -bxor 255; [IO.File]::WriteAllBytes("$pwd\changed.msixbundle", $b)
    $ErrorActionPreference = 'Continue'; & $tool verify /pa changed.msixbundle 2>&1 | Out-Host; $refused = $LASTEXITCODE -ne 0; $ErrorActionPreference = 'Stop'
    Check 'a bundle with one changed byte is refused' $refused
    Add-AppxPackage $bundle
    $p = Get-AppxPackage $id.name
    Check 'it installs, for this processor' ($p.Status -eq 'Ok' -and "$($p.Architecture)" -eq $Arch) "$($p.PackageFullName), signature kind $($p.SignatureKind)"
    $a = (Get-FileHash "$($p.InstallLocation)\teleprompter.exe").Hash; $r = (Get-FileHash "rc\$Arch\teleprompter.exe").Hash
    Check 'the installed program is the release candidate, byte for byte' ($a -eq $r) $a.ToLower()
    Start-Process "$env:LOCALAPPDATA\Microsoft\WindowsApps\teleprompter.exe"; Start-Sleep 4
    $up = Get-Process teleprompter -ErrorAction SilentlyContinue
    Check 'the installed program starts and stays open' ($up -and $up.Path -like "$($p.InstallLocation)*") $up.Path
    $up | Stop-Process -Force -ErrorAction SilentlyContinue
} catch { Check 'the package test ran to its end' $false "$_" }
$lines | Out-File package-results.md -Encoding utf8
exit $script:bad
