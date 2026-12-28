# Tries starting at sign-in: the task, a slow Explorer, both starts at once, and switching it off. For throwaway computers only.
param([string]$Exe, [string]$Out)
if (-not $env:GITHUB_ACTIONS) { Write-Output 'Only for throwaway computers.'; exit 1 }
Add-Type @'
using System; using System.Runtime.InteropServices;
public static class S {
  [DllImport("user32.dll", CharSet = CharSet.Unicode)] public static extern IntPtr FindWindowW(string c, string t);
  [DllImport("user32.dll", CharSet = CharSet.Unicode)] public static extern IntPtr FindWindowExW(IntPtr p, IntPtr a, string c, string t);
  [DllImport("user32.dll")] public static extern bool IsWindowVisible(IntPtr h);
  [DllImport("user32.dll")] public static extern uint GetWindowThreadProcessId(IntPtr h, out uint p);
}
'@
$script:bad = 0
function Say($what, $good) { if (-not $good) { $script:bad++ }; Write-Output ("{0}  {1}" -f $(if ($good) { 'ok ' } else { 'BAD' }), $what) }
function Taskbar { $h = [IntPtr]::Zero
  while (($h = [S]::FindWindowExW([IntPtr]::Zero, $h, 'Shell_TrayWnd', [NullString]::Value)) -ne [IntPtr]::Zero) { $p = 0; [void][S]::GetWindowThreadProcessId($h, [ref]$p); if ((Get-Process -Id $p).Name -eq 'explorer') { return $h } }
  [IntPtr]::Zero }
function Runs { [S]::FindWindowW('BloodBarInput', [NullString]::Value) -ne [IntPtr]::Zero }
function Until($most, $what) { $t = [Diagnostics.Stopwatch]::StartNew(); while ($t.Elapsed.TotalSeconds -lt $most) { if (& $what) { return [math]::Round($t.Elapsed.TotalSeconds, 1) }; Start-Sleep -Milliseconds 100 }; -1 }
# `Start-Process -Wait` would also wait for the bar that an order starts.
function Order($file, $what) { $p = Start-Process $file $what -PassThru; if (-not $p.WaitForExit(60000)) { Say "$what ends" $false } }
function Bars { @(Get-CimInstance Win32_Process -Filter "Name='bloodbar.exe'" | Where-Object { $_.CommandLine -notmatch '--(watch|keys|badges|screen|guard)' }).Count }
$own = "$env:LOCALAPPDATA\Programs\BloodBar\bloodbar.exe"; $name = "Blood Bar ($env:USERNAME)"
$run = 'HKCU:\Software\Microsoft\Windows\CurrentVersion\Run'; $approved = 'HKCU:\Software\Microsoft\Windows\CurrentVersion\Explorer\StartupApproved\Run'
if (-not (Get-Process explorer -ErrorAction Ignore)) { Start-Process explorer; Start-Sleep 12 }
Get-Process WWAHost, UserOOBEBroker, WebExperienceHostApp -ErrorAction Ignore | Stop-Process -Force -ErrorAction Ignore

