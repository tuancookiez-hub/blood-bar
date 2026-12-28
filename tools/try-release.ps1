# Tries bloodbar.exe on a computer that never had it: installing, running, taking the taskbar's place, ending, removing. For throwaway computers only.
param([string]$Exe, [string]$Out)
if (-not $env:GITHUB_ACTIONS) { Write-Output 'Only for throwaway computers: it renames files of Windows and changes settings.'; exit 1 }
Add-Type -AssemblyName System.Windows.Forms, System.Drawing
Add-Type @'
using System; using System.Runtime.InteropServices;
public static class W {
  [DllImport("user32.dll", CharSet = CharSet.Unicode)] public static extern IntPtr FindWindowW(string c, string t);
  [DllImport("user32.dll", CharSet = CharSet.Unicode)] public static extern IntPtr FindWindowExW(IntPtr p, IntPtr a, string c, string t);
  [DllImport("user32.dll")] public static extern bool IsWindowVisible(IntPtr h);
  [DllImport("user32.dll")] public static extern uint GetWindowThreadProcessId(IntPtr h, out uint p);
}
'@
$script:bad = 0
$version = [regex]::Match((Get-Content -Raw "$PSScriptRoot\..\package.blood"), 'version: "([^"]+)"').Groups[1].Value
function Say($what, $good) { if (-not $good) { $script:bad++ }; Write-Output ("{0}  {1}" -f $(if ($good) { 'ok ' } else { 'BAD' }), $what) }
function Picture($name) {
  $b = [Windows.Forms.SystemInformation]::VirtualScreen; $p = New-Object Drawing.Bitmap $b.Width, $b.Height
  try { [Drawing.Graphics]::FromImage($p).CopyFromScreen($b.Location, [Drawing.Point]::Empty, $b.Size); $p.Save("$Out\$name.png") } catch { Write-Output "no picture: $_" }
}
# The taskbar of Explorer itself: the bar has a window of the same kind for the tray.
function Taskbar { $h = [IntPtr]::Zero
  while (($h = [W]::FindWindowExW([IntPtr]::Zero, $h, 'Shell_TrayWnd', [NullString]::Value)) -ne [IntPtr]::Zero) { $p = 0; [void][W]::GetWindowThreadProcessId($h, [ref]$p); if ((Get-Process -Id $p).Name -eq 'explorer') { return $h } }
  [IntPtr]::Zero }
