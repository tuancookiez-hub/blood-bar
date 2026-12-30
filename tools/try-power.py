"""Presses the power button and the account in Start with a real mouse. For throwaway computers only: python tools/try-power.py bloodbar.exe pictures
What would shut the computer down is replaced by a note of how it was called."""
import ctypes as C, os, subprocess, sys, time, winreg
from ctypes import wintypes as W
if not os.environ.get("GITHUB_ACTIONS"): sys.exit("Only for throwaway computers: it takes the mouse.")
exe, out = (os.path.abspath(a) for a in sys.argv[1:3])
u, g = C.WinDLL("user32"), C.WinDLL("gdi32"); P = C.c_void_p
C.WinDLL("shcore").SetProcessDpiAwareness(2)
u.FindWindowW.restype = P; u.GetWindowRgn.argtypes = [P, P]; g.CreateRectRgn.restype = P; g.GetRegionData.argtypes = [P, W.DWORD, P]; g.DeleteObject.argtypes = [P]; u.GetWindowRect.argtypes = [P, P]
bad = 0; u.GetDC.restype = P
# A new Windows 11 asks about its Linux part at some moment. That window takes the front, and closes what is open. It gets a program without a window.
with winreg.CreateKeyEx(winreg.HKEY_LOCAL_MACHINE, r"SOFTWARE\Microsoft\Windows NT\CurrentVersion\Image File Execution Options\wsl.exe", 0, winreg.KEY_WRITE | winreg.KEY_WOW64_64KEY) as k: winreg.SetValueEx(k, "Debugger", 0, winreg.REG_SZ, "rundll32.exe")
subprocess.run(["taskkill", "/F", "/IM", "wsl.exe"], capture_output=True)
NOTE = os.path.join(out, "called.txt"); CATCH = os.path.join(out, "catch.cmd")
open(CATCH, "w").write(f'@echo %* >> "{NOTE}"\n')
with winreg.CreateKeyEx(winreg.HKEY_LOCAL_MACHINE, r"SOFTWARE\Microsoft\Windows NT\CurrentVersion\Image File Execution Options\shutdown.exe", 0, winreg.KEY_WRITE | winreg.KEY_WOW64_64KEY) as k:
    winreg.SetValueEx(k, "Debugger", 0, winreg.REG_SZ, f"cmd.exe /c {CATCH}")


def say(what, good):
    global bad; bad += not good; print("ok  " if good else "BAD ", what, flush=True)
def called(): return [l.strip() for l in open(NOTE)] if os.path.exists(NOTE) else []
def forget():
    if os.path.exists(NOTE): os.remove(NOTE)
def boxes():
    """The parts of the bar's window that take the mouse, on the screen."""
    h = u.FindWindowW("BloodBarInput", None)
    if not h: return []
    r = g.CreateRectRgn(0, 0, 0, 0); u.GetWindowRgn(h, r); n = g.GetRegionData(r, 0, None); b = C.create_string_buffer(max(n, 32)); g.GetRegionData(r, n, b); g.DeleteObject(r)
    k = C.cast(b, C.POINTER(W.DWORD))[2]; v = C.cast(C.byref(b, 32), C.POINTER(C.c_long)); w = W.RECT(); u.GetWindowRect(h, C.byref(w)); done = []
    for i in range(k):
        x, y, X, Y = v[i * 4:i * 4 + 4]
        for q in done:
            if q[0] == x and q[2] == X and q[3] == y: q[3] = Y; break
        else: done.append([x, y, X, Y])
    return sorted((a + w.left, b_ + w.top, c + w.left, d + w.top) for a, b_, c, d in done)
