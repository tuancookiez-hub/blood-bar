"""Drags tiles of the quick settings with a real mouse. For throwaway computers only: python tools/try_tiles.py bloodbar.exe pictures name"""
import ctypes as C, os, subprocess, sys, time
from ctypes import wintypes as W
if not os.environ.get("GITHUB_ACTIONS"): sys.exit("Only for throwaway computers: it takes the mouse.")
exe, out, label = sys.argv[1:4]
u, g = C.WinDLL("user32"), C.WinDLL("gdi32"); P = C.c_void_p
C.WinDLL("shcore").SetProcessDpiAwareness(2)
u.FindWindowW.restype = P; u.GetWindowRgn.argtypes = [P, P]; g.CreateRectRgn.restype = P; g.GetRegionData.argtypes = [P, W.DWORD, P]; g.DeleteObject.argtypes = [P]; u.GetWindowRect.argtypes = [P, P]
HOME = os.environ["LOCALAPPDATA"] + "/BloodBar"; SET = HOME + "/settings.txt"; bad = 0


def say(what, good):
    global bad; bad += not good; print("ok  " if good else "BAD ", label, what, flush=True)


def boxes():
    """The parts of the bar's window that take the mouse, on the screen. Rows of the region that belong together are put together again."""
    h = u.FindWindowW("BloodBarInput", None)
    if not h: return []
    r = g.CreateRectRgn(0, 0, 0, 0); u.GetWindowRgn(h, r); n = g.GetRegionData(r, 0, None); b = C.create_string_buffer(max(n, 32)); g.GetRegionData(r, n, b); g.DeleteObject(r)
    k = C.cast(b, C.POINTER(W.DWORD))[2]; v = C.cast(C.byref(b, 32), C.POINTER(C.c_long)); w = W.RECT(); u.GetWindowRect(h, C.byref(w)); done = []
    for i in range(k):
        x, y, X, Y = v[i * 4:i * 4 + 4]
        for q in done:
            if q[0] == x and q[2] == X and q[3] == y: q[3] = Y; break
        else: done.append([x, y, X, Y])
    return [(a + w.left, b_ + w.top, c + w.left, d + w.top) for a, b_, c, d in done]


class MI(C.Structure): _fields_ = [("dx", W.LONG), ("dy", W.LONG), ("d", W.DWORD), ("f", W.DWORD), ("t", W.DWORD), ("e", C.c_size_t)]
class IN(C.Structure): _fields_ = [("type", W.DWORD), ("mi", MI)]
def send(f, x=0, y=0):
    i = IN(0, MI(x, y, 0, f, 0, 0)); u.SendInput(1, C.byref(i), C.sizeof(IN))
def move(x, y): send(0x8001, int((x + .5) * 65536 / u.GetSystemMetrics(0)), int((y + .5) * 65536 / u.GetSystemMetrics(1))); time.sleep(.012)
def glide(a, b, n=30):
    for i in range(1, n + 1): move(a[0] + (b[0] - a[0]) * i / n, a[1] + (b[1] - a[1]) * i / n)
def click(x, y, long=.08): move(x, y); time.sleep(.25); send(2); time.sleep(long); send(4); time.sleep(1.4)
def under():
    """What is really under the mouse, and in front."""
    q = W.POINT(); u.GetCursorPos(C.byref(q)); u.WindowFromPoint.restype = P; u.GetForegroundWindow.restype = P; out = [(q.x, q.y)]
    for h in (u.WindowFromPoint(q), u.GetForegroundWindow()):
        c, t, w, n = C.create_unicode_buffer(99), C.create_unicode_buffer(99), W.RECT(), W.DWORD(); u.GetClassNameW(P(h), c, 99); u.InternalGetWindowText(P(h), t, 99); u.GetWindowRect(P(h), C.byref(w)); u.GetWindowThreadProcessId(P(h), C.byref(n))
        out.append((c.value, t.value[:40], (w.left, w.top, w.right, w.bottom), n.value))
    return out
def panels(): return sorted(b for b in boxes() if b[2] - b[0] == 424 and b[3] - b[1] > 90)
def small():
    for l in open(SET, encoding="utf-8"):
        if l.startswith("x quick small ") or l.startswith("quick small "): return l.split("=", 1)[1].strip()
def picture(n):
    subprocess.run(["powershell", "-NoProfile", "-Command", f"Add-Type -AssemblyName System.Windows.Forms,System.Drawing;$b=[Windows.Forms.SystemInformation]::VirtualScreen;$p=New-Object Drawing.Bitmap $b.Width,$b.Height;[Drawing.Graphics]::FromImage($p).CopyFromScreen($b.Location,[Drawing.Point]::Empty,$b.Size);$p.Save('{out}\\tiles-{label}-{n}.png')"])