function Runs { [W]::FindWindowW('BloodBarInput', [NullString]::Value) -ne [IntPtr]::Zero }
$dir = "$env:LOCALAPPDATA\Programs\BloodBar"; $own = "$dir\bloodbar.exe"
$listed = 'HKCU:\Software\Microsoft\Windows\CurrentVersion\Uninstall\BloodBar'
$start = "$env:APPDATA\Microsoft\Windows\Start Menu\Programs\Blood Bar.lnk"
Write-Output "$((Get-CimInstance Win32_OperatingSystem).Caption) $([Environment]::OSVersion.Version) $env:PROCESSOR_ARCHITECTURE; explorer: $(@(Get-Process explorer -ErrorAction Ignore).Count); graphics: $((Get-CimInstance Win32_VideoController).Name -join ', ')"
# Without Microsoft's shared runtime, as on a fresh Windows.
foreach ($f in 'System32', 'SysWOW64') { Get-ChildItem "$env:WINDIR\$f\vcruntime140*.dll" -ErrorAction Ignore | ForEach-Object { takeown /f $_.FullName *> $null; icacls $_.FullName /grant "${env:USERNAME}:F" *> $null; Rename-Item $_.FullName "$($_.Name).away" -ErrorAction Ignore } }
Say 'the shared runtime is away' (-not (Test-Path "$env:WINDIR\System32\vcruntime140.dll"))
if (-not (Get-Process explorer -ErrorAction Ignore)) { Start-Process explorer; Start-Sleep 12 }
# Windows' own first questions cover the whole screen on a new account.
Get-Process WWAHost, UserOOBEBroker, WebExperienceHostApp, SystemSettingsAdminFlows -ErrorAction Ignore | Stop-Process -Force -ErrorAction Ignore; Start-Sleep 3
$there = (Taskbar) -ne [IntPtr]::Zero
Write-Output "Windows' own taskbar is there: $there"
Picture '0-before'
$p = Start-Process $Exe '--install' -PassThru; if (-not $p.WaitForExit(60000)) { Say 'install ends' $false }
Say "install answers $($p.ExitCode)" ($p.ExitCode -eq 0)
Start-Sleep 12
Say 'the program was copied' (Test-Path $own); Say 'it is in Start' (Test-Path $start)
Say "Installed apps knows version $((Get-ItemProperty $listed -ErrorAction Ignore).DisplayVersion)" ((Get-ItemProperty $listed -ErrorAction Ignore).DisplayVersion -eq $version)
Say 'the bar runs' (Runs)
Picture '1-first-start'
Start-Sleep 20; Say 'it still runs 20 seconds later' (Runs)
Write-Output "memory $([math]::Round((Get-Process bloodbar -ErrorAction Ignore | Measure-Object PrivateMemorySize64 -Sum).Sum / 1MB)) MB in $(@(Get-Process bloodbar -ErrorAction Ignore).Count) processes; connections: $(@(Get-NetTCPConnection -ErrorAction Ignore | Where-Object { $_.OwningProcess -in (Get-Process bloodbar -ErrorAction Ignore).Id }).Count)"
Start-Process $own '--quit' -Wait; Start-Sleep 6; Say 'it ends when told' (-not (Runs))
if ($there) {
  # Trying it: the taskbar stays, and no keys are taken although they are switched on.
  $set = "$env:LOCALAPPDATA\BloodBar\settings.txt"; $was = if (Test-Path $set) { Get-Content $set -Raw } else { '' }
  New-Item -ItemType Directory -Force (Split-Path $set) | Out-Null; Set-Content $set (($was -replace '(?m)^windows key = \w+', 'windows key = on') + $(if ($was -notmatch 'windows key') { "`nwindows key = on`n" }))
  Start-Process $own '--try'; Start-Sleep 14; Say 'it runs beside the taskbar' (Runs); Say "tried: Windows' taskbar stays" ([W]::IsWindowVisible((Taskbar)))
  Say 'tried: no keys taken' ([W]::FindWindowW('BloodBarKeys', [NullString]::Value) -eq [IntPtr]::Zero); Picture '1b-tried'
  Start-Process $own '--quit' -Wait; Start-Sleep 6
  Start-Process $own; Start-Sleep 14; Say 'started for real it does take them' ([W]::FindWindowW('BloodBarKeys', [NullString]::Value) -ne [IntPtr]::Zero); Start-Process $own '--quit' -Wait; Start-Sleep 6
  Start-Process $own '--replace'; Start-Sleep 14; Say 'it runs in place of the taskbar' (Runs)
  Say "Windows' taskbar is hidden" (-not [W]::IsWindowVisible((Taskbar))); Picture '2-in-place'
  # The worst case: the bar is killed, and its helper brings the taskbar back.
  $h = [W]::FindWindowW('BloodBarInput', [NullString]::Value); $id = 0; [void][W]::GetWindowThreadProcessId($h, [ref]$id); Stop-Process -Id $id -Force
  Start-Sleep 8; Say "killed: Windows' taskbar came back" ([W]::IsWindowVisible((Taskbar))); Picture '3-back'
}
Start-Process $own '--uninstall --quiet' -Wait; Start-Sleep 10
Say 'removed: program' (-not (Test-Path $dir)); Say 'removed: entry in Start' (-not (Test-Path $start)); Say 'removed: Installed apps' (-not (Test-Path $listed)); Say 'nothing runs any more' (-not (Get-Process bloodbar -ErrorAction Ignore))
Get-WinEvent -FilterHashtable @{ LogName = 'Application'; ProviderName = 'Application Error' } -MaxEvents 3 -ErrorAction Ignore | ForEach-Object { Write-Output ($_.Message -split "`n" | Select-Object -First 4) }
Write-Output "$($script:bad) bad"; exit $script:bad
