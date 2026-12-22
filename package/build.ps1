# Packs teleprompter-<arch>.exe files into one unsigned bundle for the Microsoft Store, which signs it after certification.
#   package\build.ps1 -Exe @{ x64 = 'x64\teleprompter.exe'; arm64 = 'arm64\teleprompter.exe' } -Out out
param([Parameter(Mandatory)][hashtable]$Exe, [string]$Out = 'out')
$ErrorActionPreference = 'Stop'
$here = $PSScriptRoot
$id = Get-Content "$here\identity.json" -Raw | ConvertFrom-Json
$host64 = if ($env:PROCESSOR_ARCHITECTURE -eq 'ARM64') { 'arm64' } else { 'x64' }
$sdk = Get-ChildItem "${env:ProgramFiles(x86)}\Windows Kits\10\bin\10.*\$host64\makeappx.exe" | Sort-Object { [version]$_.Directory.Parent.Name } | Select-Object -Last 1
if (!$sdk) { throw 'The Windows SDK is not installed' }
$sdk = $sdk.DirectoryName
function Tool($name) { & "$sdk\$name.exe" @args | Out-Host; if ($LASTEXITCODE) { throw "$name failed with $LASTEXITCODE" } }

$work = Join-Path ([IO.Path]::GetTempPath()) "teleprompter-package"
Remove-Item $work -Recurse -Force -ErrorAction SilentlyContinue
New-Item $Out, "$work\packages" -ItemType Directory -Force | Out-Null
foreach ($arch in $Exe.Keys) {
    $dir = "$work\$arch"
    New-Item $dir -ItemType Directory | Out-Null
    Copy-Item $Exe[$arch] "$dir\teleprompter.exe"
    Copy-Item "$here\assets" "$dir\assets" -Recurse
    $xml = Get-Content "$here\AppxManifest.xml" -Raw
    foreach ($p in $id.PSObject.Properties) { $xml = $xml.Replace("@$($p.Name)@", [Security.SecurityElement]::Escape($p.Value)) }
    [IO.File]::WriteAllText("$dir\AppxManifest.xml", $xml.Replace('@arch@', $arch))
    Tool makepri createconfig /cf "$work\$arch.xml" /dq en-US /pv 10.0.0 /o
    # One resource file in each package: without this, makepri splits the picture sizes into files that only resource packages read.
    $config = [xml](Get-Content "$work\$arch.xml" -Raw)
    $split = $config.SelectSingleNode('//packaging')
    if ($split) { [void]$split.ParentNode.RemoveChild($split) }
    $config.Save("$work\$arch.xml")
    Tool makepri new /pr $dir /cf "$work\$arch.xml" /mn "$dir\AppxManifest.xml" /of "$dir\resources.pri" /o
    Tool makeappx pack /d $dir /p "$work\packages\teleprompter-$arch.msix" /o
}
Copy-Item "$work\packages\*.msix" $Out -Force
Tool makeappx bundle /d "$work\packages" /p "$Out\teleprompter.msixbundle" /bv $id.version /o
Get-ChildItem $Out | Get-FileHash | Format-Table Hash, Path -AutoSize | Out-String -Width 200 | Write-Host
