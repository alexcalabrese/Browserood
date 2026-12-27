# Builds dist/Browserood-Windows.zip: the program with its icon, the licences beside it, and
# WinSparkle to update it once native/update_key.h has a key.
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
# An update is refused unless the version in here is a later one.
[regex]::Match((Get-Content -Raw package.blood), '(?m)^ *version: "(.*)"').Groups[1].Value | Set-Content -NoNewline "$out/version.txt"
if ((Get-Content -Raw native/update_key.h) -notmatch '(?m)^#define UPDATE_KEY ""') {
    # To move to a newer one, change the version and the checksum together.
    $version = '0.9.4'
    $sum = '6037df37fc263bd1650a1c4949681a9d40ffe991d01f35892a406cb5d103c976'
    $part = Join-Path ([IO.Path]::GetTempPath()) "WinSparkle-$([guid]::NewGuid())"
    New-Item -ItemType Directory $part | Out-Null
    Invoke-WebRequest "https://github.com/vslavik/winsparkle/releases/download/v$version/WinSparkle-$version.zip" -OutFile "$part/WinSparkle.zip" -MaximumRetryCount 5 -RetryIntervalSec 3
    if ((Get-FileHash -Algorithm SHA256 "$part/WinSparkle.zip").Hash -ne $sum) { throw 'WinSparkle is not the file it should be' }
    Expand-Archive "$part/WinSparkle.zip" "$part/out"
    Copy-Item "$part/out/WinSparkle-$version/x64/Release/WinSparkle.dll" $out
    Copy-Item "$part/out/WinSparkle-$version/COPYING" "$out/WinSparkle-LICENSE.txt"
    Remove-Item -Recurse $part
}
Compress-Archive -Force -Path $out -DestinationPath dist/Browserood-Windows.zip
'dist/Browserood-Windows.zip'