# As somebody who had it switched on in an older version.
if (-not (Test-Path $run)) { New-Item $run -Force | Out-Null }
New-ItemProperty $run -Name BloodBar -Value '"C:\old\bloodbar.exe"' -Force | Out-Null
Order $Exe '--install'; Start-Sleep 12
$task = Get-ScheduledTask -TaskName $name -ErrorAction Ignore
Say 'installing makes the task' ($null -ne $task)
Say "it starts the installed copy: $($task.Actions[0].Execute) $($task.Actions[0].Arguments)" ($task.Actions[0].Execute -eq $own -and $task.Actions[0].Arguments -eq '--sign-in')
Say "at this person's sign-in, with ordinary priority $($task.Settings.Priority), without a time limit $($task.Settings.ExecutionTimeLimit), without raised rights" ($task.Triggers[0].UserId -match [regex]::Escape($env:USERNAME) -and $task.Settings.Priority -eq 4 -and $task.Settings.ExecutionTimeLimit -eq 'PT0S' -and $task.Principal.RunLevel -eq 'Limited')
Say 'the Run list has the installed copy' ((Get-ItemProperty $run).BloodBar -eq "`"$own`"")
Say 'the file for it is gone again' (-not (Test-Path "$env:LOCALAPPDATA\BloodBar\task.xml"))
$set = "$env:LOCALAPPDATA\BloodBar\settings.txt"
Order $own '--quit'; [void](Until 15 { -not (Runs) }); Start-Sleep 3
$was = if (Test-Path $set) { Get-Content $set } else { @() }
Write-Output "settings about the taskbar: $($was -match 'replace')"

if ((Taskbar) -ne [IntPtr]::Zero) {
  # The bar takes the taskbar's place, and Explorer comes ten seconds after the task.
  $replace = 'replace taskbar = on'; $line = $was | Where-Object { $_ -match 'replace' } | Select-Object -First 1
  if ($line) { $replace = $line -replace '= *\S+', '= on'; $was = $was | Where-Object { $_ -ne $line } }
  Set-Content $set (@($was) + $replace)
  taskkill /F /IM explorer.exe | Out-Null; [void](Until 5 { (Taskbar) -eq [IntPtr]::Zero })
  if ((Taskbar) -ne [IntPtr]::Zero) { Set-ItemProperty 'HKLM:\SOFTWARE\Microsoft\Windows NT\CurrentVersion\Winlogon' AutoRestartShell 0 -ErrorAction Ignore; taskkill /F /IM explorer.exe | Out-Null; Start-Sleep 2 }
  Say 'Explorer is away' ((Taskbar) -eq [IntPtr]::Zero)
  Start-ScheduledTask -TaskName $name; Start-Sleep 8
  Say 'without Explorer the bar waits' (-not (Runs)); Say 'and has not ended' ((Bars) -eq 1)
  Start-Process explorer; $a = Until 40 { (Taskbar) -ne [IntPtr]::Zero }; $b = Until 40 { Runs }
  Say "Explorer's taskbar after $a s, the bar $b s later" ($b -ge 0 -and $b -lt 5)
  # The Run list comes late and starts it again.
  Start-Process $own; Start-Sleep 12
  Say "a second start changes nothing: $(Bars) bar" ((Bars) -eq 1 -and (Runs))
  Say "Windows' taskbar is hidden" (-not [S]::IsWindowVisible((Taskbar)))
  Order $own '--quit'; [void](Until 15 { -not (Runs) }); Start-Sleep 4
  Say 'ended: the taskbar is back' ([S]::IsWindowVisible((Taskbar)))
}
$t = Start-ScheduledTask -TaskName $name; Say "the task starts the bar in $(Until 30 { Runs }) s" (Runs)
Order $own '--quit'; [void](Until 15 { -not (Runs) }); Start-Sleep 3

# Switched off among Windows' startup apps.
if (-not (Test-Path $approved)) { New-Item $approved -Force | Out-Null }
New-ItemProperty $approved -Name BloodBar -PropertyType Binary -Value ([byte[]](3, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0)) -Force | Out-Null
Start-ScheduledTask -TaskName $name; Start-Sleep 8; Say "switched off in Windows' settings: it stays away" (-not (Runs) -and (Bars) -eq 0)
New-ItemProperty $approved -Name BloodBar -PropertyType Binary -Value ([byte[]](2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0)) -Force | Out-Null
Start-ScheduledTask -TaskName $name; Say 'switched on again: it comes' ((Until 20 { Runs }) -ge 0)
Order $own '--quit'; [void](Until 15 { -not (Runs) }); Start-Sleep 3
Order $own '--task off'; Say 'the task can be taken away' ($null -eq (Get-ScheduledTask -TaskName $name -ErrorAction Ignore))
Order $own '--task on'; Say 'and made again' ($null -ne (Get-ScheduledTask -TaskName $name -ErrorAction Ignore))
Order $own '--uninstall --quiet'; Start-Sleep 10
Say 'removing it removes the task' ($null -eq (Get-ScheduledTask -TaskName $name -ErrorAction Ignore)); Say 'and the entry in the Run list' ($null -eq (Get-ItemProperty $run -ErrorAction Ignore).BloodBar)
Write-Output "$($script:bad) bad"; exit $script:bad
