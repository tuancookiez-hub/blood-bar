"""Blood Bar's orange light with real clicks, for throwaway computers only: python tools/try_light.py bloodbar.exe pictures"""
import ctypes as C, os, subprocess, sys, time
from ctypes import wintypes as W
if not os.environ.get("GITHUB_ACTIONS"): sys.exit("Only for throwaway computers.")
if sys.argv[1].endswith(".Try"):
    import tkinter as tk
    C.windll.shell32.SetCurrentProcessExplicitAppUserModelID(sys.argv[1]); r = tk.Tk(); r.withdraw()
    for k, t in enumerate(sys.argv[2:]):
        x, y = (100 + 420 * k, 100) if sys.argv[1] == "Flash.Try" else (1300, 100)
        w = tk.Toplevel(r); w.title(t); w.geometry(f"380x220+{x}+{y}")
    r.mainloop(); sys.exit()
from PIL import ImageGrab
u = C.WinDLL("user32"); P = C.c_void_p; C.WinDLL("shcore").SetProcessDpiAwareness(2)
u.FindWindowW.restype = P; u.GetForegroundWindow.restype = P
class MI(C.Structure): _fields_ = [("dx", W.LONG), ("dy", W.LONG), ("d", W.DWORD), ("f", W.DWORD), ("t", W.DWORD), ("e", C.c_size_t)]
class IN(C.Structure): _fields_ = [("type", W.DWORD), ("mi", MI)]
class FI(C.Structure): _fields_ = [("n", W.UINT), ("h", P), ("f", W.DWORD), ("c", W.UINT), ("t", W.DWORD)]
def send(f, x=0, y=0): i = IN(0, MI(x, y, 0, f, 0, 0)); u.SendInput(1, C.byref(i), C.sizeof(IN))
def move(x, y): send(0x8001, int((x + .5) * 65536 / u.GetSystemMetrics(0)), int((y + .5) * 65536 / u.GetSystemMetrics(1)))
def click(x, y): move(x, y); time.sleep(.15); send(2); time.sleep(.08); send(4)
def esc(): u.keybd_event(27, 0, 0, 0); u.keybd_event(27, 0, 2, 0); time.sleep(1)
def front(): b = C.create_unicode_buffer(99); u.GetWindowTextW(P(u.GetForegroundWindow()), b, 99); return b.value
def flash(t): f = FI(C.sizeof(FI), u.FindWindowW(None, t), 2, 3, 0); u.FlashWindowEx(C.byref(f))
PS = r'''Add-Type -AssemblyName UIAutomationClient, UIAutomationTypes
Add-Type 'using System;using System.Runtime.InteropServices;public static class Q{[DllImport("user32.dll",CharSet=CharSet.Unicode)]public static extern IntPtr FindWindowExW(IntPtr p,IntPtr a,string c,string t);}'
$A=[Windows.Automation.AutomationElement]; $all=[Windows.Automation.Condition]::TrueCondition
$t=[Q]::FindWindowExW(0,0,'Shell_TrayWnd',[NullString]::Value); $i=[Q]::FindWindowExW($t,0,'Windows.UI.Composition.DesktopWindowContentBridge',[NullString]::Value)
foreach ($e in $A::FromHandle($(if ($i -ne 0) {$i} else {$t})).FindAll('Descendants',$all)) { $n=$e.Current; if ($n.AutomationId -match 'Appid') { $r=$n.BoundingRectangle; "Shell_TrayWnd|$($n.ClassName)|$($n.AutomationId) $($n.Name)|$($n.HelpText)|$([int]$r.X)|$([int]$r.Y)|$([int]$r.Width)|$([int]$r.Height)" } }'''
def tree(): return [l.split("|") for l in subprocess.run(["powershell", "-NoProfile", "-Command", PS], capture_output=True, text=True).stdout.strip().splitlines()]
def button(): return next((r for r in tree() if len(r) == 8 and "Flash.Try" in r[2]), None)
def mid(r): x, y, w, h = map(int, r[4:8]); return x + w // 2, y + h // 2
exe, out = sys.argv[1:3]; bad = 0; n = 0
def say(what, good): global bad; bad += not good; print("ok  " if good else "BAD ", what, flush=True)
def shot(name):
    global n; n += 1; ImageGrab.grab(bbox=(at[0] - 420, 640, at[0] + 420, 1080)).save(f"{out}/light-{n:02d}-{name}.png")