class MI(C.Structure): _fields_ = [("dx", W.LONG), ("dy", W.LONG), ("d", W.DWORD), ("f", W.DWORD), ("t", W.DWORD), ("e", C.c_size_t)]
class IN(C.Structure): _fields_ = [("type", W.DWORD), ("mi", MI)]
def send(f, x=0, y=0): i = IN(0, MI(x, y, 0, f, 0, 0)); u.SendInput(1, C.byref(i), C.sizeof(IN))
def move(x, y): send(0x8001, int((x + .5) * 65536 / u.GetSystemMetrics(0)), int((y + .5) * 65536 / u.GetSystemMetrics(1))); time.sleep(.02)
def press(): send(2); time.sleep(.04); send(4)
def click(x, y, after=1.2): move(x, y); time.sleep(.25); press(); time.sleep(after)
def picture(n): subprocess.run(["powershell", "-NoProfile", "-Command", f"Add-Type -AssemblyName System.Windows.Forms,System.Drawing;$b=[Windows.Forms.SystemInformation]::VirtualScreen;$p=New-Object Drawing.Bitmap $b.Width,$b.Height;[Drawing.Graphics]::FromImage($p).CopyFromScreen($b.Location,[Drawing.Point]::Empty,$b.Size);$p.Save('{out}\\{n}.png')"])
def big(): return [b for b in boxes() if b[3] - b[1] > 90]
def start_panel(): p = [b for b in big() if b[2] - b[0] > 500]; return p[0] if p else None
def box(): p = start_panel(); b = p[3] - 7 - 40 - 4; return p[2] - 10 - 168, b - 190, p[2] - 10, b
def menu():
    """Its place, when its own ground is seen there. It lies inside Start."""
    if not start_panel(): return None
    b = box(); dc = u.GetDC(None); c = g.GetPixel(P(dc), b[0] + 8, b[1] + 90); u.ReleaseDC(None, P(dc))
    return b if abs((c & 255) - 0x38) < 8 and abs((c >> 8 & 255) - 0x0d) < 8 and abs((c >> 16 & 255) - 0x0e) < 8 else None
def until(f, most=6):
    t = time.time()
    while time.time() - t < most:
        if f(): return True
        time.sleep(.05)
    return False
def clear():
    """Windows opens its own Start on a new account, over everything else."""
    u.GetForegroundWindow.restype = P
    for _ in range(6):
        c = C.create_unicode_buffer(99); u.GetClassNameW(P(u.GetForegroundWindow()), c, 99)
        if c.value != "Windows.UI.Core.CoreWindow": return
        u.keybd_event(27, 0, 0, 0); time.sleep(.05); u.keybd_event(27, 0, 2, 0); time.sleep(1.5)
