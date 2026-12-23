# Fetches the speech recognizer that is built into the program: the sherpa-onnx library (Apache 2.0) and the Kroko English model
# (CC BY-SA 4.0, Banafo). Both are checked against the hashes below before they are used. Usage: package\ear.ps1 x64|arm64
param([string]$arch = 'x64')
$ErrorActionPreference = 'Stop'; $ProgressPreference = 'SilentlyContinue'
$from = 'https://github.com/k2-fsa/sherpa-onnx/releases/download'
$library = "sherpa-onnx-v2.0.4-win-$arch-static-MT-Release-no-tts-lib"; $model = 'sherpa-onnx-streaming-zipformer-en-kroko-2025-08-06'
$libraryHash = @{ x64 = '3cc576a557948d327cbc5fac0892917a5923fb59c9d1ed6b075398a092bbfaf1'; arm64 = '9ce0355e37e3ea7082cf22a34e46435ca3e82c030c0af24ae4e767791e11248c' }[$arch]
$modelHashes = @{ 'encoder.onnx' = 'd4881c57449d581e0770fd53fa66c2fdc6cd167d92ece7c715e603defc96d9d4'; 'decoder.onnx' = '455ba38466fce8d5a57e7db68a323b684079ca4d9e1dd93a740d9b2429aae3b1'; 'joiner.onnx' = 'd406f616736350e2a7df3e39398b78eb2fc1a2ca6973a19d3853fa3227e25b52'; 'tokens.txt' = '396dbeb5f4858875690716084f54e90d339679d0ba3e6b5b584f3d7589254d2d' }
New-Item ear\model -ItemType Directory -Force | Out-Null
function Get-Sum($file) {      # Get-FileHash is missing when Windows PowerShell is started from PowerShell 7
    $in = [IO.File]::OpenRead((Resolve-Path $file).Path); try { -join ([Security.Cryptography.SHA256]::Create().ComputeHash($in) | ForEach-Object { $_.ToString('x2') }) } finally { $in.Close() }
}
function Get-Checked($url, $file, $hash) {
    foreach ($try in 1..3) { try { Invoke-WebRequest $url -OutFile $file -UseBasicParsing; break } catch { if ($try -eq 3) { throw }; Start-Sleep (5 * $try) } }
    if ($hash -and (Get-Sum $file) -ne $hash) { Remove-Item $file; throw "$url is not the file that was tested" }
}
if (-not (Test-Path "ear\$arch\onnxruntime.lib")) {
    Get-Checked "$from/v2.0.4/$library.tar.bz2" ear\library.tar.bz2 $libraryHash
    & "$env:SystemRoot\System32\tar.exe" -xf ear\library.tar.bz2 -C ear; if ($LASTEXITCODE) { throw 'the library could not be unpacked' }
    New-Item "ear\$arch" -ItemType Directory -Force | Out-Null; Move-Item "ear\$library\lib\*.lib" "ear\$arch\" -Force; Remove-Item ear\library.tar.bz2, "ear\$library" -Recurse
}
if (@($modelHashes.Keys | Where-Object { -not (Test-Path "ear\model\$_") }).Count) {
    Get-Checked "$from/asr-models/$model.tar.bz2" ear\model.tar.bz2 $null
    & "$env:SystemRoot\System32\tar.exe" -xf ear\model.tar.bz2 -C ear; if ($LASTEXITCODE) { throw 'the model could not be unpacked' }
    foreach ($f in $modelHashes.Keys) { Move-Item "ear\$model\$f" ear\model\ -Force }; Remove-Item ear\model.tar.bz2, "ear\$model" -Recurse
}
foreach ($f in $modelHashes.Keys) { if ((Get-Sum "ear\model\$f") -ne $modelHashes[$f]) { throw "$f is not the file that was tested" } }
"The recognizer for $arch is ready"