d = C.create_string_buffer(220); C.cast(C.byref(d, 68), C.POINTER(C.c_ushort))[0] = 220
if u.EnumDisplaySettingsW(None, -1, d): v = C.cast(d, C.POINTER(W.DWORD)); v[18] = 0x180000; v[43], v[44] = 1920, 1080; u.ChangeDisplaySettingsW(d, 0); time.sleep(4)
for _ in range(3): esc()
other = subprocess.Popen([sys.executable.replace("python.exe", "pythonw.exe"), __file__, "Other.Try", "Elsewhere"]); time.sleep(3)
def away(): click(1450, 220); time.sleep(.6); move(1450, 600); time.sleep(.8)

g = C.WinDLL("gdi32"); u.GetDC.restype = P; g.GetPixel.argtypes = [P, C.c_int, C.c_int]; g.GetPixel.restype = W.DWORD; g.CreateCompatibleDC.restype = P; g.CreateCompatibleDC.argtypes = [P]; g.CreateCompatibleBitmap.restype = P; g.CreateCompatibleBitmap.argtypes = [P, C.c_int, C.c_int]; g.SelectObject.argtypes = [P, P]; g.BitBlt.argtypes = [P] + [C.c_int] * 4 + [P, C.c_int, C.c_int, W.DWORD]
dc = P(u.GetDC(None)); mem = P(g.CreateCompatibleDC(dc)); bmp = P(g.CreateCompatibleBitmap(dc, 4, 4)); g.SelectObject(mem, bmp)
def colour(x, y): g.BitBlt(mem, 0, 0, 1, 1, dc, x, y, 0xCC0020); c = g.GetPixel(mem, 0, 0); return c & 255, c >> 8 & 255, c >> 16 & 255
on = W.BOOL(); u.SystemParametersInfoW(0x1042, 0, C.byref(on), 0); print("animations were", on.value); u.SystemParametersInfoW(0x1043, 0, P(1), 3); u.SystemParametersInfoW(0x1042, 0, C.byref(on), 0); print("now", on.value)
subprocess.run(["taskkill", "/f", "/im", "explorer.exe"], capture_output=True); time.sleep(6)
if not u.FindWindowW("Shell_TrayWnd", None): subprocess.Popen(["explorer.exe"]); time.sleep(12)
for _ in range(3): esc()
KILL = "Get-Process WWAHost,UserOOBEBroker,WebExperienceHostApp,SystemSettingsAdminFlows -ErrorAction Ignore | Stop-Process -Force"
def oobe(): subprocess.run(["powershell", "-NoProfile", "-Command", KILL]); time.sleep(2)

g.CreateRectRgn.restype = P; g.GetRegionData.argtypes = [P, W.DWORD, P]; g.DeleteObject.argtypes = [P]; u.GetWindowRgn.argtypes = [P, P]; u.GetWindowRect.argtypes = [P, P]
def boxes():
    h = u.FindWindowW("BloodBarInput", None)
    if not h: return []
    r = g.CreateRectRgn(0, 0, 0, 0); u.GetWindowRgn(h, r); m = g.GetRegionData(P(r), 0, None); b = C.create_string_buffer(max(m, 32)); g.GetRegionData(P(r), m, b); g.DeleteObject(P(r))
    k = C.cast(b, C.POINTER(W.DWORD))[2]; v = C.cast(C.byref(b, 32), C.POINTER(C.c_long)); w = W.RECT(); u.GetWindowRect(h, C.byref(w)); done = []
    for i in range(k):
        x, y, X, Y = v[i * 4:i * 4 + 4]
        for q in done:
            if q[0] == x and q[2] == X and q[3] == y: q[3] = Y; break
        else: done.append([x, y, X, Y])
    return [(a + w.left, b_ + w.top, c + w.left, d_ + w.top) for a, b_, c, d_ in done]
