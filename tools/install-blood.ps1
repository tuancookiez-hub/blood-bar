# Install the Blood toolchain this repo pins. README asks for Blood 0.0.28.
$ErrorActionPreference = 'Stop'
$ver = if ($env:BLOOD_VERSION) { $env:BLOOD_VERSION } else { '0.0.28' }
$sha = '096ab95093b94792736121437f43f5eed7a240d14030196c126db79dd1f6aa0b'
$url = "https://github.com/anomalyco/blood/releases/download/v$ver/blood-$ver-windows-x86_64.zip"
$zip = Join-Path $env:TEMP "blood-$ver-windows-x86_64.zip"
$dest = Join-Path $env:USERPROFILE ".blood\toolchains\v$ver"
Invoke-WebRequest -Uri $url -OutFile $zip
$hash = (Get-FileHash -Algorithm SHA256 $zip).Hash.ToLower()
if ($hash -ne $sha) { throw "Blood $ver checksum mismatch: $hash" }
if (Test-Path $dest) { Remove-Item -Recurse -Force $dest }
New-Item -ItemType Directory -Force $dest | Out-Null
Expand-Archive -Path $zip -DestinationPath $dest -Force
$blood = Get-ChildItem -Path $dest -Recurse -Filter blood.exe | Select-Object -First 1
if (-not $blood) { throw "blood.exe was not in the Blood $ver archive" }
$bin = Join-Path $env:USERPROFILE '.blood\bin'
New-Item -ItemType Directory -Force $bin | Out-Null
Copy-Item $blood.FullName (Join-Path $bin 'blood.exe') -Force
$env:PATH = "$bin;$($blood.DirectoryName);$env:PATH"
& (Join-Path $bin 'blood.exe') --version
if ($env:GITHUB_PATH) { Add-Content -Path $env:GITHUB_PATH -Value $bin }
