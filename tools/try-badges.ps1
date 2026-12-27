# A window that flashes and has a count, tried with the bar beside the taskbar and in its place. For throwaway computers only.
param([string]$Exe, [string]$Out, [switch]$Window)
if (-not $env:GITHUB_ACTIONS) { Write-Output 'Only for throwaway computers.'; exit 1 }
Add-Type -AssemblyName System.Windows.Forms, System.Drawing
Add-Type -ReferencedAssemblies System.Windows.Forms, System.Drawing, System.ComponentModel.Primitives, System.Windows.Forms.Primitives, System.Drawing.Common, System.Drawing.Primitives -IgnoreWarnings -WarningAction Ignore @'
using System; using System.Runtime.InteropServices; using System.Text;
[ComImport, Guid("ea1afb91-9e28-4b86-90e9-9e9f8a5eefaf"), InterfaceType(ComInterfaceType.InterfaceIsIUnknown)]
public interface ITask { void HrInit(); void a(); void b(); void c(); void d(); void e(); void Value(IntPtr h, ulong v, ulong all); void State(IntPtr h, int s); void f(); void g(); void i(); void j(); void k(); void l(); void m();
  void Overlay(IntPtr h, IntPtr icon, [MarshalAs(UnmanagedType.LPWStr)] string said); }
[ComImport, Guid("56FDF344-FD6D-11d0-958A-006097C9A090")] public class TaskMaker { }
[StructLayout(LayoutKind.Sequential)] public struct FI { public uint n; public IntPtr h; public uint f; public uint c; public uint t; }
public static class T {
  [DllImport("user32.dll")] public static extern bool FlashWindowEx(ref FI f);
  [DllImport("user32.dll", CharSet = CharSet.Unicode)] public static extern IntPtr FindWindowW(string c, string t);
  [DllImport("user32.dll", CharSet = CharSet.Unicode)] public static extern int InternalGetWindowText(IntPtr h, StringBuilder s, int n);
  public static void Flash(IntPtr h, uint how, uint n) { var f = new FI { h = h, f = how, c = n }; f.n = (uint)Marshal.SizeOf(f); FlashWindowEx(ref f); }
  public static void Sign(IntPtr h, IntPtr icon, string said) { var t = (ITask)new TaskMaker(); t.HrInit(); t.Overlay(h, icon, said); }
  public static string Read() { var h = FindWindowW("BloodBarBadges", null); if (h == IntPtr.Zero) return "(no reader)"; var s = new StringBuilder(4000); InternalGetWindowText(h, s, 4000); return s.ToString().Replace("|", " | ").Replace("<", "; "); }
}
'@
if ($Window) {
  $f = New-Object Windows.Forms.Form; $f.Text = 'Calls'; $f.StartPosition = 'Manual'; $f.Left = 60; $f.Top = 60; $f.WindowState = 'Minimized'
  $t = New-Object Windows.Forms.Timer; $t.Interval = 500; $script:n = 0
  $t.add_Tick({ $script:n++
    if ($script:n -eq 6) { [T]::Sign($f.Handle, [Drawing.SystemIcons]::Error.Handle, '24 unread') }
    if ($script:n -eq 20) { [T]::Flash($f.Handle, 2, 3) }
    if ($script:n -eq 44) { [T]::Flash($f.Handle, 0, 0); [T]::Sign($f.Handle, [IntPtr]::Zero, '') }
    if ($script:n -eq 60) { $f.Close() } })
  $f.add_Shown({ $t.Start() }); [Windows.Forms.Application]::Run($f); exit 0
}
$script:bad = 0
function Say($what, $good) { if (-not $good) { $script:bad++ }; Write-Output ("{0}  {1}" -f $(if ($good) { 'ok ' } else { 'BAD' }), $what) }
function Picture($name) { $b = [Windows.Forms.SystemInformation]::VirtualScreen; $p = New-Object Drawing.Bitmap $b.Width, $b.Height; [Drawing.Graphics]::FromImage($p).CopyFromScreen($b.Location, [Drawing.Point]::Empty, $b.Size); $p.Save("$Out\$name.png") }
Get-Process WWAHost, UserOOBEBroker, WebExperienceHostApp -ErrorAction Ignore | Stop-Process -Force -ErrorAction Ignore
foreach ($way in '--try', '--replace') {
  Start-Process $Exe $way; Start-Sleep 16
  $w = Start-Process pwsh "-NoProfile -File `"$PSCommandPath`" -Exe x -Out x -Window" -PassThru -WindowStyle Hidden
  $limit = (Get-Date).AddSeconds(30); while ((Get-Date) -lt $limit -and [T]::Read() -notmatch '\| 24 \|') { Start-Sleep -Milliseconds 100 }
  Say "$way the count arrives: $([T]::Read())" ([T]::Read() -match '\| 24 \|'); Start-Sleep 1; Picture "count$way"
  $limit = (Get-Date).AddSeconds(15); while ((Get-Date) -lt $limit -and [T]::Read() -notmatch '\| 24 \| !') { Start-Sleep -Milliseconds 100 }
  Say "$way it calls: $([T]::Read())" ([T]::Read() -match '\| 24 \| !'); foreach ($k in 1..3) { Picture "flash$way-$k"; Start-Sleep -Milliseconds 300 }
  Start-Sleep 5; Picture "steady$way"
  $limit = (Get-Date).AddSeconds(15); while ((Get-Date) -lt $limit -and [T]::Read() -match '\| 24 \|') { Start-Sleep -Milliseconds 100 }
  Say "$way it goes: $([T]::Read())" ([T]::Read() -notmatch '\| 24 \|'); Start-Sleep 1; Picture "gone$way"
  Start-Process $Exe '--quit' -Wait; Start-Sleep 8; Say "$way the reader ends too" ([T]::Read() -eq '(no reader)')
}
Write-Output "$($script:bad) bad"; exit $script:bad