def panel(): return next((b for b in boxes() if b[3] - b[1] > 60), None)
def orange(c): return c[0] - c[2]
def glow(): return orange(colour(at[0] - 15, at[1] - 15))
def record(secs, act):
    t0 = time.perf_counter(); o = []; did = False
    while time.perf_counter() - t0 < secs:
        t = time.perf_counter() - t0
        if not did and t > .1: act(); did = True
        o.append((round(t * 1000) - 100, glow())); time.sleep(.004)
    k = [o[0]]
    for q in o[1:]:
        if q[1] != k[-1][1]: k.append(q)
    print("   ", " ".join(f"{t}:{v}" for t, v in k), flush=True); return o
def press(): send(2); send(4)
home = os.environ["LOCALAPPDATA"] + "/BloodBar"; os.makedirs(home, exist_ok=True); open(home + "/settings.txt", "w").write("glass = off\n")  # No onboarding.
oobe(); subprocess.Popen([exe, "--try"]); time.sleep(16); away()
def start(*names):
    global at
    p = subprocess.Popen([sys.executable, __file__, "Flash.Try", *names]); time.sleep(5); esc() if front() in ("Search", "Start") else None; away()
    # Its icon is the one that lights up. Then the window is answered, and all is dark again.
    y = next((b[1] + b[3]) // 2 for b in boxes() if b[3] - b[1] < 60); flash("One"); time.sleep(6.5); im = ImageGrab.grab(bbox=(0, y - 15, 1920, y - 14)); lit = [x for b in boxes() if b[3] - b[1] < 60 for x in range(max(b[0] + 6, 0), min(b[2] - 6, 1920)) if orange(im.getpixel((x, 0))[:3]) > 90]
    print("lit from", lit[:1], "to", lit[-1:]); at = (lit[0] + 19, y) if lit else (960, y); click(250, 250); time.sleep(1.2); away(); print("icon", at, "front", front()); return p
print("== one window"); a = start("One"); dark = glow(); record(6.5, lambda: flash("One")); lit = glow(); shot("one-lit"); say(f"it is lit: {dark} -> {lit}", lit > dark + 60)
move(*at); time.sleep(.3); o = record(1.6, press); shot("one-clicked"); say(f"clicked, One is in front: {front()}", front() == "One")
rest = o[-1][1]; between = {v for t, v in o if t > 0 and rest + 10 < v < lit - 10}; end = next((t for t, v in o if t > 0 and v <= rest + 10), None); say(f"it fades: {len(between)} steps in between, at rest ({rest}) after {end} ms", rest < lit - 50 and len(between) > 3 and end is not None and 200 < end < 1300)
a.kill(); time.sleep(3)
print("== two windows, One calls"); a = start("One", "Two"); click(250, 250); time.sleep(.6); click(670, 250); time.sleep(.6); away(); dark = glow(); flash("One"); time.sleep(6.5); lit = glow(); say(f"it is lit: {dark} -> {lit}", lit > dark + 60)
def pick(k):
    p = panel(); w = (p[2] - p[0]) // 2; click(p[0] + w // 2 + k * w, (p[1] + p[3]) // 2 + 20); time.sleep(1.3); move(1450, 600); time.sleep(1.2)
# Clicked before a preview could come by itself.
click(*at); time.sleep(1.6); p = panel(); shot("two-clicked"); say(f"a click shows its windows and opens none: panel {p}, front {front()}", p is not None and front() not in ("One", "Two"))
if p:
    order = ("One", "Two"); pick(0); first = front(); print("the first picture is", first); shot("picked-first")
    if first in order:
        say(f"after {first}: light {glow()}", (glow() > dark + 60) == (first == "Two")); 
        if first == "Two":
            click(*at); time.sleep(1.6); shot("two-again"); say("the light is on: a click shows them again", panel() is not None)
            t = [k for k in (0, 1)]; pick(1); print("the second picture is", front())
            if front() == "Two": click(*at); time.sleep(1.6); pick(0)
            shot("answered"); say(f"One is open, the light is out: {front()} {glow()}", front() == "One" and glow() < dark + 40)
        else:
            away(); click(670, 250); time.sleep(.6); flash("One"); time.sleep(6.5); say(f"Two in front, One calls: still lit {glow()}", front() == "Two" and glow() > dark + 40)
    else: say("a picture opens its window", False)
a.kill(); other.kill(); subprocess.run([exe, "--quit"]); time.sleep(5); print(bad, "bad"); sys.exit(bad)
