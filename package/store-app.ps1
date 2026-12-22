# Clipchamp comes with Windows 11, and the Store signs it under a publisher number, as it does for any developer. It shows
# what the Store's signature on a package is, and whether the rules accept it. 'look' runs before the rules are on.
param([ValidateSet('look', 'run')][string]$Do)
$app = Get-AppxPackage Clipchamp.Clipchamp
if (!$app) { 'STORE no Clipchamp on this machine'; exit 0 }
if ($Do -eq 'look') {
    Add-Type -AssemblyName System.Security
    $bytes = [IO.File]::ReadAllBytes("$($app.InstallLocation)\AppxSignature.p7x")
    $cms = New-Object Security.Cryptography.Pkcs.SignedCms
    $cms.Decode($bytes[4..($bytes.Length - 1)])
    $c = $cms.SignerInfos[0].Certificate
    "STORE package signed for $($c.Subject), issued by $($c.Issuer)"
    "STORE certificate uses: " + (($c.Extensions | Where-Object { $_.Oid.Value -eq '2.5.29.37' }).EnhancedKeyUsages.Value -join ', ')
    $all = $cms.Certificates | ForEach-Object { "$($_.Subject) <- $($_.Issuer)" }
    "STORE chain: " + ($all -join ' ; ')
    $m = [xml](Get-Content "$($app.InstallLocation)\AppxManifest.xml" -Raw)
    foreach ($a in @($m.Package.Applications.Application)) {
        $s = Get-AuthenticodeSignature "$($app.InstallLocation)\$($a.Executable)"
        "STORE program $($a.Executable), entry $($a.EntryPoint), own signature: $($s.Status)"
        if ($a -eq @($m.Package.Applications.Application)[0]) { "$($app.PackageFamilyName)!$($a.Id)" | Out-File store-app.txt -Encoding ascii; [IO.Path]::GetFileNameWithoutExtension($a.Executable) | Out-File store-exe.txt -Encoding ascii }
    }
    exit 0
}
powershell -NonInteractive -ExecutionPolicy Bypass -File package\try.ps1 'app from the Store, rules on' "shell:AppsFolder\$(Get-Content store-app.txt)" (Get-Content store-exe.txt)
