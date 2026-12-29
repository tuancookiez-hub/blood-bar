"""Opens programs on two screens and looks which bar shows them. For throwaway computers only: python tools/try-two-screens.py bloodbar.exe pictures
The second screen is a pretended one, from Amyuni's signed driver."""
import ctypes as C, os, subprocess, sys, time, urllib.request, zipfile
from ctypes import wintypes as W
if not os.environ.get("GITHUB_ACTIONS"): sys.exit("Only for throwaway computers: it installs a driver.")
exe, out = (os.path.abspath(a) for a in sys.argv[1:3])
u, g = C.WinDLL("user32"), C.WinDLL("gdi32"); P = C.c_void_p; C.WinDLL("shcore").SetProcessDpiAwareness(2)
u.FindWindowW.restype = P; u.GetWindowRgn.argtypes = [P, P]; g.CreateRectRgn.restype = P; g.GetRegionData.argtypes = [P, W.DWORD, P]; u.GetWindowRect.argtypes = [P, P]
u.SetWindowPos.argtypes = [P, P, C.c_int, C.c_int, C.c_int, C.c_int, C.c_uint]; u.ShowWindow.argtypes = [P, C.c_int]; bad = 0


def say(what, good):
    global bad; bad += not good; print("ok  " if good else "BAD ", what, flush=True)
def ps(c): return subprocess.run(["powershell", "-NoProfile", "-Command", c], capture_output=True, text=True).stdout.strip()
def picture(n): ps(f"Add-Type -AssemblyName System.Windows.Forms,System.Drawing;$b=[Windows.Forms.SystemInformation]::VirtualScreen;$p=New-Object Drawing.Bitmap $b.Width,$b.Height;$g=[Drawing.Graphics]::FromImage($p);$g.CopyFromScreen($b.X,$b.Y,0,0,$p.Size);$p.Save('{os.path.join(out, n)}.png')")
def screens():
    l = []; F = C.WINFUNCTYPE(C.c_int, P, P, C.POINTER(W.RECT), W.LPARAM)
    u.EnumDisplayMonitors(None, None, F(lambda h, d, r, p: l.append((r[0].left, r[0].top, r[0].right, r[0].bottom)) or 1), 0); return sorted(l, key=lambda r: r[:2] != (0, 0))
def width(name):
    """How wide the bar's widest island is: that of the apps, with every icon it has."""
    h = u.FindWindowW(name, None)
    if not h: return None
    r = g.CreateRectRgn(0, 0, 0, 0); u.GetWindowRgn(P(h), P(r)); n = g.GetRegionData(P(r), 0, None); b = C.create_string_buffer(max(n, 32)); g.GetRegionData(P(r), n, b)
    k = C.cast(b, C.POINTER(W.DWORD))[2]; v = C.cast(C.byref(b, 32), C.POINTER(C.c_long)); return sum(sorted({(v[i * 4], v[i * 4 + 2]) for i in range(k)}, key=lambda q: q[0] - q[1])[0][::-1][i] * (1, -1)[i] for i in range(2))
def window(cls, most=15):
    for _ in range(most * 4):
        h = u.FindWindowW(cls, None)
        if h: return h
        time.sleep(.25)
def put(h, s, dx): u.ShowWindow(h, 9); u.SetWindowPos(h, None, s[0] + dx, s[1] + 120, 700, 500, 0x0014); time.sleep(3.5)


d = os.path.join(os.environ["RUNNER_TEMP"], "screen2"); os.makedirs(d)
urllib.request.urlretrieve("https://www.amyuni.com/downloads/usbmmidd_v2.zip", d + ".zip"); zipfile.ZipFile(d + ".zip").extractall(d)
t = next(os.path.join(a, "deviceinstaller64.exe") for a, _, f in os.walk(d) if "deviceinstaller64.exe" in f)
sign = ps(f"(Get-AuthenticodeSignature '{os.path.dirname(t)}\\usbmmidd.cat').SignerCertificate.Subject"); print("driver signed by", sign)
for a in (["install", "usbmmidd.inf", "usbmmidd"], ["enableidd", "1"]): print(subprocess.run([t, *a], cwd=os.path.dirname(t), capture_output=True, text=True, timeout=120).stdout.strip()[-200:]); time.sleep(6)
subprocess.run(["DisplaySwitch.exe", "/extend"]); time.sleep(8); s = screens(); print("screens", s)
if len(s) < 2: print("no second screen here, nothing tried"); sys.exit(1)
ps("Get-Process WWAHost,UserOOBEBroker,WebExperienceHostApp,SearchHost -ErrorAction Ignore | Stop-Process -Force")
home = os.environ["LOCALAPPDATA"] + "/BloodBar"; os.makedirs(home, exist_ok=True)
def begin(own):
    subprocess.run([exe, "--quit"]); time.sleep(4); open(home + "/settings.txt", "w").write("glass = off\nevery screen = on\n" + ("" if own else "x own apps = off\n")); subprocess.Popen([exe, "--try"]); time.sleep(18)
one, two = "BloodBarInput", f"BloodBarInput@{s[1][0]},{s[1][1]}"
begin(True); a, b = width(one), width(two); say(f"both screens have a bar: {a} and {b}", bool(a and b))
if not (a and b): picture("bars"); print(bad, "bad"); sys.exit(1)
subprocess.Popen(["charmap.exe"]); h = window("MyCharMap") or window("#32770"); put(h, s[0], 150); a1, b1 = width(one), width(two); picture("first")
say(f"a program on the first screen shows there only: {a} -> {a1}, {b} -> {b1}", a1 > a and b1 == b)
put(h, s[1], 150); a2, b2 = width(one), width(two); picture("second")
say(f"moved to the second it goes along: {a1} -> {a2}, {b1} -> {b2}", a2 == a and b2 > b)
u.ShowWindow(h, 6); time.sleep(3.5); a3, b3 = width(one), width(two); say(f"minimised it stays with its screen: {a3}, {b3}", (a3, b3) == (a2, b2)); u.ShowWindow(h, 9); time.sleep(2)
begin(False); a4, b4 = width(one), width(two); picture("all"); say(f"switched off, both show it: {a4}, {b4}", a4 > a and b4 > b)
subprocess.run([exe, "--quit"]); time.sleep(2); print(bad, "bad"); sys.exit(1 if bad else 0)
