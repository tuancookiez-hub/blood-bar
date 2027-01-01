# Runs Blood 0.0.28 with this PC's compiler tools: powershell -File b.ps1 check | test | dist
$Words = $args
$vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
$vs = $null
if (Test-Path $vswhere) {
  $vs = & $vswhere -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
}
if (-not $vs) { $vs = 'C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools' }
if (-not $vs) { $vs = 'C:\Program Files\Microsoft Visual Studio\2022\Enterprise' }
cmd /c "`"$vs\VC\Auxiliary\Build\vcvars64.bat`" >nul 2>&1 && set" | ForEach-Object {
  if ($_ -match '^(PATH|INCLUDE|LIB|LIBPATH|WindowsSdkDir|WindowsSDKVersion|VCToolsInstallDir)=(.*)$') { Set-Item "env:$($matches[1])" $matches[2] }
}
$llvmBin = $null
if (Test-Path 'E:\blood-tools\llvm') {
  $L = (Get-ChildItem 'E:\blood-tools\llvm' -Directory | Select-Object -First 1).FullName
  if ($L) { $llvmBin = Join-Path $L 'bin' }
}
if (-not $llvmBin -and (Test-Path 'C:\Program Files\LLVM\bin\clang.exe')) { $llvmBin = 'C:\Program Files\LLVM\bin' }
if (-not $llvmBin) {
  $clang = Get-Command clang -ErrorAction SilentlyContinue
  if ($clang) { $llvmBin = Split-Path $clang.Source }
}
if (-not $llvmBin) { Write-Output 'clang was not found'; exit 1 }
$bloodRoot = $null
$pinned = Join-Path $env:USERPROFILE '.blood\toolchains\v0.0.28'
if (Test-Path (Join-Path $pinned 'bin\blood.exe')) { $bloodRoot = Join-Path $pinned 'bin' }
elseif (Test-Path (Join-Path $pinned 'blood.exe')) { $bloodRoot = $pinned }
elseif (Test-Path 'E:\blood-tools\blood-0.0.28\x\bin\blood.exe') { $bloodRoot = 'E:\blood-tools\blood-0.0.28\x\bin' }
if ($bloodRoot) { $env:PATH = "$bloodRoot;$env:PATH" }
$env:PATH = "$llvmBin;$env:PATH"
$env:BLOOD_CC = Join-Path $llvmBin 'clang.exe'
if (-not $env:BLOOD_STD_STORE) {
  $store = Join-Path $pinned 'share\blood\std-store'
  if (Test-Path $store) { $env:BLOOD_STD_STORE = $store }
  elseif ($bloodRoot -and (Test-Path (Join-Path $bloodRoot 'std-store'))) { $env:BLOOD_STD_STORE = Join-Path $bloodRoot 'std-store' }
}
Set-Location $PSScriptRoot
# The program that runs on the graphics card is compiled ahead and kept in src\liquid\shaders.blood.
if (-not (Test-Path src\liquid\shaders.blood) -or (Get-Item src\liquid\shaders.blood).LastWriteTime -lt (Get-Item src\liquid\blood.hlsl).LastWriteTime) {
  $fxc = (Get-ChildItem 'C:\Program Files (x86)\Windows Kits\10\bin\*\x64\fxc.exe' | Select-Object -Last 1).FullName
  $text = "// Made by b.ps1 from src/liquid/blood.hlsl.`nnamespace bloodbar`n"
  foreach ($s in 'vs', 'ps') {
    $out = "$env:TEMP\bb_${PID}_$s.cso"
    & $fxc /nologo /O3 /Qstrip_debug /Qstrip_reflect /T "${s}_5_0" /E $s /Fo $out src\liquid\blood.hlsl | Out-Null
    if ($LASTEXITCODE -ne 0) { exit 1 }
    $hex = [BitConverter]::ToString([IO.File]::ReadAllBytes($out)).Replace('-', '').ToLower()
    $text += "priv const SHADER_$($s.ToUpper()): str = `"$hex`"`n"
  }
  [IO.File]::WriteAllText("$PWD\src\liquid\shaders.blood", $text)
}
# The compiler's own runtime goes into the program: VCRUNTIME140.dll is not on every PC. Blood asks for the shared one by name, so a folder that is
# looked at first has the one to build in under those names.
$own = Join-Path ([IO.Path]::GetTempPath()) 'bb_runtime'
New-Item -ItemType Directory -Force $own | Out-Null
foreach ($pair in 'msvcrt=libcmt', 'vcruntime=libvcruntime', 'ucrt=libucrt') {
  $asked, $built = $pair.Split('=')
  $lib = $env:LIB.Split(';') | Where-Object { $_ } | ForEach-Object { [IO.Path]::Combine($_.Trim(), "$built.lib") } | Where-Object { [IO.File]::Exists($_) } | Select-Object -First 1
  if (-not $lib) { Write-Output "There is no $built.lib in the build tools"; exit 1 }
  [IO.File]::Copy($lib, [IO.Path]::Combine($own, "$asked.lib"), $true)
}
$env:LIB = "$own;$env:LIB"
# `b.ps1 dist`: the finished program, with its icon and without a console window, as dist\bloodbar.exe
if ($Words[0] -eq 'dist') {
  New-Item -ItemType Directory -Force dist | Out-Null
  & blood build --release -o raw.exe
  if ($LASTEXITCODE -ne 0) { exit 1 }
  & .\raw.exe --finish assets\bar.ico dist\bloodbar.exe
  $code = $LASTEXITCODE
  Remove-Item raw.exe
  if ($code -ne 0) { exit $code }
  # What is handed out must not need the shared runtime, nor any library that goes online.
  $needs = & (Join-Path $llvmBin 'llvm-readobj.exe') --coff-imports dist\bloodbar.exe | Select-String '^\s+Name: (\S+\.dll)' | ForEach-Object { $_.Matches[0].Groups[1].Value }
  if (-not $needs) { Write-Output 'Could not read which libraries it needs'; exit 1 }
  $bad = $needs | Where-Object { $_ -match '^(vcruntime|msvcp|ucrtbase|api-ms-win-crt|ws2_32|winhttp|wininet|urlmon)' }
  if ($bad) { Write-Output "Not fit to hand out, it needs: $($bad -join ', ')"; exit 1 }
  Write-Output "fit to hand out: $($needs.Count) libraries, all part of Windows"
  exit 0
}
& blood @Words
exit $LASTEXITCODE