def open_start():
    for _ in range(5):
        clear()
        if start_panel(): return True
        all_ = [b for b in boxes() if b[3] - b[1] < 60]; at = [i for i, b in enumerate(all_) if b[2] - b[0] in (36, 66, 96)]
        if at and at[0] + 1 < len(all_): b = all_[at[0] + 1]; click(b[0] + 23, (b[1] + b[3]) // 2, 2)
    return start_panel() is not None
def there():
    """Start's place. Another program can take the front and close it, so it is opened again."""
    if not start_panel(): print("    Start had closed, opened again"); open_start(); time.sleep(1)
    p = start_panel()
    if not p: picture("no-start"); say("Start can be opened", False); print(bad, "bad"); sys.exit(bad)
    return p
def power(): p = there(); return p[2] - 36, p[3] - 29
def row(k):
    m = menu()
    if not m: picture('no-menu'); say(f'the menu is there: {boxes()}', False); print(bad, 'bad'); sys.exit(bad)
    return (m[0] + m[2]) // 2, m[1] + 5 + 36 * k + 18


def screen(w, h):
    d = C.create_string_buffer(220); C.cast(C.byref(d, 68), C.POINTER(C.c_ushort))[0] = 220
    if u.EnumDisplaySettingsW(None, -1, d): v = C.cast(d, C.POINTER(W.DWORD)); v[18] = 0x180000; v[43], v[44] = w, h; u.ChangeDisplaySettingsW(d, 0); time.sleep(4)
    return u.GetSystemMetrics(0), u.GetSystemMetrics(1)
subprocess.run(["powershell", "-NoProfile", "-Command", "Get-Process WWAHost,UserOOBEBroker,WebExperienceHostApp,WindowsTerminal -ErrorAction Ignore | Where-Object Name -ne 'WindowsTerminal' | Stop-Process -Force"])
subprocess.run(["shutdown.exe", "/s", "/t", "0"]); time.sleep(1); say(f"the note works: {called()}", len(called()) == 1); forget()
if bad: sys.exit(1)
# With settings there is no welcome, whose panel is as wide as Start.
HOME = os.environ["LOCALAPPDATA"] + "/BloodBar"; os.makedirs(HOME, exist_ok=True); open(HOME + "/settings.txt", "w").write("glass = off\n")
subprocess.run(["taskkill", "/F", "/IM", "wsl.exe"], capture_output=True)
for size in ((1920, 1080), (1024, 768)):
    print("== screen", screen(*size)); bar = subprocess.Popen([exe, "--try"]); time.sleep(16); w = size[0]
    say("Start opens", open_start())
    if not start_panel(): picture(f"{w}-nothing"); print(boxes()); subprocess.run([exe, "--quit"]); time.sleep(4); continue
    time.sleep(1); picture(f"{w}-start"); click(*power()); say("one press opens a menu, and nothing else", until(menu) and not called()); time.sleep(.6); picture(f"{w}-menu")
    click(*power()); say("the next press closes it", until(lambda: not menu()) and start_panel() is not None and not called())
    # As by accident: twice, and many times.
    for go, n in enumerate((2, 2, 2, 12)):
        if not start_panel(): open_start()
        move(*power()); time.sleep(.3)
        for _ in range(n): press(); time.sleep(.08)
        time.sleep(5); say(f"{n} quick presses: {called()}", not called())
        if menu(): click(*power())
    if not start_panel(): open_start()
    # Straight to the last row, faster than anybody can read it.
    click(*power(), .0); until(menu, 3); m = menu()
    say("the menu is there again", m is not None)
    if m: click(m[0] - 150, m[1] + 100, 1); say(f"a press beside it closes only the menu: {called()}", not menu() and start_panel() is not None and not called())
    if not menu(): click(*power()); until(menu)
    def key(k): u.keybd_event(k, 0, 0, 0); time.sleep(.05); u.keybd_event(k, 0, 2, 0); time.sleep(.6)
    key(13); say(f"Enter with nothing chosen does nothing: {called()}", menu() is not None and not called())
    key(27); say("Escape closes only the menu", until(lambda: not menu()) and start_panel() is not None)
    time.sleep(1); click(*power()); until(menu); time.sleep(.5); move(*row(3)); time.sleep(1); picture(f"{w}-row"); move(m[0] - 150, m[1] + 100) if m else None; time.sleep(.5)
    key(38); key(38); picture(f"{w}-keys"); key(13); until(called, 25); time.sleep(3); c = called(); say(f"two up and Enter restarts: {c}", len(c) == 1 and c[0].endswith("/r /t 0")); time.sleep(2)
    forget()
    for k, want in ((2, "/l"), (3, "/r /t 0"), (4, "/s /t 0")):
        if not open_start(): say("Start opens again", False); break
        time.sleep(.5)
        if not menu(): click(*power())
        until(menu); time.sleep(1); click(*row(k), 0); t = time.time(); until(called, 25); t = time.time() - t
        # Computers without a graphics card are slow. A second call would come in this time too.
        time.sleep(4); c = called(); say(f"row {k} of the menu, chosen: {c} after {t:.1f} s", len(c) == 1 and c[0].endswith(want)); say("and Start has closed", until(lambda: not start_panel(), 15)); forget()
    subprocess.run([exe, "--quit"]); time.sleep(5)
# The other corner, the account.
# Somebody with a full name and a picture: red above, green below.
who = subprocess.run(["whoami", "/user", "/fo", "csv", "/nh"], capture_output=True, text=True).stdout.strip().split('","'); sid = who[1].strip('"')
face = os.path.join(out, "face.png")
subprocess.run(["powershell", "-NoProfile", "-Command", f"Add-Type -AssemblyName System.Drawing;$p=New-Object Drawing.Bitmap 192,192;$g=[Drawing.Graphics]::FromImage($p);$g.Clear([Drawing.Color]::Red);$g.FillRectangle([Drawing.Brushes]::Lime,0,96,192,96);$p.Save('{face}')"])
base = r"SOFTWARE\Microsoft\Windows\CurrentVersion"
def note(key, **v):
    with winreg.CreateKeyEx(winreg.HKEY_LOCAL_MACHINE, base + key, 0, winreg.KEY_WRITE | winreg.KEY_WOW64_64KEY) as k:
        for n, x in v.items(): winreg.SetValueEx(k, n, 0, winreg.REG_SZ, x)
me = os.environ["USERDOMAIN"] + "\\" + os.environ["USERNAME"]
for n in range(1, 6): note(rf"\Authentication\LogonUI\SessionData\{n}", LoggedOnSAMUser=me, LoggedOnDisplayName="Ann Example", LoggedOnUserSID=sid)
try: note(rf"\AccountPicture\Users\{sid}", Image192=face); given = True
except OSError as x: print("no picture could be given:", x); given = False
print("== account", screen(1920, 1080)); subprocess.Popen([exe, "--try"]); time.sleep(16)
def account(): p = there(); return p[0] + 50, p[3] - 29
def account_box(): p = there(); b = p[3] - 7 - 40 - 4; return p[0] + 10, b - 180, p[0] + 260, b
def account_open():
    if not start_panel(): return False
    b = account_box(); dc = u.GetDC(None); c = g.GetPixel(P(dc), b[0] + 6, b[1] + 100); u.ReleaseDC(None, P(dc))
    return abs((c & 255) - 0x38) < 8 and abs((c >> 8 & 255) - 0x0d) < 8 and abs((c >> 16 & 255) - 0x0e) < 8
def account_row(k): b = account_box(); return b[0] + 120, b[1] + 5 + 62 + 36 * k + 18
def runs(n): return n.lower() in subprocess.run(["tasklist"], capture_output=True, text=True).stdout.lower()
def ready():
    if not open_start(): return False
    time.sleep(.5)
    if not account_open(): click(*account())
    return until(account_open)
say("a press on the name opens its menu", ready()); time.sleep(1.5); picture("account")
if given:
    b = account_box(); dc = u.GetDC(None); a, z = (g.GetPixel(P(dc), b[0] + 34, b[1] + y) for y in (22, 46)); u.ReleaseDC(None, P(dc))
    say(f"the picture shows, the right way up: {a:06x} {z:06x}", a & 255 > 200 and (a >> 8 & 255) < 60 and (z >> 8 & 255) > 200 and z & 255 < 60)
say("and nothing else", not called() and not runs("SystemSettings.exe"))
click(*power()); say("the power button takes over", until(menu) and not account_open()); click(*account()); say("and back", until(account_open) and not menu())
click(*account()); say("the next press closes it", until(lambda: not account_open()) and start_panel() is not None)
if ready(): b = account_box(); click(b[0] + 100, b[1] + 30); say("the name in the menu does nothing", account_open() and not called())
if ready(): time.sleep(1); click(*account_row(2), 0); until(called, 25); time.sleep(4); c = called(); say(f"Sign out: {c}", len(c) == 1 and c[0].endswith("/l")); forget()
if ready(): time.sleep(1); click(*account_row(0), 0); say("Account settings opens Windows' settings", until(lambda: runs("SystemSettings.exe"), 30)); time.sleep(5); picture("account-settings"); subprocess.run(["taskkill", "/F", "/IM", "SystemSettings.exe"], capture_output=True); time.sleep(2)
# Last of all, since nobody is at the screen afterwards.
w = C.WinDLL("wtsapi32"); s = W.DWORD(); C.WinDLL("kernel32").ProcessIdToSessionId(os.getpid(), C.byref(s))
def state(): p, n = P(), W.DWORD(); w.WTSQuerySessionInformationW(None, s, 8, C.byref(p), C.byref(n)); return C.cast(p, C.POINTER(C.c_int))[0] if p else -1
print("session", s.value, "state", state())
if ready(): time.sleep(1); click(*account_row(1), 0); say("Switch user leaves this session, which goes on", until(lambda: state() == 4, 25)); print("state", state()); say("and the bar still runs", runs(os.path.basename(exe)))
else: say("the menu is there for Switch user", False)
print(bad, "bad"); sys.exit(bad)