# Both panels need room beside each other.
d = C.create_string_buffer(220); C.cast(C.byref(d, 68), C.POINTER(C.c_ushort))[0] = 220
if u.EnumDisplaySettingsW(None, -1, d):
    v = C.cast(d, C.POINTER(W.DWORD)); v[18] = 0x180000; v[43], v[44] = 1920, 1080; r = u.ChangeDisplaySettingsW(d, 0); time.sleep(4)
    print("screen", r, u.GetSystemMetrics(0), u.GetSystemMetrics(1))
subprocess.run(["powershell", "-NoProfile", "-Command", "Get-Process WWAHost,UserOOBEBroker,WebExperienceHostApp -ErrorAction Ignore | Stop-Process -Force"])
os.makedirs(HOME, exist_ok=True); open(SET, "w").write("glass = off\n")
subprocess.Popen([exe, "--try"]); time.sleep(16)
bar = boxes(); print("islands", bar); quick = None
# The island with only the sliders sign is 36 wide. Where it stands is read just before the click: another program's window makes the bar wider.
def clear():
    """Windows opens its own Start on a new account, over everything else."""
    for _ in range(6):
        if not any(o[0] == "Windows.UI.Core.CoreWindow" for o in under()[1:]): return
        u.keybd_event(27, 0, 0, 0); time.sleep(.05); u.keybd_event(27, 0, 2, 0); time.sleep(1.5)
    print("still in front", under())
move(960, 1000); time.sleep(.5); clear()
for go in range(4):
    clear()
    b = [b for b in boxes() if b[2] - b[0] == 36 and b[3] - b[1] < 60]
    if b: click((b[0][0] + b[0][2]) // 2, (b[0][1] + b[0][3]) // 2); time.sleep(2)
    p = panels(); print("try", go, b, p, under(), flush=True)
    if not p: picture(f"nothing{go}")
    if len(p) == 1:
        click(p[0][2] - 28, p[0][1] + 22); time.sleep(4)
        if len(panels()) == 2: quick = p[0]; break
say(f"quick settings and the second panel are open: {panels()}", quick is not None)
def reopen():
    global quick
    b = [b for b in boxes() if b[2] - b[0] == 36 and b[3] - b[1] < 60][0]; click((b[0] + b[2]) // 2, (b[1] + b[3]) // 2); time.sleep(3); quick = panels()[0]
if quick:
    # Clicks elsewhere: a short one can fall between two pictures on a computer without a graphics card.
    for long in (.08, .5):
        if not panels(): reopen()
        click(700, 200, long); print(label, f"click elsewhere, {long} s: panels left", panels(), flush=True)
    say("a click elsewhere closes it", not panels())
    reopen(); click(quick[2] - 28, quick[1] + 22); time.sleep(6); print(label, "again", panels())
    side = [q for q in panels() if q != quick][0]; picture("open")
    tile = (quick[0] + 18 + 45, quick[3] - 7 - 36); aim = ((side[0] + side[2]) // 2, side[3] - 40); gap = ((quick[2] + side[0]) // 2 if side[0] > quick[0] else (side[2] + quick[0]) // 2, tile[1])
    was = small(); move(*tile); time.sleep(.3); send(2); time.sleep(.1); glide(tile, gap); time.sleep(.6)
    say(f"both stay open while a tile is held in the gap at {gap}", len(panels()) == 2); picture("gap")
    glide(gap, aim); time.sleep(1.2); picture("held"); send(4); time.sleep(1.2); now = small()
    say(f"dropped in the second panel it is out: {was} -> {now}", len(panels()) == 2 and now is not None and "!" in now); picture("out")
    if len(panels()) == 2 and now and "!" in now:
        side = [q for q in panels() if abs(q[0] - quick[0]) > 50][0]; p = [q for q in panels() if abs(q[0] - quick[0]) <= 50][0]
        t = (side[0] + 60, side[3] - 7 - 36); a = (p[0] + 200, p[3] - 7 - 36)
        move(*t); time.sleep(.3); send(2); time.sleep(.1); glide(t, a, 40); time.sleep(.4); send(4); time.sleep(1.2)
        say(f"dragged back it is in again: {small()}", len(panels()) == 2 and "!" not in (small() or "!")); picture("in")
    if panels():
        click(700, 200, .5); say("after dragging a click elsewhere closes it too", not panels())
subprocess.run([exe, "--quit"]); time.sleep(5); print(bad, "bad"); sys.exit(bad)
