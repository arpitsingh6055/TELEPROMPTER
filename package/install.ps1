# Test machines only: signs the bundle and the test programs with a certificate made here, trusts that certificate, and installs the package.
$ErrorActionPreference = 'Stop'
$publisher = (Get-Content "$PSScriptRoot\identity.json" -Raw | ConvertFrom-Json).publisher
$c = New-SelfSignedCertificate -Type CodeSigningCert -Subject $publisher -CertStoreLocation Cert:\CurrentUser\My
Export-Certificate -Cert $c -FilePath test.cer | Out-Null
Import-Certificate -FilePath test.cer -CertStoreLocation Cert:\LocalMachine\TrustedPeople | Out-Null
$tool = Get-ChildItem "${env:ProgramFiles(x86)}\Windows Kits\10\bin\10.*\x64\signtool.exe" | Select-Object -Last 1
& $tool.FullName sign /fd SHA256 /sha1 $c.Thumbprint out\teleprompter.msixbundle apptest.exe control.exe
if ($LASTEXITCODE) { throw 'signing failed' }
Add-AppxPackage out\teleprompter.msixbundle
$p = Get-AppxPackage Teleprompter.Test
$p | Format-List PackageFullName, PackageFamilyName, Architecture, SignatureKind, Status, InstallLocation
Get-ChildItem $p.InstallLocation -Recurse -File | Where-Object Extension -ne .png | Format-Table Length, FullName -AutoSize
