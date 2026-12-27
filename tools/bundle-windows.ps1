# Builds dist/Browserood-Windows.zip: the program with its icon, and the licences beside it.
$ErrorActionPreference = 'Stop'
Set-Location (Join-Path $PSScriptRoot '..')
$out = 'dist/Browserood'
if (Test-Path $out) { Remove-Item -Recurse $out }
New-Item -ItemType Directory -Force $out | Out-Null
$blood = if ($env:BLOOD) { $env:BLOOD } else { 'blood' }
& $blood build browserood.main -o "$out/Browserood.exe"
if ($LASTEXITCODE) { exit $LASTEXITCODE }
& tools/icon-windows.ps1 "$out/Browserood.exe"
Copy-Item LICENSE "$out/LICENSE.txt"
Copy-Item tools/blood-NOTICES.txt $out
Compress-Archive -Force -Path $out -DestinationPath dist/Browserood-Windows.zip
'dist/Browserood-Windows.zip'
