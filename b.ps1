# Runs Blood 0.0.22 with this PC's compiler tools: powershell -File b.ps1 check | test | dist
$Words = $args
$vs = 'C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools'
cmd /c "`"$vs\VC\Auxiliary\Build\vcvars64.bat`" >nul 2>&1 && set" | ForEach-Object {
  if ($_ -match '^(PATH|INCLUDE|LIB|LIBPATH|WindowsSdkDir|WindowsSDKVersion|VCToolsInstallDir)=(.*)$') { Set-Item "env:$($matches[1])" $matches[2] }
}
$L = (Get-ChildItem 'E:\blood-tools\llvm' -Directory | Select-Object -First 1).FullName
$env:PATH = "E:\blood-tools\blood-0.0.22\x\bin;$L\bin;$env:PATH"
$env:BLOOD_CC = "$L\bin\clang.exe"
Remove-Item env:BLOOD_STD_STORE -ErrorAction SilentlyContinue
Set-Location $PSScriptRoot
# The program that runs on the graphics card is compiled ahead and kept in shaders.blood.
if (-not (Test-Path shaders.blood) -or (Get-Item shaders.blood).LastWriteTime -lt (Get-Item win\blood.hlsl).LastWriteTime) {
  $fxc = (Get-ChildItem 'C:\Program Files (x86)\Windows Kits\10\bin\*\x64\fxc.exe' | Select-Object -Last 1).FullName
  $text = "// Made by b.ps1 from win/blood.hlsl.`nnamespace bloodbar`n"
  foreach ($s in 'vs', 'ps') {
    $out = "$env:TEMP\bb_${PID}_$s.cso"
    & $fxc /nologo /O3 /Qstrip_debug /Qstrip_reflect /T "${s}_5_0" /E $s /Fo $out win\blood.hlsl | Out-Null
    if ($LASTEXITCODE -ne 0) { exit 1 }
    $hex = [BitConverter]::ToString([IO.File]::ReadAllBytes($out)).Replace('-', '').ToLower()
    $text += "priv const SHADER_$($s.ToUpper()): str = `"$hex`"`n"
  }
  [IO.File]::WriteAllText("$PWD\shaders.blood", $text)
}
# The compiler's own runtime goes into the program: VCRUNTIME140.dll is not on every PC. The rest of it is part of Windows.
$env:CCC_OVERRIDE_OPTIONS = '# x-lvcruntime x-lmsvcrt +-Wl,/NODEFAULTLIB:msvcrt.lib +-Wl,/NODEFAULTLIB:vcruntime.lib +-Wl,/NODEFAULTLIB:libucrt.lib +-llibcmt +-llibvcruntime +-lucrt'
# `b.ps1 dist`: the finished program, with its icon and without a console window, as dist\bloodbar.exe
if ($Words[0] -eq 'dist') {
  New-Item -ItemType Directory -Force dist | Out-Null
  & blood build --release -o raw.exe
  if ($LASTEXITCODE -ne 0) { exit 1 }
  & .\raw.exe --finish assets\bar.ico dist\bloodbar.exe
  $code = $LASTEXITCODE
  Remove-Item raw.exe
  exit $code
}
& blood @Words
exit $LASTEXITCODE
