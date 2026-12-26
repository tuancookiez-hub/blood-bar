# Runs Blood 0.0.22 with this PC's compiler tools: powershell -File b.ps1 check | test | build -o bloodbar.exe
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
& blood @Words
exit $LASTEXITCODE
